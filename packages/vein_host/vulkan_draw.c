// Memory, pictures, glyphs, and the commands of a frame, see vulkan.h.
//
// What a frame draws goes into one block of memory that the graphics card reads from directly. Nothing
// is copied to memory of its own first: most cards that show a terminal share the memory of the
// computer anyway, and on the others it is a few KB per frame.
#define _GNU_SOURCE
#include "vulkan.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

// Every place in a block starts at a multiple of this. No card asks for more.
#define PLACE 256u
#define FIRST_BLOCK (256u << 10)
#define FIRST_ROWS 256u
#define HIDDEN __attribute__((visibility("hidden")))
// The copy of the glyphs that `ui` keeps, 2048 by 2048.
#define GLYPH_BYTES (4u << 20)

// A part of a buffer that the graphics card can read.
struct Place { VkBuffer buffer; VkDeviceSize offset, size; };
struct Block { VkBuffer buffer; VkDeviceMemory memory; uint8_t *bytes; VkDeviceSize room, used; };

// One piece of work for the graphics card: a frame, or pictures that go to it outside of a frame. While
// the card is busy with one, the next takes another of these. Most of the time there are two.
struct Work {
    VkCommandPool commands;
    // The copies go first, and they stay when a frame is given up.
    VkCommandBuffer copies, drawing;
    bool has_copies, has_drawing;
    VkFence finished;
    uint64_t number;
    VkDescriptorPool pool;
    VkDescriptorSet set;
    struct Block block;
};
static struct Work works[4];
static struct Work *now;       // The one that is being filled, or NULL.
static uint64_t sent, done;

uint64_t vulkan_sent(void) { return sent; }

// What the graphics card may still be using. It goes away after this work.
struct Waste {
    uint64_t after;
    VkBuffer buffer;
    VkImage image;
    VkImageView view;
    VkDescriptorPool pool;
    VkDeviceMemory memory;
};
static struct Waste *waste;
static size_t waste_count, waste_room;

static void destroy(const struct Waste *w) {
    vkDestroyDescriptorPool(vk.device, w->pool, NULL);
    vkDestroyImageView(vk.device, w->view, NULL);
    vkDestroyImage(vk.device, w->image, NULL);
    vkDestroyBuffer(vk.device, w->buffer, NULL);
    vkFreeMemory(vk.device, w->memory, NULL);
}

static void throw_away(struct Waste w) {
    w.after = sent + (now != NULL);
    if (waste_count == waste_room) {
        const size_t room = waste_room ? waste_room * 2 : 16;
        struct Waste *more = realloc(waste, room * sizeof *more);
        if (!more) {
            // Can't remember it, so wait for it. What is being filled now keeps it for good.
            if (now) return;
            vkDeviceWaitIdle(vk.device);
            destroy(&w);
            return;
        }
        waste = more;
        waste_room = room;
    }
    waste[waste_count++] = w;
}

// The number of the last work that the graphics card finished. They finish in order.
uint64_t vulkan_done(void) {
    for (size_t i = 0; i < sizeof works / sizeof works[0]; i++) {
        struct Work *w = &works[i];
        if (w == now || w->number <= done) continue;
        if (vkGetFenceStatus(vk.device, w->finished) == VK_SUCCESS) done = w->number;
    }
    size_t kept = 0;
    for (size_t i = 0; i < waste_count; i++) {
        if (waste[i].after <= done) destroy(&waste[i]);
        else waste[kept++] = waste[i];
    }
    waste_count = kept;
    return done;
}

uint64_t vulkan_known_done(void) { return done; }

void vulkan_free_old(void) {
    if (waste_count && !now && !vulkan_is_lost()) vulkan_done();
}

void vulkan_wait_for(uint64_t number) {
    for (size_t i = 0; i < sizeof works / sizeof works[0]; i++) {
        if (&works[i] == now || works[i].number != number || number <= done) continue;
        vulkan_worked(vkWaitForFences(vk.device, 1, &works[i].finished, VK_TRUE, UINT64_MAX), "waiting for a frame");
    }
    vulkan_done();
}

// Memory of a kind that has all of `wanted`. The first kind that fits is the best one.
static VkDeviceMemory take_memory(const VkMemoryRequirements *needs, VkMemoryPropertyFlags wanted) {
    // Some kinds may only be used after asking for them.
    const VkMemoryPropertyFlags usual = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
        | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
    for (uint32_t i = 0; i < vk.memory.memoryTypeCount; i++) {
        const VkMemoryPropertyFlags has = vk.memory.memoryTypes[i].propertyFlags;
        if (!(needs->memoryTypeBits & 1u << i) || (has & wanted) != wanted || has & ~usual) continue;
        VkDeviceMemory memory;
        const VkResult answer = vkAllocateMemory(vk.device, &(VkMemoryAllocateInfo){
            .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = needs->size, .memoryTypeIndex = i,
        }, NULL, &memory);
        if (answer == VK_SUCCESS) return memory;
    }
    return VK_NULL_HANDLE;
}

