// The images of the window and showing them, see vulkan.h. Which rows of an image are out of date is in
// changed_area.c.
#include "vulkan.h"
#include <stdio.h>
#include <string.h>

#define IMAGES 16

static VkSurfaceKHR surface;
static VkSwapchainKHR chain;
static VkExtent2D size, asked;
static uint32_t image_count;
static struct Image { VkImageView view; VkFramebuffer picture; VkSemaphore drawn; } images[IMAGES];

// Signals that an image is free. One can be used again after the work that waited for it.
static struct Gate { VkSemaphore free; uint64_t work; } gates[5];
static struct Gate *gate;

// The image that the window gave us, or -1. It waits for a frame until `ui` asks for one.
static int image = -1;
static bool fits, taken, has_shown;

bool vulkan_has_shown(void) { return has_shown; }

int vulkan_waiting_image(void) { return fits && !taken ? image : -1; }

bool vulkan_target(struct Target *target) {
    if (image < 0 || !taken) return false;
    *target = (struct Target){ images[image].picture, size, asked, image };
    return true;
}

void vulkan_target_drawn(uint64_t work, VkSemaphore *before, VkSemaphore *after) {
    if (gate) { *before = gate->free; gate->work = work; }
    gate = NULL;
    *after = images[image].drawn;
}

static VkResult make_semaphore(VkSemaphore *semaphore) {
    return vkCreateSemaphore(vk.device, &(VkSemaphoreCreateInfo){ .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }, NULL, semaphore);
}

// Gets an image, unless there is one already.
static WGPUSurfaceGetCurrentTextureStatus take_image(bool may_wait) {
    if (image >= 0) return fits ? WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal : WGPUSurfaceGetCurrentTextureStatus_SuccessSuboptimal;
    struct Gate *next = &gates[0];
    for (size_t i = 0; i < sizeof gates / sizeof gates[0] && next->work > vulkan_known_done(); i++) if (gates[i].work < next->work) next = &gates[i];
    if (next->work > vulkan_known_done() && next->work > vulkan_done()) {
        if (!may_wait) return WGPUSurfaceGetCurrentTextureStatus_Timeout;
        vulkan_wait_for(next->work);
    }
    VkResult answer = next->free ? VK_SUCCESS : make_semaphore(&next->free);
    uint32_t index = 0;
    if (answer == VK_SUCCESS) answer = vkAcquireNextImageKHR(vk.device, chain, may_wait ? 1000000000 : 0, next->free, VK_NULL_HANDLE, &index);
    switch (answer) {
        case VK_SUCCESS: case VK_SUBOPTIMAL_KHR: break;
        case VK_TIMEOUT: case VK_NOT_READY: return WGPUSurfaceGetCurrentTextureStatus_Timeout;
        case VK_ERROR_OUT_OF_DATE_KHR: return WGPUSurfaceGetCurrentTextureStatus_Outdated;
        case VK_ERROR_SURFACE_LOST_KHR: return WGPUSurfaceGetCurrentTextureStatus_Lost;
        default: vulkan_worked(answer, "vkAcquireNextImageKHR"); return WGPUSurfaceGetCurrentTextureStatus_Error;
    }
    image = (int)index;
    fits = answer == VK_SUCCESS;
    gate = next;
    return take_image(false);
}

// It never waits. When no image is free, the next frame gets one the usual way. What goes wrong here goes
// wrong again for that frame, and `ui` hears about it then.
void vulkan_next_image(void) {
    if (chain && image < 0 && !vulkan_is_lost()) take_image(false);
}

// Nothing may be in use any more.
static void drop_images(void) {
    for (uint32_t i = 0; i < image_count; i++) {
        vkDestroyFramebuffer(vk.device, images[i].picture, NULL);
        vkDestroyImageView(vk.device, images[i].view, NULL);
        vkDestroySemaphore(vk.device, images[i].drawn, NULL);
    }
    memset(images, 0, sizeof images);
    image_count = 0;
    // An image that no frame used signals this one, and nothing waits for that any more.
    if (gate) { vkDestroySemaphore(vk.device, gate->free, NULL); gate->free = VK_NULL_HANDLE; }
    gate = NULL;
    image = -1;
    taken = fits = false;
    rows_new_images();
}

