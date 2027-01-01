// Opens the graphics card and makes the pipelines, see vulkan.h. That takes most of the time in which a
// window opens, so it happens on another thread and starts before `ui` asks. The functions of wgpu
// here answer at once, and wait only for what they need.
#define _GNU_SOURCE
#include "vulkan.h"
#include <dlfcn.h>
#include <malloc.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define DEFINE(name) PFN_##name name;
INSTANCE_FUNCTIONS(DEFINE)
DEVICE_FUNCTIONS(DEFINE)
#undef DEFINE
PFN_vkGetPhysicalDeviceSurfaceCapabilities2KHR vkGetPhysicalDeviceSurfaceCapabilities2KHR;

struct Vk vk;

// The shader of `ui`, compiled by scripts/build-shader.sh, and the text it was made from.
static const _Alignas(4) unsigned char shader[] = {
#embed "ui_shader.spv"
};
static const char shader_text[] = {
#embed "ui_shader.wgsl"
};

// How far the thread is.
enum { CLOSED, OPENING, HAS_CARDS, HAS_DEVICE };
static _Atomic int step;
static _Atomic bool ended, stop;
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t moved = PTHREAD_COND_INITIALIZER;
static pthread_t thread;
static bool threaded, in_use;
// The thread draws ahead. Nobody else uses the device yet, and nobody hears about what doesn't work: the
// first frame does the same again then.
static _Thread_local bool ahead;

// The cards that can draw, the fast ones first.
static VkPhysicalDevice cards[8];
static uint32_t families[8];
static uint32_t card_count, chosen;

static void reached(int now) {
    pthread_mutex_lock(&mutex);
    step = now;
    pthread_cond_broadcast(&moved);
    pthread_mutex_unlock(&mutex);
}

// Waits until the thread is this far. False when it gave up before that.
static bool wait_until(int wanted) {
    if (step >= wanted) return true;
    pthread_mutex_lock(&mutex);
    while (step < wanted && !ended && step != CLOSED) pthread_cond_wait(&moved, &mutex);
    pthread_mutex_unlock(&mutex);
    return step >= wanted;
}

bool vulkan_has_device(void) { return ahead || wait_until(HAS_DEVICE); }

static bool open_instance(void) {
    static PFN_vkGetInstanceProcAddr find;
    if (!find) {
        void *library = dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL);
        if (library) *(void **)&find = dlsym(library, "vkGetInstanceProcAddr");
        if (!find) return false;
    }
    PFN_vkCreateInstance create = (PFN_vkCreateInstance)find(NULL, "vkCreateInstance");
    if (!create) return false;
    // Asking which extensions there are makes the loader open every driver once more. So this asks for
    // all of them, and for fewer when the answer is that one is missing.
    static const char *const names[] = {
        VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME, VK_KHR_XCB_SURFACE_EXTENSION_NAME,
        VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME, VK_EXT_SURFACE_MAINTENANCE_1_EXTENSION_NAME,
    };
    static const char *const without_wayland[] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_XCB_SURFACE_EXTENSION_NAME };
    static const struct { const char *const *names; uint32_t count; } tries[] = { { names, 5 }, { names, 3 }, { names, 2 }, { without_wayland, 2 } };
    VkResult answer = VK_ERROR_EXTENSION_NOT_PRESENT;
    size_t i = 0;
    for (; i < sizeof tries / sizeof tries[0]; i++) {
        answer = create(&(VkInstanceCreateInfo){
            .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
            .pApplicationInfo = &(VkApplicationInfo){ .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .pApplicationName = "vein", .apiVersion = VK_API_VERSION_1_1 },
            .enabledExtensionCount = tries[i].count,
            .ppEnabledExtensionNames = tries[i].names,
        }, NULL, &vk.instance);
        if (answer != VK_ERROR_EXTENSION_NOT_PRESENT) break;
    }
    if (answer != VK_SUCCESS) { vk.instance = NULL; return false; }
#define FIND(name) name = (PFN_##name)find(vk.instance, #name);
    INSTANCE_FUNCTIONS(FIND)