// `fast` asks for memory of the graphics card that the processor can write to, when there is some.
static bool make_block(struct Block *block, VkDeviceSize room, bool fast) {
    *block = (struct Block){ .room = room };
    VkResult answer = vkCreateBuffer(vk.device, &(VkBufferCreateInfo){
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = room,
        .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
    }, NULL, &block->buffer);
    if (answer != VK_SUCCESS) return vulkan_worked(answer, "vkCreateBuffer");
    VkMemoryRequirements needs;
    vkGetBufferMemoryRequirements(vk.device, block->buffer, &needs);
    const VkMemoryPropertyFlags written = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    if (fast) block->memory = take_memory(&needs, written | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (!block->memory) block->memory = take_memory(&needs, written);
    answer = block->memory ? vkBindBufferMemory(vk.device, block->buffer, block->memory, 0) : VK_ERROR_OUT_OF_DEVICE_MEMORY;
    if (answer == VK_SUCCESS) answer = vkMapMemory(vk.device, block->memory, 0, VK_WHOLE_SIZE, 0, (void **)&block->bytes);
    if (answer == VK_SUCCESS) return true;
    destroy(&(struct Waste){ .buffer = block->buffer, .memory = block->memory });
    *block = (struct Block){ 0 };
    return vulkan_worked(answer, "memory for a frame");
}

// Every block starts with a place of zeros, for what a frame doesn't have.
static bool renew_block(struct Block *block, VkDeviceSize room) {
    struct Block made;
    if (!make_block(&made, room, true)) return false;
    memset(made.bytes, 0, PLACE);
    made.used = PLACE;
    if (block->buffer) throw_away((struct Waste){ .buffer = block->buffer, .memory = block->memory });
    *block = made;
    return true;
}

static bool make_work(struct Work *w) {
    VkResult answer = vkCreateCommandPool(vk.device, &(VkCommandPoolCreateInfo){
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT | VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
        .queueFamilyIndex = vk.family,
    }, NULL, &w->commands);
    VkCommandBuffer both[2];
    if (answer == VK_SUCCESS) answer = vkAllocateCommandBuffers(vk.device, &(VkCommandBufferAllocateInfo){
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = w->commands, .commandBufferCount = 2,
    }, both);
    if (answer == VK_SUCCESS) { w->copies = both[0]; w->drawing = both[1]; }
    if (answer == VK_SUCCESS) answer = vkCreateDescriptorPool(vk.device, &(VkDescriptorPoolCreateInfo){
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets = 1,
        .poolSizeCount = 4,
        .pPoolSizes = (VkDescriptorPoolSize[]){
            { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 2 }, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 6 },
            { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1 }, { VK_DESCRIPTOR_TYPE_SAMPLER, 1 },
        },
    }, NULL, &w->pool);
    if (answer == VK_SUCCESS) answer = vkAllocateDescriptorSets(vk.device, &(VkDescriptorSetAllocateInfo){
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = w->pool, .descriptorSetCount = 1, .pSetLayouts = &vk.frame_set,
    }, &w->set);
    if (answer == VK_SUCCESS) answer = vkCreateFence(vk.device, &(VkFenceCreateInfo){ .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }, NULL, &w->finished);
    if (answer == VK_SUCCESS && renew_block(&w->block, FIRST_BLOCK)) return true;
    if (answer != VK_SUCCESS) vulkan_worked(answer, "making a frame");
    vkDestroyFence(vk.device, w->finished, NULL);
    vkDestroyDescriptorPool(vk.device, w->pool, NULL);
    vkDestroyCommandPool(vk.device, w->commands, NULL);
    *w = (struct Work){ 0 };
    return false;
}

// Makes sure that `now` is there.
static bool begin_work(void) {
    if (now) return true;
    if (vulkan_is_lost() || !vulkan_has_device()) return false;
    struct Work *oldest = &works[0];
    vulkan_done();
    // The first one that is free, so that the last ones are never made when two are enough.
    for (size_t i = 0; i < sizeof works / sizeof works[0]; i++) {
        struct Work *w = &works[i];
        if (w->number > done) {
            if (w->number < oldest->number) oldest = w;
            continue;
        }
        if (!w->commands && !make_work(w)) return false;
        oldest = w;
        break;
    }
    if (oldest->number > done) vulkan_wait_for(oldest->number);
    if (vulkan_is_lost()) return false;
    vkResetFences(vk.device, 1, &oldest->finished);
    now = oldest;
    now->number = sent + 1;
    now->block.used = PLACE;
    return true;
}