static VkResult make_images(void) {
    VkImage all[IMAGES];
    image_count = 0;
    uint32_t count = IMAGES;
    VkResult answer = vkGetSwapchainImagesKHR(vk.device, chain, &count, all);
    for (uint32_t i = 0; i < count && answer == VK_SUCCESS; i++) {
        struct Image *made = &images[image_count++];
        answer = vkCreateImageView(vk.device, &(VkImageViewCreateInfo){
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = all[i],
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = WINDOW_FORMAT,
            .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
        }, NULL, &made->view);
        if (answer == VK_SUCCESS) answer = vkCreateFramebuffer(vk.device, &(VkFramebufferCreateInfo){
            .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
            .renderPass = vk.pass_new,
            .attachmentCount = 1,
            .pAttachments = &made->view,
            .width = size.width,
            .height = size.height,
            .layers = 1,
        }, NULL, &made->picture);
        if (answer == VK_SUCCESS) answer = make_semaphore(&made->drawn);
    }
    return answer;
}

// What the window can do. `least` images are enough for showing them one after the other, and that can be
// fewer than for the other ways. Not every driver tells it apart.
static VkResult ask_window(VkSurfaceCapabilitiesKHR *can) {
    if (!vkGetPhysicalDeviceSurfaceCapabilities2KHR) return vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vk.card, surface, can);
    VkSurfaceCapabilities2KHR answer = { .sType = VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_2_KHR };
    const VkResult result = vkGetPhysicalDeviceSurfaceCapabilities2KHR(vk.card, &(VkPhysicalDeviceSurfaceInfo2KHR){
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SURFACE_INFO_2_KHR,
        .pNext = &(VkSurfacePresentModeEXT){ .sType = VK_STRUCTURE_TYPE_SURFACE_PRESENT_MODE_EXT, .presentMode = VK_PRESENT_MODE_FIFO_KHR },
        .surface = surface,
    }, &answer);
    *can = answer.surfaceCapabilities;
    return result;
}

static const struct { WGPUCompositeAlphaMode ours; VkCompositeAlphaFlagBitsKHR theirs; } alphas[] = {
    { WGPUCompositeAlphaMode_Opaque, VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR },
    { WGPUCompositeAlphaMode_Premultiplied, VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR },
    { WGPUCompositeAlphaMode_Unpremultiplied, VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR },
    { WGPUCompositeAlphaMode_Inherit, VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR },
};
enum { ALPHAS = sizeof alphas / sizeof alphas[0] };

static uint32_t between(uint32_t n, uint32_t least, uint32_t most) { return n < least ? least : n > most ? most : n; }

static VkResult make_chain(WGPUCompositeAlphaMode wanted) {
    VkSurfaceCapabilitiesKHR can;
    VkResult answer = ask_window(&can);
    if (answer != VK_SUCCESS) return answer;
    // Under X11 the window has a size, and it can be newer than the one that `ui` knows.
    size.width = between(asked.width, can.minImageExtent.width, can.maxImageExtent.width);
    size.height = between(asked.height, can.minImageExtent.height, can.maxImageExtent.height);
    if (size.width == 0 || size.height == 0) return VK_ERROR_OUT_OF_DATE_KHR;
    VkCompositeAlphaFlagBitsKHR alpha = 0;
    for (int i = ALPHAS; i-- > 0;) {
        if (can.supportedCompositeAlpha & alphas[i].theirs && (!alpha || alphas[i].ours == wanted || (i == 0 && wanted == WGPUCompositeAlphaMode_Auto))) alpha = alphas[i].theirs;
    }
    // One on the screen, one on its way, and one to draw in.
    uint32_t count = can.minImageCount > 3 ? can.minImageCount : 3;
    if (can.maxImageCount > 0 && count > can.maxImageCount) count = can.maxImageCount;
    const VkSwapchainKHR old = chain;
    answer = vkCreateSwapchainKHR(vk.device, &(VkSwapchainCreateInfoKHR){
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .surface = surface,
        .minImageCount = count,
        .imageFormat = WINDOW_FORMAT,
        .imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR,
        .imageExtent = size,
        .imageArrayLayers = 1,
        .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .preTransform = can.currentTransform,
        .compositeAlpha = alpha,
        .presentMode = VK_PRESENT_MODE_FIFO_KHR,
        // What is outside of the drawn rows has to stay, even under another window.
        .clipped = VK_FALSE,
        .oldSwapchain = old,
    }, NULL, &chain);
    if (answer != VK_SUCCESS) chain = VK_NULL_HANDLE;
    vkDestroySwapchainKHR(vk.device, old, NULL);
    return answer == VK_SUCCESS ? make_images() : answer;
}

