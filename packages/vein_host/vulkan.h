// What the files of Vein's own graphics layer share. `ui` draws through functions of wgpu-native, a
// library that can draw anything on any computer. Vein needs seven pipelines, one window, one
// texture of glyphs and one of emoji, so `vulkan_*.c` answer the same functions and send them straight to Vulkan:
//   vulkan_open.c     opens the graphics card, and makes the pipelines on another thread
//   vulkan_draw.c     memory, pictures, glyphs, and the commands of a frame
//   vulkan_window.c   the images of the window, and showing one
// `ui` is the only caller, and it makes one renderer with one window. So the state is in plain
// variables, and what `ui` does with every handle is known. The list of its 64 functions is what the
// linker asks for: a new version of `ui` that needs another one doesn't link.
// Blood: hemocyte/.github#39. With wgpu-native, `ui` starts slowly and redraws the whole window for every change.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WAYLAND_KHR
#define VK_USE_PLATFORM_XCB_KHR
#include "changed_area.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <vulkan/vulkan.h>
#include <webgpu/webgpu.h>
#include <webgpu/wgpu.h>

// The functions are found while Vein runs, so it needs no library of Vulkan to start and to say so.
#define INSTANCE_FUNCTIONS(X) \
    X(vkCreateDevice) X(vkCreateWaylandSurfaceKHR) X(vkCreateXcbSurfaceKHR) X(vkDestroyInstance) \
    X(vkDestroySurfaceKHR) X(vkEnumerateDeviceExtensionProperties) X(vkEnumeratePhysicalDevices) \
    X(vkGetDeviceProcAddr) X(vkGetPhysicalDeviceFeatures) X(vkGetPhysicalDeviceMemoryProperties) \
    X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceQueueFamilyProperties) \
    X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR) \
    X(vkGetPhysicalDeviceSurfaceSupportKHR)
#define DEVICE_FUNCTIONS(X) \
    X(vkAcquireNextImageKHR) X(vkAllocateCommandBuffers) X(vkAllocateDescriptorSets) X(vkAllocateMemory) \
    X(vkBeginCommandBuffer) X(vkBindBufferMemory) X(vkBindImageMemory) X(vkCmdBeginRenderPass) \
    X(vkCmdBindDescriptorSets) X(vkCmdBindPipeline) X(vkCmdClearColorImage) X(vkCmdCopyBufferToImage) \
    X(vkCmdCopyImage) X(vkCmdDraw) X(vkCmdEndRenderPass) X(vkCmdPipelineBarrier) X(vkCmdSetScissor) \
    X(vkCmdSetViewport) X(vkCreateBuffer) X(vkCreateCommandPool) X(vkCreateDescriptorPool) \
    X(vkCreateDescriptorSetLayout) X(vkCreateFence) X(vkCreateFramebuffer) X(vkCreateGraphicsPipelines) \
    X(vkCreateImage) X(vkCreateImageView) X(vkCreatePipelineLayout) X(vkCreateRenderPass) X(vkCreateSampler) \
    X(vkCreateSemaphore) X(vkCreateShaderModule) X(vkCreateSwapchainKHR) X(vkDestroyBuffer) \
    X(vkDestroyCommandPool) X(vkDestroyDescriptorPool) X(vkDestroyDescriptorSetLayout) X(vkDestroyDevice) \
    X(vkDestroyFence) X(vkDestroyFramebuffer) X(vkDestroyImage) X(vkDestroyImageView) X(vkDestroyPipeline) \
    X(vkDestroyPipelineLayout) X(vkDestroyRenderPass) X(vkDestroySampler) X(vkDestroySemaphore) \
    X(vkDestroyShaderModule) X(vkDestroySwapchainKHR) X(vkDeviceWaitIdle) X(vkEndCommandBuffer) \
    X(vkFreeMemory) X(vkGetBufferMemoryRequirements) X(vkGetDeviceQueue) X(vkGetFenceStatus) \
    X(vkGetImageMemoryRequirements) X(vkGetSwapchainImagesKHR) X(vkMapMemory) X(vkQueuePresentKHR) \
    X(vkQueueSubmit) X(vkQueueWaitIdle) X(vkResetCommandBuffer) X(vkResetFences) X(vkUpdateDescriptorSets) \
    X(vkWaitForFences)