#undef FIND
    vkGetPhysicalDeviceSurfaceCapabilities2KHR = i > 0 ? NULL
        : (PFN_vkGetPhysicalDeviceSurfaceCapabilities2KHR)find(vk.instance, "vkGetPhysicalDeviceSurfaceCapabilities2KHR");
    return true;
}

// The first queue that draws, or -1. Every driver has one that also shows windows.
static int drawing_family(VkPhysicalDevice card) {
    VkQueueFamilyProperties all[16];
    uint32_t count = 16;
    vkGetPhysicalDeviceQueueFamilyProperties(card, &count, all);
    for (uint32_t i = 0; i < count; i++) if (all[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) return (int)i;
    return -1;
}

// A driver that draws on the processor comes last. Otherwise the order is that of the Vulkan loader.
static void find_cards(void) {
    VkPhysicalDevice all[8];
    uint32_t count = 8;
    card_count = 0;
    const VkResult answer = vkEnumeratePhysicalDevices(vk.instance, &count, all);
    if (answer != VK_SUCCESS && answer != VK_INCOMPLETE) return;
    for (int slow = 0; slow < 2; slow++) {
        for (uint32_t i = 0; i < count; i++) {
            VkPhysicalDeviceProperties about;
            vkGetPhysicalDeviceProperties(all[i], &about);
            const int family = drawing_family(all[i]);
            if ((about.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU) != slow || about.apiVersion < VK_API_VERSION_1_1 || family < 0) continue;
            cards[card_count] = all[i];
            families[card_count++] = (uint32_t)family;
        }
    }
}

// `ui` asks about the card while the thread opens it, so this comes before HAS_CARDS.
static void choose_card(uint32_t card) {
    chosen = card;
    if (card >= card_count) return;
    vk.card = cards[card];
    vk.family = families[card];
    vkGetPhysicalDeviceProperties(vk.card, &vk.about);
    vkGetPhysicalDeviceMemoryProperties(vk.card, &vk.memory);
}

static bool open_device(void) {
    static VkExtensionProperties has[512];
    uint32_t count = 512;
    vkEnumerateDeviceExtensionProperties(vk.card, NULL, &count, has);
    vk.takes_rows = false;
    for (uint32_t i = 0; i < count; i++) vk.takes_rows |= strcmp(has[i].extensionName, VK_KHR_INCREMENTAL_PRESENT_EXTENSION_NAME) == 0;
    static const char *const names[] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_KHR_INCREMENTAL_PRESENT_EXTENSION_NAME };
    // Reading past the end of a buffer then stays inside of the memory that belongs to it.
    VkPhysicalDeviceFeatures can;
    vkGetPhysicalDeviceFeatures(vk.card, &can);
    const VkResult answer = vkCreateDevice(vk.card, &(VkDeviceCreateInfo){
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &(VkDeviceQueueCreateInfo){
            .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueFamilyIndex = vk.family, .queueCount = 1, .pQueuePriorities = &(float){ 1 },
        },
        .enabledExtensionCount = vk.takes_rows ? 2 : 1,
        .ppEnabledExtensionNames = names,
        .pEnabledFeatures = &(VkPhysicalDeviceFeatures){ .robustBufferAccess = can.robustBufferAccess },
    }, NULL, &vk.device);
    if (answer != VK_SUCCESS) { vk.device = NULL; return false; }
#define FIND(name) name = (PFN_##name)vkGetDeviceProcAddr(vk.device, #name);
    DEVICE_FUNCTIONS(FIND)
#undef FIND
    vkGetDeviceQueue(vk.device, vk.family, 0, &vk.queue);
    return true;
}

static VkSampler make_sampler(VkFilter filter) {
    VkSampler sampler = VK_NULL_HANDLE;
    vkCreateSampler(vk.device, &(VkSamplerCreateInfo){
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = filter,
        .minFilter = filter,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
    }, NULL, &sampler);
    return sampler;
}