static void drop_chain(void) {
    // The device can still be on its way when there is nothing to drop.
    if (!chain) return;
    vkQueueWaitIdle(vk.queue);
    drop_images();
    vkDestroySwapchainKHR(vk.device, chain, NULL);
    chain = VK_NULL_HANDLE;
}

// Call this when the graphics card is idle, before it closes.
void vulkan_forget_window(void) {
    drop_chain();
    for (size_t i = 0; i < sizeof gates / sizeof gates[0]; i++) vkDestroySemaphore(vk.device, gates[i].free, NULL);
    memset(gates, 0, sizeof gates);
}

WGPUSurface wgpuInstanceCreateSurface(WGPUInstance instance, WGPUSurfaceDescriptor const *descriptor) {
    (void)instance;
    // There is one window.
    if (surface) return NULL;
    VkResult answer = VK_ERROR_EXTENSION_NOT_PRESENT;
    if (descriptor->nextInChain->sType == WGPUSType_SurfaceSourceWaylandSurface && vkCreateWaylandSurfaceKHR) {
        const WGPUSurfaceSourceWaylandSurface *from = (const WGPUSurfaceSourceWaylandSurface *)descriptor->nextInChain;
        answer = vkCreateWaylandSurfaceKHR(vk.instance, &(VkWaylandSurfaceCreateInfoKHR){
            .sType = VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR, .display = from->display, .surface = from->surface,
        }, NULL, &surface);
    } else if (descriptor->nextInChain->sType == WGPUSType_SurfaceSourceXCBWindow && vkCreateXcbSurfaceKHR) {
        const WGPUSurfaceSourceXCBWindow *from = (const WGPUSurfaceSourceXCBWindow *)descriptor->nextInChain;
        answer = vkCreateXcbSurfaceKHR(vk.instance, &(VkXcbSurfaceCreateInfoKHR){
            .sType = VK_STRUCTURE_TYPE_XCB_SURFACE_CREATE_INFO_KHR, .connection = from->connection, .window = from->window,
        }, NULL, &surface);
    }
    if (answer == VK_SUCCESS) return (WGPUSurface)&surface;
    surface = VK_NULL_HANDLE;
    return NULL;
}

void wgpuSurfaceRelease(WGPUSurface handle) {
    (void)handle;
    drop_chain();
    vkDestroySurfaceKHR(vk.instance, surface, NULL);
    surface = VK_NULL_HANDLE;
}

// `can_show` in vulkan_open.c has seen that the window takes the only format there is here.
WGPUStatus wgpuSurfaceGetCapabilities(WGPUSurface handle, WGPUAdapter adapter, WGPUSurfaceCapabilities *capabilities) {
    (void)handle; (void)adapter;
    static const WGPUTextureFormat format = WGPUTextureFormat_BGRA8UnormSrgb;
    static const WGPUPresentMode mode = WGPUPresentMode_Fifo;
    static WGPUCompositeAlphaMode found[ALPHAS];
    VkSurfaceCapabilitiesKHR can = { 0 };
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vk.card, surface, &can);
    size_t count = 0;
    for (int i = 0; i < ALPHAS; i++) if (can.supportedCompositeAlpha & alphas[i].theirs) found[count++] = alphas[i].ours;
    *capabilities = (WGPUSurfaceCapabilities){
        .usages = WGPUTextureUsage_RenderAttachment,
        .formatCount = 1, .formats = &format,
        .presentModeCount = 1, .presentModes = &mode,
        .alphaModeCount = count, .alphaModes = found,
    };
    return WGPUStatus_Success;
}