#pragma GCC visibility push(hidden)
#define DECLARE(name) extern PFN_##name name;
INSTANCE_FUNCTIONS(DECLARE)
DEVICE_FUNCTIONS(DECLARE)
#undef DECLARE
// Not every loader has this one. NULL without it.
extern PFN_vkGetPhysicalDeviceSurfaceCapabilities2KHR vkGetPhysicalDeviceSurfaceCapabilities2KHR;

// The colours of the window and of the pipelines. A screen with 10 bits per colour may not have this one,
// and then no window opens.
#define WINDOW_FORMAT VK_FORMAT_B8G8R8A8_SRGB

// What the shader reads for a whole frame: the entries of `@group(0)` in ui_shader.wgsl.
enum { FRAME_PARTS = 10 };

enum { QUAD, VIBRANCY, GLYPH, TRIANGLE, STROKE, PICTURE, COLOR_GLYPH, PIPELINES };

// Written while the graphics card opens, and only read after that.
extern struct Vk {
    VkInstance instance;
    VkPhysicalDevice card;
    VkPhysicalDeviceProperties about;
    VkPhysicalDeviceMemoryProperties memory;
    uint32_t family;
    VkDevice device;
    VkQueue queue;
    // The driver takes the rows that changed along with a frame.
    bool takes_rows;
    VkSampler nearest, linear;
    VkDescriptorSetLayout frame_set, picture_set;
    VkPipelineLayout layout;
    // For an image without a picture, and for one that keeps what is outside of the part that is drawn.
    VkRenderPass pass_new, pass_kept;
    VkPipeline pipelines[PIPELINES];
} vk;

// vulkan_open.c. `vulkan_open` starts it, and the other functions of wgpu wait for as much as they need.
void vulkan_open(void);
void vulkan_opened(void);
bool vulkan_has_device(void);
VkPipeline vulkan_pipeline(int which);
VkDescriptorType vulkan_buffer_kind(uint32_t part);
// Tells `ui` that something didn't work, the way wgpu does.
void vulkan_failed(WGPUErrorType type, const char *what);
// What a function of Vulkan answered. False when that is an error, and `ui` hears about it.
bool vulkan_worked(VkResult answer, const char *what);
bool vulkan_is_lost(void);

// vulkan_draw.c.
extern struct WGPUTextureImpl vulkan_window_texture;
void vulkan_forget_drawing(void);
// Only for the thread that opens the graphics card.
void vulkan_draw_ahead(void);
// The number of the last work that the graphics card got, and of the last that it finished.
uint64_t vulkan_sent(void);
uint64_t vulkan_done(void);
// What it said last. Asking about a frame that was just sent costs the driver a fifth of the time of a key.
uint64_t vulkan_known_done(void);
void vulkan_wait_for(uint64_t work);

// vulkan_window.c. The image that the next frame draws in, once `ui` has asked for it.
struct Target {
    VkFramebuffer picture;
    VkExtent2D size, asked;   // of the image, and what `ui` thinks it is
    int image;
};
bool vulkan_target(struct Target *target);
// Whether a picture ever got to the screen.
bool vulkan_has_shown(void);
// What the drawing waits for, and what showing it waits for. The number is that of the drawing.
void vulkan_target_drawn(uint64_t work, VkSemaphore *before, VkSemaphore *after);
void vulkan_forget_window(void);

// clear_color.c. The colour that Vein chose for the window, in linear light. False when it chose none.
bool chosen_clear_color(float color[4]);
#pragma GCC visibility pop