static VkCommandBuffer recording(VkCommandBuffer commands, bool *begun) {
    if (!*begun) vkBeginCommandBuffer(commands, &(VkCommandBufferBeginInfo){
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
    });
    *begun = true;
    return commands;
}

static VkCommandBuffer copies(void) { return recording(now->copies, &now->has_copies); }

// Room for `size` bytes until this work is done, or NULL. `often` is for what most frames have.
static uint8_t *take_place(VkDeviceSize size, bool often, struct Place *place) {
    if (!begin_work()) return NULL;
    struct Block *block = &now->block, own;
    struct Target target;
    VkDeviceSize at = (block->used + PLACE - 1) / PLACE * PLACE;
    if (at + size > block->room) {
        if (often && vulkan_target(&target)) {
            // The next frames are probably as large.
            VkDeviceSize room = block->room;
            while (room < size + PLACE) room *= 2;
            if (!renew_block(block, room == block->room ? room * 2 : room)) return NULL;
            at = PLACE;
        } else {
            // Pictures and new glyphs get memory of their own, and that goes away again.
            if (!make_block(&own, size, false)) return NULL;
            throw_away((struct Waste){ .buffer = own.buffer, .memory = own.memory });
            block = &own;
            at = 0;
        }
    }
    block->used = at + size;
    *place = (struct Place){ block->buffer, at, size };
    return block->bytes + at;
}

static void send(void) {
    if (!now || (!now->has_copies && !now->has_drawing)) return;
    VkCommandBuffer commands[2];
    uint32_t count = 0;
    VkSemaphore before = VK_NULL_HANDLE, after = VK_NULL_HANDLE;
    if (now->has_copies) commands[count++] = now->copies;
    if (now->has_drawing) {
        commands[count++] = now->drawing;
        vulkan_target_drawn(now->number, &before, &after);
    }
    VkResult answer = VK_SUCCESS;
    for (uint32_t i = 0; i < count && answer == VK_SUCCESS; i++) answer = vkEndCommandBuffer(commands[i]);
    if (answer == VK_SUCCESS) answer = vkQueueSubmit(vk.queue, 1, &(VkSubmitInfo){
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .waitSemaphoreCount = before != VK_NULL_HANDLE,
        .pWaitSemaphores = &before,
        .pWaitDstStageMask = &(VkPipelineStageFlags){ VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT },
        .commandBufferCount = count,
        .pCommandBuffers = commands,
        .signalSemaphoreCount = after != VK_NULL_HANDLE,
        .pSignalSemaphores = &after,
    }, now->finished);
    // Even when it is only out of memory: this work can't be sent again.
    if (answer != VK_SUCCESS) { vulkan_worked(VK_ERROR_DEVICE_LOST, "vkQueueSubmit"); return; }
    now->has_copies = now->has_drawing = false;
    sent = now->number;
    now = NULL;
}

// --- Buffers. `ui` fills one, copies it to another and draws from that. Here the second one just says
// where the bytes are. They only have to last for one frame, because `ui` writes all of them again.
struct WGPUBufferImpl {
    uint64_t size;
    struct Place place;
    uint64_t work;       // The work that `place` is for.
    uint8_t *bytes;
};

WGPUBuffer wgpuDeviceCreateBuffer(WGPUDevice device, WGPUBufferDescriptor const *descriptor) {
    (void)device;
    WGPUBuffer buffer = calloc(1, sizeof *buffer);
    if (!buffer) { vulkan_failed(WGPUErrorType_OutOfMemory, "a buffer"); return NULL; }
    buffer->size = descriptor->size;
    if (!descriptor->mappedAtCreation) return buffer;
    buffer->bytes = take_place(buffer->size, true, &buffer->place);
    if (buffer->bytes) { buffer->work = now->number; return buffer; }
    free(buffer);
    return NULL;
}

void wgpuBufferRelease(WGPUBuffer buffer) { free(buffer); }
uint64_t wgpuBufferGetSize(WGPUBuffer buffer) { return buffer->size; }
void *wgpuBufferGetMappedRange(WGPUBuffer buffer, size_t offset, size_t size) { (void)size; return buffer->bytes + offset; }
void wgpuBufferUnmap(WGPUBuffer buffer) { buffer->bytes = NULL; }

void wgpuQueueWriteBuffer(WGPUQueue queue, WGPUBuffer buffer, uint64_t offset, void const *data, size_t size) {
    (void)queue; (void)offset;
    uint8_t *bytes = take_place(size, true, &buffer->place);
    if (!bytes) return;
    memcpy(bytes, data, size);
    buffer->work = now->number;
}

void wgpuCommandEncoderCopyBufferToBuffer(WGPUCommandEncoder encoder, WGPUBuffer from, uint64_t from_offset, WGPUBuffer to, uint64_t to_offset, uint64_t size) {
    (void)encoder; (void)from_offset; (void)to_offset; (void)size;
    to->place = from->place;
    to->work = from->work;
}