static VkRenderPass make_pass(VkImageLayout before) {
    VkRenderPass pass = VK_NULL_HANDLE;
    vkCreateRenderPass(vk.device, &(VkRenderPassCreateInfo){
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
        .attachmentCount = 1,
        .pAttachments = &(VkAttachmentDescription){
            .format = WINDOW_FORMAT,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            // Only clears the part that gets drawn.
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
            .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .initialLayout = before,
            .finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
        },
        .subpassCount = 1,
        .pSubpasses = &(VkSubpassDescription){
            .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
            .colorAttachmentCount = 1,
            .pColorAttachments = &(VkAttachmentReference){ .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL },
        },
        .dependencyCount = 2,
        .pDependencies = (VkSubpassDependency[]){
            // The image is free from the stage on that waits for the semaphore, see vulkan_draw.c.
            {
                .srcSubpass = VK_SUBPASS_EXTERNAL,
                .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                .dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
            },
            {
                .dstSubpass = VK_SUBPASS_EXTERNAL,
                .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                .dstStageMask = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
                .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
            },
        },
    }, NULL, &pass);
    return pass;
}

static VkDescriptorSetLayout make_set(uint32_t count, const VkDescriptorSetLayoutBinding *bindings) {
    VkDescriptorSetLayout layout = VK_NULL_HANDLE;
    vkCreateDescriptorSetLayout(vk.device, &(VkDescriptorSetLayoutCreateInfo){
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = count, .pBindings = bindings,
    }, NULL, &layout);
    return layout;
}

// The numbers of the frame and the size of its picture are small. The other buffers are lists.
VkDescriptorType vulkan_buffer_kind(uint32_t part) {
    return part == 0 || part == 9 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
}