void wgpuSurfaceCapabilitiesFreeMembers(WGPUSurfaceCapabilities capabilities) { (void)capabilities; }

void wgpuSurfaceConfigure(WGPUSurface handle, WGPUSurfaceConfiguration const *config) {
    (void)handle;
    if (vulkan_is_lost() || !vulkan_has_device()) return;
    asked = (VkExtent2D){ config->width, config->height };
    if (chain) vkQueueWaitIdle(vk.queue);
    drop_images();
    const VkResult answer = make_chain(config->alphaMode);
    if (answer == VK_SUCCESS) return;
    // `ui` tries again with the next frame.
    drop_chain();
    if (answer != VK_ERROR_OUT_OF_DATE_KHR && answer != VK_ERROR_SURFACE_LOST_KHR) vulkan_worked(answer, "making the images of the window");
}

void wgpuSurfaceUnconfigure(WGPUSurface handle) { (void)handle; drop_chain(); }

void wgpuSurfaceGetCurrentTexture(WGPUSurface handle, WGPUSurfaceTexture *texture) {
    (void)handle;
    texture->texture = NULL;
    texture->status = WGPUSurfaceGetCurrentTextureStatus_Lost;
    if (!chain || vulkan_is_lost()) return;
    texture->status = WGPUSurfaceGetCurrentTextureStatus_Timeout;
    // This frame is made for an image that is gone. It is not shown, and Vein makes a whole one.
    if (rows_promised() && image < 0) return;
    texture->status = take_image(true);
    if (image < 0) return;
    texture->texture = &vulkan_window_texture;
    taken = true;
}

WGPUStatus wgpuSurfacePresent(WGPUSurface handle) {
    (void)handle;
    if (image < 0 || gate) return WGPUStatus_Error;
    VkRectLayerKHR rects[256];
    size_t bands;
    uint32_t count = 0;
    const int32_t *rows = rows_changed(&bands);
    for (size_t i = 0; vk.takes_rows && i < bands && i < 256; i++) {
        const int32_t top = rows[2 * i], room = (int32_t)size.height - top, height = rows[2 * i + 1] < room ? rows[2 * i + 1] : room;
        if (height > 0) rects[count++] = (VkRectLayerKHR){ .offset = { 0, top }, .extent = { size.width, (uint32_t)height } };
    }
    const VkPresentRegionsKHR regions = {
        .sType = VK_STRUCTURE_TYPE_PRESENT_REGIONS_KHR,
        .swapchainCount = 1,
        .pRegions = &(VkPresentRegionKHR){ .rectangleCount = count, .pRectangles = rects },
    };
    const VkResult answer = vkQueuePresentKHR(vk.queue, &(VkPresentInfoKHR){
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .pNext = count ? &regions : NULL,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &images[image].drawn,
        .swapchainCount = 1,
        .pSwapchains = &chain,
        .pImageIndices = &(uint32_t){ (uint32_t)image },
    });
    const int shown = image;
    image = -1;
    taken = false;
    // The next frame hears that the window changed, and makes new images.
    if (answer == VK_ERROR_OUT_OF_DATE_KHR || answer == VK_ERROR_SURFACE_LOST_KHR) {
        rows_new_images();
        return WGPUStatus_Success;
    }
    if (!vulkan_worked(answer, "vkQueuePresentKHR")) return WGPUStatus_Error;
    has_shown = true;
    rows_shown(shown);
    if (count) rows_were_used();
    return WGPUStatus_Success;
}