// --- Pictures and glyphs.
struct WGPUTextureImpl {
    VkImage image;
    VkDeviceMemory memory;
    VkImageView view;
    uint32_t width, height;
    VkImageLayout layout;
    bool is_glyphs;
};
struct WGPUTextureImpl vulkan_window_texture;

static bool make_image(struct WGPUTextureImpl *texture, VkFormat format, uint32_t width, uint32_t height) {
    *texture = (struct WGPUTextureImpl){ .width = width, .height = height, .is_glyphs = texture->is_glyphs };
    VkResult answer = vkCreateImage(vk.device, &(VkImageCreateInfo){
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = format,
        .extent = { width, height, 1 },
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | (texture->is_glyphs ? VK_IMAGE_USAGE_TRANSFER_SRC_BIT : 0),
    }, NULL, &texture->image);
    if (answer == VK_SUCCESS) {
        VkMemoryRequirements needs;
        vkGetImageMemoryRequirements(vk.device, texture->image, &needs);
        texture->memory = take_memory(&needs, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        if (!texture->memory) texture->memory = take_memory(&needs, 0);
        answer = texture->memory ? vkBindImageMemory(vk.device, texture->image, texture->memory, 0) : VK_ERROR_OUT_OF_DEVICE_MEMORY;
    }
    if (answer == VK_SUCCESS) answer = vkCreateImageView(vk.device, &(VkImageViewCreateInfo){
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = texture->image,
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = format,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
    }, NULL, &texture->view);
    if (answer == VK_SUCCESS) return true;
    destroy(&(struct Waste){ .image = texture->image, .memory = texture->memory });
    *texture = (struct WGPUTextureImpl){ .is_glyphs = texture->is_glyphs };
    return vulkan_worked(answer, "memory for a picture");
}

static void drop_image(struct WGPUTextureImpl *texture) {
    if (texture->image) throw_away((struct Waste){ .image = texture->image, .view = texture->view, .memory = texture->memory });
}

// Gets an image ready to be written, copied from or drawn with, after everything before.
static void change_layout(struct WGPUTextureImpl *texture, VkImageLayout layout) {
    const VkPipelineStageFlags stages = VK_PIPELINE_STAGE_TRANSFER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    vkCmdPipelineBarrier(copies(), stages, stages, 0, 0, NULL, 0, NULL, 1, &(VkImageMemoryBarrier){
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
        .dstAccessMask = layout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL ? VK_ACCESS_TRANSFER_WRITE_BIT
            : layout == VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL ? VK_ACCESS_TRANSFER_READ_BIT : VK_ACCESS_SHADER_READ_BIT,
        .oldLayout = texture->layout,
        .newLayout = layout,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = texture->image,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
    });
    texture->layout = layout;
}

static void copy_rows(struct WGPUTextureImpl *texture, const struct Place *from, uint32_t top, uint32_t rows, uint32_t row_pixels) {
    change_layout(texture, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    vkCmdCopyBufferToImage(copies(), from->buffer, texture->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &(VkBufferImageCopy){
        .bufferOffset = from->offset,
        .bufferRowLength = row_pixels,
        .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
        .imageOffset = { 0, (int32_t)top, 0 },
        .imageExtent = { texture->width, rows, 1 },
    });
    change_layout(texture, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}

// The glyphs. `ui` thinks that there are 2048 rows of them, and nearly always the first 256 are enough.
// ui_shader.wgsl gets a line that asks how many there are, see scripts/build-shader.sh.
static struct WGPUTextureImpl glyphs = { .is_glyphs = true };
static bool no_glyphs;       // Nothing was written to it yet.

// A larger or a new texture for the glyphs, with zeros where nothing was written.
static bool renew_glyphs(uint32_t rows, bool keep) {
    struct WGPUTextureImpl old = glyphs, made = { .is_glyphs = true };
    if (!begin_work() || !make_image(&made, VK_FORMAT_R8_UNORM, 2048, rows)) return false;
    change_layout(&made, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    vkCmdClearColorImage(copies(), made.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &(VkClearColorValue){ 0 }, 1,
        &(VkImageSubresourceRange){ VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 });
    if (keep && old.image) {
        change_layout(&made, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        change_layout(&old, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        vkCmdCopyImage(copies(), old.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, made.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &(VkImageCopy){
            .srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
            .dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
            .extent = { old.width, old.height, 1 },
        });
    }
    change_layout(&made, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    drop_image(&old);
    glyphs = made;
    no_glyphs = !keep;
    return true;
}

// The first work that the graphics card gets is the texture for the glyphs. The system finds memory for the
// driver then, which takes most of a millisecond, so this happens before `ui` asks for the first frame.
void vulkan_draw_ahead(void) {
    if (renew_glyphs(FIRST_ROWS, false)) send();
    // It was not sent, so the first frame starts from nothing.
    if (now) vulkan_forget_drawing();
}

// `ui` keeps its own copy of the glyphs, 4 MB, and clears it twice while Vein starts. Clearing it the usual
// way takes 1 ms and all that memory. The system can take the memory back instead: it then reads as zero,
// and gets memory again where a glyph comes. This only works for memory from `calloc`, which `ui` uses.
// This one replaces the function of the C library for Vein's own code. `__memset_chk` is the same function
// there. When the compiler can see that there is room enough, it makes that `memset` again.
extern void *__memset_chk(void *at, int byte, size_t size, size_t room);
HIDDEN void *memset(void *at, int byte, size_t size) {
    size_t room = SIZE_MAX;
    __asm__("" : "+r"(room));
    if (__builtin_expect(size == GLYPH_BYTES, 0) && byte == 0) {
        // The largest page that Linux has. It would round a smaller part up to whole pages.
        const uintptr_t page = 64 << 10, start = ((uintptr_t)at + page - 1) / page * page, end = ((uintptr_t)at + size) / page * page;
        if (madvise((void *)start, end - start, MADV_DONTNEED) == 0) {
            __memset_chk(at, 0, start - (uintptr_t)at, room);
            __memset_chk((void *)end, 0, (uintptr_t)at + size - end, room);
            return at;
        }
    }
    return __memset_chk(at, byte, size, room);
}

static bool is_empty(const uint8_t *row, size_t width) {
    uint8_t all = 0;
    for (size_t i = 0; i < width; i++) all |= row[i];
    return !all;
}

// How many rows there are when the empty ones at the end don't count. Most of them never got memory, so
// they are zero, and reading them would take 1 ms. Linux says for each page in 8 bytes whether it is in
// memory or swapped out. Without that answer this reads them all.
static uint32_t rows_with_glyphs(const uint8_t *bytes, uint32_t rows, uint32_t width) {
    static uint64_t pages[GLYPH_BYTES / 4096 + 1];
    const size_t page = (size_t)sysconf(_SC_PAGESIZE), first = (uintptr_t)bytes / page;
    const size_t size = (((uintptr_t)bytes + (size_t)rows * width - 1) / page - first + 1) * sizeof pages[0];
    const int file = size <= sizeof pages ? open("/proc/self/pagemap", O_RDONLY | O_CLOEXEC) : -1;
    const bool known = file >= 0 && pread(file, pages, size, (off_t)(first * sizeof pages[0])) == (ssize_t)size;
    if (file >= 0) close(file);
    for (; rows > 0; rows--) {
        const uint8_t *row = bytes + (size_t)(rows - 1) * width;
        bool has_memory = !known;
        for (size_t i = (uintptr_t)row / page; !has_memory && i <= ((uintptr_t)row + width - 1) / page; i++) has_memory = pages[i - first] >> 62;
        if (has_memory && !is_empty(row, width)) break;
    }
    return rows;
}

// The emoji that `ui` draws among letters, in a texture that it makes for the first one. Unlike the glyphs
// it has all its rows from the start, with zeros where nothing was written.
static bool make_emoji(struct WGPUTextureImpl *texture) {
    if (!begin_work() || !make_image(texture, VK_FORMAT_B8G8R8A8_UNORM, texture->width, texture->height)) return false;
    change_layout(texture, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    vkCmdClearColorImage(copies(), texture->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &(VkClearColorValue){ 0 }, 1,
        &(VkImageSubresourceRange){ VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 });
    change_layout(texture, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    return true;
}

static void write_emoji(struct WGPUTextureImpl *texture, void const *data, uint32_t top, uint32_t rows) {
    struct Place place;
    const size_t size = (size_t)rows * texture->width * 4;
    uint8_t *bytes = rows ? take_place(size, false, &place) : NULL;
    if (!bytes) return;
    memcpy(bytes, data, size);
    copy_rows(texture, &place, top, rows, texture->width);
}

// `ui` only writes glyphs and emoji this way, in whole rows. The texture of the glyphs has no image of its own.
void wgpuQueueWriteTexture(WGPUQueue queue, WGPUTexelCopyTextureInfo const *to, void const *data, size_t size, WGPUTexelCopyBufferLayout const *layout, WGPUExtent3D const *extent) {
    (void)queue; (void)layout; (void)size;
    if (to->texture->image) { write_emoji(to->texture, data, to->origin.y, extent->height); return; }
    const uint32_t width = to->texture->width, top = to->origin.y;
    uint32_t rows = extent->height;
    const bool all = rows == to->texture->height;
    if (all) rows = rows_with_glyphs(data, rows, width);
    uint32_t height = all || !glyphs.image ? FIRST_ROWS : glyphs.height;
    while (height < top + rows) height *= 2;
    if ((all && !no_glyphs) || height != glyphs.height) if (!renew_glyphs(height, !all)) return;
    struct Place place;
    uint8_t *bytes = rows ? take_place((VkDeviceSize)rows * width, false, &place) : NULL;
    if (!bytes) return;
    memcpy(bytes, data, (size_t)rows * width);
    no_glyphs = false;
    copy_rows(&glyphs, &place, top, rows, width);
}

WGPUTexture wgpuDeviceCreateTexture(WGPUDevice device, WGPUTextureDescriptor const *descriptor) {
    (void)device;
    WGPUTexture texture = calloc(1, sizeof *texture);
    if (!texture) { vulkan_failed(WGPUErrorType_OutOfMemory, "a picture"); return NULL; }
    texture->width = descriptor->size.width;
    texture->height = descriptor->size.height;
    if (descriptor->format == WGPUTextureFormat_R8Unorm) {
        if ((size_t)texture->width * texture->height != GLYPH_BYTES) fprintf(stderr, "vein: `ui` has room for more or fewer glyphs than GLYPH_BYTES in vulkan_draw.c\n");
        return texture;
    }
    if (!vulkan_is_lost() && descriptor->format == WGPUTextureFormat_RGBA8UnormSrgb && vulkan_has_device()
        && make_image(texture, VK_FORMAT_R8G8B8A8_SRGB, texture->width, texture->height)) return texture;
    if (!vulkan_is_lost() && descriptor->format == WGPUTextureFormat_BGRA8Unorm && vulkan_has_device() && make_emoji(texture)) return texture;
    free(texture);
    return NULL;
}

// The shader works out from this where a pixel is. The images of the window can have another size than `ui`
// asked for, and the viewport has the size that it asked for.
static VkExtent2D size_of(WGPUTexture texture) {
    struct Target target;
    if (texture == &vulkan_window_texture) return vulkan_target(&target) ? target.asked : (VkExtent2D){ 0 };
    return (VkExtent2D){ texture->width, texture->height };
}
uint32_t wgpuTextureGetWidth(WGPUTexture texture) { return size_of(texture).width; }
uint32_t wgpuTextureGetHeight(WGPUTexture texture) { return size_of(texture).height; }

// The view goes with its texture.
WGPUTextureView wgpuTextureCreateView(WGPUTexture texture, WGPUTextureViewDescriptor const *descriptor) { (void)descriptor; return (WGPUTextureView)texture; }
void wgpuTextureViewRelease(WGPUTextureView view) { (void)view; }

void wgpuTextureRelease(WGPUTexture texture) {
    if (texture == &vulkan_window_texture) return;
    drop_image(texture);
    free(texture);
}

void wgpuCommandEncoderCopyBufferToTexture(WGPUCommandEncoder encoder, WGPUTexelCopyBufferInfo const *from, WGPUTexelCopyTextureInfo const *to, WGPUExtent3D const *extent) {
    (void)encoder;
    if (now && from->buffer->work == now->number) copy_rows(to->texture, &from->buffer->place, to->origin.y, extent->height, from->layout.bytesPerRow / 4);
}

// --- What a pipeline reads. The buffers and the glyphs of a frame, or one picture.
struct WGPUBindGroupImpl {
    WGPUBuffer buffers[FRAME_PARTS];
    VkDescriptorPool pool;
    VkDescriptorSet set;
};

WGPUBindGroup wgpuDeviceCreateBindGroup(WGPUDevice device, WGPUBindGroupDescriptor const *descriptor) {
    (void)device;
    // The last thing that `ui` makes before it says that the window works.
    WGPUBindGroup group = vulkan_has_device() ? calloc(1, sizeof *group) : NULL;
    if (!group) { vulkan_failed(WGPUErrorType_OutOfMemory, "the graphics card did not open"); return NULL; }
    if (descriptor->entryCount == FRAME_PARTS) {
        for (int i = 0; i < FRAME_PARTS; i++) group->buffers[descriptor->entries[i].binding] = descriptor->entries[i].buffer;
        return group;
    }
    // A picture and its sampler.
    if (descriptor->entryCount != 2) {
        fprintf(stderr, "vein: `ui` gives the shader more or less than FRAME_PARTS in vulkan.h\n");
        free(group);
        return NULL;
    }
    VkResult answer = vkCreateDescriptorPool(vk.device, &(VkDescriptorPoolCreateInfo){
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets = 1,
        .poolSizeCount = 2,
        .pPoolSizes = (VkDescriptorPoolSize[]){ { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1 }, { VK_DESCRIPTOR_TYPE_SAMPLER, 1 } },
    }, NULL, &group->pool);
    if (answer == VK_SUCCESS) answer = vkAllocateDescriptorSets(vk.device, &(VkDescriptorSetAllocateInfo){
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = group->pool, .descriptorSetCount = 1, .pSetLayouts = &vk.picture_set,
    }, &group->set);
    if (answer != VK_SUCCESS) {
        vulkan_worked(answer, "a picture");
        vkDestroyDescriptorPool(vk.device, group->pool, NULL);
        free(group);
        return NULL;
    }
    const VkDescriptorImageInfo info = {
        .sampler = *(const VkSampler *)descriptor->entries[1].sampler,
        .imageView = ((WGPUTexture)descriptor->entries[0].textureView)->view, .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    };
    VkWriteDescriptorSet writes[2];
    for (uint32_t i = 0; i < 2; i++) writes[i] = (VkWriteDescriptorSet){
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet = group->set,
        .dstBinding = i,
        .descriptorCount = 1,
        .descriptorType = i ? VK_DESCRIPTOR_TYPE_SAMPLER : VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
        .pImageInfo = &info,
    };
    vkUpdateDescriptorSets(vk.device, 2, writes, 0, NULL);
    return group;
}

void wgpuBindGroupRelease(WGPUBindGroup group) {
    if (group->pool) throw_away((struct Waste){ .pool = group->pool });
    free(group);
}

// --- Commands. There is one encoder at a time. What it copies stays when it is released early, and what
// it draws is forgotten then.
static bool finished, has_set, can_draw;

static void forget_frame(void) {
    if (!now || !now->has_drawing) return;
    vkResetCommandBuffer(now->drawing, 0);
    now->has_drawing = false;
}

WGPUCommandEncoder wgpuDeviceCreateCommandEncoder(WGPUDevice device, WGPUCommandEncoderDescriptor const *descriptor) {
    (void)descriptor;
    finished = false;
    return (WGPUCommandEncoder)device;
}

WGPUCommandBuffer wgpuCommandEncoderFinish(WGPUCommandEncoder encoder, WGPUCommandBufferDescriptor const *descriptor) {
    (void)descriptor;
    finished = true;
    return (WGPUCommandBuffer)encoder;
}

void wgpuCommandEncoderRelease(WGPUCommandEncoder encoder) { (void)encoder; if (!finished) forget_frame(); }
void wgpuCommandBufferRelease(WGPUCommandBuffer commands) { (void)commands; forget_frame(); }
void wgpuQueueSubmit(WGPUQueue queue, size_t count, WGPUCommandBuffer const *commands) { (void)queue; (void)count; (void)commands; send(); }

WGPURenderPassEncoder wgpuCommandEncoderBeginRenderPass(WGPUCommandEncoder encoder, WGPURenderPassDescriptor const *descriptor) {
    struct Target target;
    if (!vulkan_target(&target) || !begin_work() || (!glyphs.image && !renew_glyphs(FIRST_ROWS, false))) return NULL;
    struct Rows rows;
    const bool kept = rows_to_draw(target.image, &rows) && rows.top < (int32_t)target.size.height;
    if (!kept) rows.top = 0;
    if (!kept || rows.bottom > (int32_t)target.size.height) rows.bottom = (int32_t)target.size.height;
    rows_drawing(target.image);
    const VkRect2D part = { { 0, rows.top }, { target.size.width, (uint32_t)(rows.bottom - rows.top) } };
    const WGPUColor clear = descriptor->colorAttachments[0].clearValue;
    VkClearValue color = { .color.float32 = { (float)clear.r, (float)clear.g, (float)clear.b, (float)clear.a } };
    // `ui` clears to its own grey. When it asks for a window that one can see through, that stays.
    if (clear.a == 1.0) chosen_clear_color(color.color.float32);
    VkCommandBuffer commands = recording(now->drawing, &now->has_drawing);
    has_set = can_draw = false;
    vkCmdBeginRenderPass(commands, &(VkRenderPassBeginInfo){
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
        .renderPass = kept ? vk.pass_kept : vk.pass_new,
        .framebuffer = target.picture,
        .renderArea = part,
        .clearValueCount = 1,
        .pClearValues = &color,
    }, VK_SUBPASS_CONTENTS_INLINE);
    // The shader has the bottom of the window at -1 and the top at 1, the other way around than Vulkan.
    const float height = (float)target.asked.height;
    vkCmdSetViewport(commands, 0, 1, &(VkViewport){ 0, height, (float)target.asked.width, -height, 0, 1 });
    vkCmdSetScissor(commands, 0, 1, &part);
    return (WGPURenderPassEncoder)encoder;
}

void wgpuRenderPassEncoderSetBindGroup(WGPURenderPassEncoder pass, uint32_t index, WGPUBindGroup group, size_t offsets, uint32_t const *offset) {
    (void)pass; (void)offsets; (void)offset;
    // `ui` sets this one again before it draws pictures. It may not change in between.
    if (index == 0 && !has_set) {
        VkDescriptorBufferInfo places[FRAME_PARTS];
        VkWriteDescriptorSet writes[FRAME_PARTS];
        const VkDescriptorImageInfo glyph_info = { .imageView = glyphs.view, .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        uint32_t count = 0;
        for (uint32_t i = 0; i < FRAME_PARTS; i++) {
            if (i == 7) continue;   // The sampler is part of the layout.
            const WGPUBuffer buffer = group->buffers[i];
            // Nothing draws with a buffer that this frame didn't write.
            const bool written = buffer && buffer->work == now->number;
            places[i] = written ? (VkDescriptorBufferInfo){ buffer->place.buffer, buffer->place.offset, buffer->place.size }
                : (VkDescriptorBufferInfo){ now->block.buffer, 0, PLACE };
            writes[count++] = (VkWriteDescriptorSet){
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .dstSet = now->set,
                .dstBinding = i,
                .descriptorCount = 1,
                .descriptorType = i == 6 ? VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE : vulkan_buffer_kind(i),
                .pBufferInfo = &places[i],
                .pImageInfo = &glyph_info,
            };
        }
        vkUpdateDescriptorSets(vk.device, count, writes, 0, NULL);
        has_set = true;
    }
    vkCmdBindDescriptorSets(now->drawing, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.layout, index, 1, index ? &group->set : &now->set, 0, NULL);
}

void wgpuRenderPassEncoderSetPipeline(WGPURenderPassEncoder pass, WGPURenderPipeline pipeline) {
    (void)pass;
    const VkPipeline made = vulkan_pipeline((int)(uintptr_t)pipeline - 1);
    can_draw = made != VK_NULL_HANDLE;
    if (can_draw) vkCmdBindPipeline(now->drawing, VK_PIPELINE_BIND_POINT_GRAPHICS, made);
    else vulkan_worked(VK_ERROR_UNKNOWN, "making a pipeline");
}

void wgpuRenderPassEncoderDraw(WGPURenderPassEncoder pass, uint32_t vertices, uint32_t instances, uint32_t vertex, uint32_t instance) {
    (void)pass;
    if (can_draw) vkCmdDraw(now->drawing, vertices, instances, vertex, instance);
}

void wgpuRenderPassEncoderEnd(WGPURenderPassEncoder pass) { (void)pass; vkCmdEndRenderPass(now->drawing); }
void wgpuRenderPassEncoderRelease(WGPURenderPassEncoder pass) { (void)pass; }

WGPUBool wgpuDevicePoll(WGPUDevice device, WGPUBool wait, WGPUSubmissionIndex const *index) {
    (void)device; (void)index;
    if (vulkan_is_lost() || !vulkan_has_device()) return true;
    // `ui` asks this right after it sent a frame. The answer is always no then, and it costs the driver a
    // fifth of the time of a key. The next frame asks again.
    if (wait) vulkan_wait_for(sent);
    return true;
}

// Call this when the graphics card is idle, before it closes.
void vulkan_forget_drawing(void) {
    now = NULL;
    drop_image(&glyphs);
    glyphs = (struct WGPUTextureImpl){ .is_glyphs = true };
    for (size_t i = 0; i < waste_count; i++) destroy(&waste[i]);
    free(waste);
    waste = NULL;
    waste_count = waste_room = 0;
    for (size_t i = 0; i < sizeof works / sizeof works[0]; i++) {
        struct Work *w = &works[i];
        if (!w->commands) continue;
        destroy(&(struct Waste){ .pool = w->pool, .buffer = w->block.buffer, .memory = w->block.memory });
        vkDestroyFence(vk.device, w->finished, NULL);
        vkDestroyCommandPool(vk.device, w->commands, NULL);
        *w = (struct Work){ 0 };
    }
    sent = done = 0;
}

// --- Only for drawing without a window, to save a picture. Vein has no use for that.
void wgpuCommandEncoderCopyTextureToBuffer(WGPUCommandEncoder encoder, WGPUTexelCopyTextureInfo const *from, WGPUTexelCopyBufferInfo const *to, WGPUExtent3D const *extent) {
    (void)encoder; (void)from; (void)to; (void)extent;
}

WGPUFuture wgpuBufferMapAsync(WGPUBuffer buffer, WGPUMapMode mode, size_t offset, size_t size, WGPUBufferMapCallbackInfo info) {
    (void)buffer; (void)mode; (void)offset; (void)size;
    info.callback(WGPUMapAsyncStatus_Error, (WGPUStringView){ "", 0 }, info.userdata1, info.userdata2);
    return (WGPUFuture){ 0 };
}

void const *wgpuBufferGetConstMappedRange(WGPUBuffer buffer, size_t offset, size_t size) { (void)buffer; (void)offset; (void)size; return NULL; }