// What all pipelines share: the numbers behind `@group` and `@binding` in ui_shader.wgsl.
static bool make_layouts(void) {
    const VkShaderStageFlags both = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    vk.nearest = make_sampler(VK_FILTER_NEAREST);
    vk.linear = make_sampler(VK_FILTER_LINEAR);
    vk.pass_new = make_pass(VK_IMAGE_LAYOUT_UNDEFINED);
    vk.pass_kept = make_pass(VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
    VkDescriptorSetLayoutBinding frame[FRAME_PARTS];
    for (uint32_t i = 0; i < FRAME_PARTS; i++) {
        frame[i] = (VkDescriptorSetLayoutBinding){ i, vulkan_buffer_kind(i), 1, both, NULL };
    }
    frame[6] = (VkDescriptorSetLayoutBinding){ 6, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL };
    frame[7] = (VkDescriptorSetLayoutBinding){ 7, VK_DESCRIPTOR_TYPE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, &vk.nearest };
    const VkDescriptorSetLayoutBinding picture[] = {
        { 0, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL },
        { 1, VK_DESCRIPTOR_TYPE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL },
    };
    if (!vk.nearest || !vk.linear || !vk.pass_new || !vk.pass_kept) return false;
    vk.frame_set = make_set(FRAME_PARTS, frame);
    vk.picture_set = make_set(2, picture);
    if (!vk.frame_set || !vk.picture_set) return false;
    return vkCreatePipelineLayout(vk.device, &(VkPipelineLayoutCreateInfo){
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 2, .pSetLayouts = (VkDescriptorSetLayout[]){ vk.frame_set, vk.picture_set },
    }, NULL, &vk.layout) == VK_SUCCESS;
}

// In the order of the first enum in vulkan.h: the first window needs quads and glyphs, and maybe never the rest.
static const struct { const char *vertex, *fragment; VkBlendFactor source; } parts[PIPELINES] = {
    [QUAD]     = { "quad_vs", "quad_fs", VK_BLEND_FACTOR_ONE },
    [VIBRANCY] = { "quad_vs", "vibrancy_fs", VK_BLEND_FACTOR_ZERO },
    [GLYPH]    = { "glyph_vs", "glyph_fs", VK_BLEND_FACTOR_ONE },
    [TRIANGLE] = { "tri_vs", "tri_fs", VK_BLEND_FACTOR_ONE },
    [STROKE]   = { "stroke_vs", "stroke_fs", VK_BLEND_FACTOR_ONE },
    [PICTURE]  = { "image_vs", "image_fs", VK_BLEND_FACTOR_ONE },
    [COLOR_GLYPH] = { "glyph_vs", "color_glyph_fs", VK_BLEND_FACTOR_ONE },
};

static VkPipeline make_pipeline(VkShaderModule module, int which) {
    VkPipelineShaderStageCreateInfo stages[2] = {
        { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = module, .pName = parts[which].vertex },
        { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = module, .pName = parts[which].fragment },
    };
    VkPipeline made = VK_NULL_HANDLE;
    const VkResult answer = vkCreateGraphicsPipelines(vk.device, VK_NULL_HANDLE, 1, &(VkGraphicsPipelineCreateInfo){
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .stageCount = 2,
        .pStages = stages,
        .pVertexInputState = &(VkPipelineVertexInputStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO },
        .pInputAssemblyState = &(VkPipelineInputAssemblyStateCreateInfo){
            .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
        },
        .pViewportState = &(VkPipelineViewportStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .scissorCount = 1 },
        .pRasterizationState = &(VkPipelineRasterizationStateCreateInfo){ .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .lineWidth = 1 },
        .pMultisampleState = &(VkPipelineMultisampleStateCreateInfo){
            .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
        },
        .pColorBlendState = &(VkPipelineColorBlendStateCreateInfo){
            .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
            .attachmentCount = 1,
            .pAttachments = &(VkPipelineColorBlendAttachmentState){
                .blendEnable = VK_TRUE,
                .srcColorBlendFactor = parts[which].source,
                .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                .srcAlphaBlendFactor = parts[which].source,
                .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
            },
        },
        .pDynamicState = &(VkPipelineDynamicStateCreateInfo){
            .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
            .dynamicStateCount = 2,
            .pDynamicStates = (VkDynamicState[]){ VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR },
        },
        .layout = vk.layout,
        .renderPass = vk.pass_new,
    }, NULL, &made);
    return answer == VK_SUCCESS ? made : VK_NULL_HANDLE;
}

// Who gets to a pipeline first makes it. Normally the thread has them all before the first frame needs one.
// Without the shader cache of the driver they take 10 to 90 ms each, and then the main thread helps.
enum { WAITING, MAKING, MADE, FAILED };
static _Atomic int made[PIPELINES];
static VkShaderModule module;

static bool make_one(int which) {
    int waiting = WAITING;
    if (!atomic_compare_exchange_strong(&made[which], &waiting, MAKING)) return false;
    vk.pipelines[which] = make_pipeline(module, which);
    pthread_mutex_lock(&mutex);
    made[which] = vk.pipelines[which] ? MADE : FAILED;
    pthread_cond_broadcast(&moved);
    pthread_mutex_unlock(&mutex);
    return true;
}

VkPipeline vulkan_pipeline(int which) {
    if (made[which] == MADE) return vk.pipelines[which];
    if (!vulkan_has_device()) return VK_NULL_HANDLE;
    make_one(which);
    // Another thread is making it, so this one makes what else the first window needs.
    for (int i = 0; made[which] == MAKING && i < STROKE; i++) make_one(i);
    pthread_mutex_lock(&mutex);
    while (made[which] == MAKING) pthread_cond_wait(&moved, &mutex);
    pthread_mutex_unlock(&mutex);
    return vk.pipelines[which];
}

static bool make_module(void) {
    return vkCreateShaderModule(vk.device, &(VkShaderModuleCreateInfo){
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = sizeof shader, .pCode = (const uint32_t *)shader,
    }, NULL, &module) == VK_SUCCESS;
}

static void *open_all(void *again) {
    if (again || open_instance()) {
        if (!again) {
            find_cards();
            choose_card(0);
            reached(HAS_CARDS);
        }
        if (card_count && open_device() && make_layouts() && make_module()) {
            ahead = true;
            vulkan_draw_ahead();
            ahead = false;
            reached(HAS_DEVICE);
            for (int i = 0; !stop && i < PIPELINES; i++) make_one(i);
            // Nobody starts another one now, and the shader takes some memory.
            bool making = false;
            for (int i = 0; i < PIPELINES; i++) making |= made[i] == WAITING || made[i] == MAKING;
            if (!making) { vkDestroyShaderModule(vk.device, module, NULL); module = VK_NULL_HANDLE; }
        }
    }
    // The compiler of the driver leaves a few MB of free memory behind.
    malloc_trim(0);
    pthread_mutex_lock(&mutex);
    ended = true;
    pthread_cond_broadcast(&moved);
    pthread_mutex_unlock(&mutex);
    return NULL;
}

static void start_thread(bool again) {
    ended = stop = false;
    step = again ? HAS_CARDS : OPENING;
    static char yes;
    threaded = pthread_create(&thread, NULL, open_all, again ? &yes : NULL) == 0;
    if (!threaded) open_all(again ? &yes : NULL);
}

static void end_thread(void) {
    stop = true;
    if (threaded) pthread_join(thread, NULL);
    threaded = false;
}

static void close_device(void) {
    if (!vk.device) return;
    vkDeviceWaitIdle(vk.device);
    vulkan_forget_window();
    vulkan_forget_drawing();
    for (int i = 0; i < PIPELINES; i++) vkDestroyPipeline(vk.device, vk.pipelines[i], NULL);
    vkDestroyShaderModule(vk.device, module, NULL);
    module = VK_NULL_HANDLE;
    for (int i = 0; i < PIPELINES; i++) made[i] = WAITING;
    vkDestroyPipelineLayout(vk.device, vk.layout, NULL);
    vkDestroyDescriptorSetLayout(vk.device, vk.frame_set, NULL);
    vkDestroyDescriptorSetLayout(vk.device, vk.picture_set, NULL);
    vkDestroyRenderPass(vk.device, vk.pass_new, NULL);
    vkDestroyRenderPass(vk.device, vk.pass_kept, NULL);
    vkDestroySampler(vk.device, vk.nearest, NULL);
    vkDestroySampler(vk.device, vk.linear, NULL);
    vkDestroyDevice(vk.device, NULL);
    VkInstance instance = vk.instance;
    vk = (struct Vk){ .instance = instance };
}

static void close_all(void) {
    end_thread();
    close_device();
    if (vk.instance) vkDestroyInstance(vk.instance, NULL);
    vk = (struct Vk){ 0 };
    step = CLOSED;
    in_use = false;
}

// Call this as early as possible. No other thread may read the variables of the environment while they
// change, so set them before this and take them away after `vulkan_opened`.
void vulkan_open(void) {
    if (step != CLOSED) close_all();
    start_thread(false);
}

// Waits until the drivers are open, and closes what `ui` didn't take.
void vulkan_opened(void) {
    if (step == CLOSED) return;
    vulkan_has_device();
    if (!in_use) close_all();
}

// What `ui` hears about errors. It asks for two kinds in turn, and those asks can be inside of others.
static struct { WGPUErrorType type; bool failed; } scopes[16];
static int scope_count;
static WGPUDeviceLostCallbackInfo when_lost;
static WGPUUncapturedErrorCallbackInfo when_failed;
static bool lost;

bool vulkan_is_lost(void) { return lost; }

static WGPUStringView text(const char *s) { return (WGPUStringView){ s, strlen(s) }; }

void vulkan_failed(WGPUErrorType type, const char *what) {
    for (int i = scope_count < 16 ? scope_count : 16; i-- > 0;) {
        if (scopes[i].type != type) continue;
        scopes[i].failed = true;
        return;
    }
    const WGPUDevice device = (WGPUDevice)&vk;
    if (when_failed.callback) when_failed.callback(&device, type, text(what), when_failed.userdata1, when_failed.userdata2);
}

bool vulkan_worked(VkResult answer, const char *what) {
    if (answer >= VK_SUCCESS) return true;
    if (ahead) return false;
    if (answer == VK_ERROR_OUT_OF_HOST_MEMORY || answer == VK_ERROR_OUT_OF_DEVICE_MEMORY) {
        vulkan_failed(WGPUErrorType_OutOfMemory, what);
    } else if (!lost) {
        lost = true;
        fprintf(stderr, "vein: the graphics card stopped: %s gave %d\n", what, (int)answer);
        const WGPUDevice device = (WGPUDevice)&vk;
        if (when_lost.callback) when_lost.callback(&device, WGPUDeviceLostReason_Unknown, text(what), when_lost.userdata1, when_lost.userdata2);
        // A desktop shows a window with its first picture. Without one, Vein would go on where nobody sees it.
        if (!vulkan_has_shown()) _exit(1);
    }
    return false;
}

void wgpuDevicePushErrorScope(WGPUDevice device, WGPUErrorFilter filter) {
    (void)device;
    if (scope_count < 16) {
        scopes[scope_count].type = filter == WGPUErrorFilter_OutOfMemory ? WGPUErrorType_OutOfMemory : WGPUErrorType_Validation;
        scopes[scope_count].failed = false;
    }
    scope_count++;
}

WGPUFuture wgpuDevicePopErrorScope(WGPUDevice device, WGPUPopErrorScopeCallbackInfo info) {
    (void)device;
    if (scope_count > 0) scope_count--;
    const bool failed = scope_count < 16 && scopes[scope_count].failed;
    info.callback(WGPUPopErrorScopeStatus_Success, failed ? scopes[scope_count].type : WGPUErrorType_NoError, text(""), info.userdata1, info.userdata2);
    return (WGPUFuture){ 0 };
}

// Handles for what there is one of. Nothing is behind them.
#define ONLY(type) ((type)&vk)

WGPUInstance wgpuCreateInstance(WGPUInstanceDescriptor const *descriptor) {
    (void)descriptor;
    if (step == CLOSED) vulkan_open();
    in_use = true;
    lost = false;
    scope_count = 0;
    return ONLY(WGPUInstance);
}

void wgpuInstanceRelease(WGPUInstance instance) {
    (void)instance;
    close_all();
    when_lost = (WGPUDeviceLostCallbackInfo){ 0 };
    when_failed = (WGPUUncapturedErrorCallbackInfo){ 0 };
}

size_t wgpuInstanceEnumerateAdapters(WGPUInstance instance, WGPUInstanceEnumerateAdapterOptions const *options, WGPUAdapter *adapters) {
    (void)instance; (void)options; (void)adapters;
    return wait_until(HAS_CARDS) ? card_count : 0;
}

static bool can_show(uint32_t card, VkSurfaceKHR surface) {
    VkBool32 shows = VK_FALSE;
    if (vkGetPhysicalDeviceSurfaceSupportKHR(cards[card], families[card], surface, &shows) != VK_SUCCESS || !shows) return false;
    VkSurfaceFormatKHR formats[64];
    uint32_t count = 64;
    if (vkGetPhysicalDeviceSurfaceFormatsKHR(cards[card], surface, &count, formats) < VK_SUCCESS) return false;
    for (uint32_t i = 0; i < count; i++) {
        if (formats[i].format == WINDOW_FORMAT && formats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) return true;
    }
    return false;
}

// The thread already opened the first card, and nearly always that is the one.
WGPUFuture wgpuInstanceRequestAdapter(WGPUInstance instance, WGPURequestAdapterOptions const *options, WGPURequestAdapterCallbackInfo info) {
    (void)instance;
    uint32_t card = 0;
    if (!options || !options->compatibleSurface || !wait_until(HAS_CARDS)) card = card_count = 0;
    while (card < card_count && !can_show(card, *(VkSurfaceKHR *)options->compatibleSurface)) card++;
    if (card == card_count) {
        info.callback(WGPURequestAdapterStatus_Unavailable, NULL, text("no graphics card can show this window"), info.userdata1, info.userdata2);
        return (WGPUFuture){ 0 };
    }
    if (card != chosen) {
        end_thread();
        close_device();
        choose_card(card);
        start_thread(true);
    }
    info.callback(WGPURequestAdapterStatus_Success, ONLY(WGPUAdapter), text(""), info.userdata1, info.userdata2);
    return (WGPUFuture){ 0 };
}

// `ui` gets the device before it is there. `wgpuDeviceCreateBindGroup` waits for it.
WGPUFuture wgpuAdapterRequestDevice(WGPUAdapter adapter, WGPUDeviceDescriptor const *descriptor, WGPURequestDeviceCallbackInfo info) {
    (void)adapter;
    when_lost = descriptor->deviceLostCallbackInfo;
    when_failed = descriptor->uncapturedErrorCallbackInfo;
    info.callback(WGPURequestDeviceStatus_Success, ONLY(WGPUDevice), text(""), info.userdata1, info.userdata2);
    return (WGPUFuture){ 0 };
}

// `ui` reads these three. The two sizes are those that wgpu promises on every card.
WGPUStatus wgpuAdapterGetLimits(WGPUAdapter adapter, WGPULimits *limits) {
    (void)adapter;
    const uint32_t side = vk.about.limits.maxImageDimension2D, buffer = vk.about.limits.maxStorageBufferRange;
    limits->maxTextureDimension2D = side < 16384 ? side : 16384;
    limits->maxStorageBufferBindingSize = buffer < 128u << 20 ? buffer : 128u << 20;
    limits->maxBufferSize = 256u << 20;
    return WGPUStatus_Success;
}

WGPUStatus wgpuDeviceGetLimits(WGPUDevice device, WGPULimits *limits) { return wgpuAdapterGetLimits((WGPUAdapter)device, limits); }
WGPUQueue wgpuDeviceGetQueue(WGPUDevice device) { return (WGPUQueue)device; }
void wgpuInstanceProcessEvents(WGPUInstance instance) { (void)instance; }

// Drawing with another shader than the one that was compiled would give wrong pictures.
WGPUShaderModule wgpuDeviceCreateShaderModule(WGPUDevice device, WGPUShaderModuleDescriptor const *descriptor) {
    const WGPUStringView code = ((const WGPUShaderSourceWGSL *)descriptor->nextInChain)->code;
    if (code.length == sizeof shader_text && memcmp(code.data, shader_text, sizeof shader_text) == 0) return (WGPUShaderModule)device;
    fprintf(stderr, "vein: `ui` has another shader than ui_shader.wgsl, see scripts/build-shader.sh\n");
    return NULL;
}

WGPUBindGroupLayout wgpuDeviceCreateBindGroupLayout(WGPUDevice device, WGPUBindGroupLayoutDescriptor const *descriptor) { (void)descriptor; return (WGPUBindGroupLayout)device; }
WGPUPipelineLayout wgpuDeviceCreatePipelineLayout(WGPUDevice device, WGPUPipelineLayoutDescriptor const *descriptor) { (void)descriptor; return (WGPUPipelineLayout)device; }
// The handle is the place of the sampler, which the thread may still have to make.
WGPUSampler wgpuDeviceCreateSampler(WGPUDevice device, WGPUSamplerDescriptor const *descriptor) {
    (void)device;
    return (WGPUSampler)(descriptor->magFilter == WGPUFilterMode_Linear ? &vk.linear : &vk.nearest);
}

static bool is(WGPUStringView name, const char *wanted) { return name.length == strlen(wanted) && memcmp(name.data, wanted, name.length) == 0; }

// The handle is the number of the pipeline plus one. The thread makes them without being asked, so this
// only checks that `ui` means the same.
WGPURenderPipeline wgpuDeviceCreateRenderPipeline(WGPUDevice device, WGPURenderPipelineDescriptor const *descriptor) {
    (void)device;
    const WGPUColorTargetState *target = descriptor->fragment->targets;
    for (uintptr_t i = 0; i < PIPELINES; i++) {
        if (!is(descriptor->vertex.entryPoint, parts[i].vertex) || !is(descriptor->fragment->entryPoint, parts[i].fragment)) continue;
        const WGPUBlendFactor source = parts[i].source == VK_BLEND_FACTOR_ONE ? WGPUBlendFactor_One : WGPUBlendFactor_Zero;
        if (target->format == WGPUTextureFormat_BGRA8UnormSrgb && target->blend->color.srcFactor == source) return (WGPURenderPipeline)(i + 1);
    }
    fprintf(stderr, "vein: `ui` draws in a way that vulkan_open.c doesn't know\n");
    return NULL;
}

#define NOTHING_TO_RELEASE(X) \
    X(Adapter) X(BindGroupLayout) X(Device) X(PipelineLayout) X(Queue) X(RenderPipeline) X(Sampler) X(ShaderModule)
#define RELEASE(name) void wgpu##name##Release(WGPU##name handle) { (void)handle; }
NOTHING_TO_RELEASE(RELEASE)
