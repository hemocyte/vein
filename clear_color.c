// Lets Vein choose the colour that `ui` clears the window to. Clearing costs the graphics card nothing,
// while filling the whole window takes about half a millisecond on a slow one. `ui` always clears to its
// own light or dark grey.
//
// tools/clang-wgpu tells the linker to send `ui`'s call here first. Built without that, `__real_...`
// doesn't exist and Vein fills the window itself, as on a Mac.
#include <stdint.h>
#if defined(__linux__)
#include <math.h>
#include <webgpu/webgpu.h>

__attribute__((weak)) WGPURenderPassEncoder __real_wgpuCommandEncoderBeginRenderPass(WGPUCommandEncoder encoder, const WGPURenderPassDescriptor *pass);
WGPURenderPassEncoder __wrap_wgpuCommandEncoderBeginRenderPass(WGPUCommandEncoder encoder, const WGPURenderPassDescriptor *pass);

static int32_t chosen = -1;
static WGPUColor color;

static double linear(int32_t c) {
    double s = (c & 255) / 255.0;
    return s <= 0.04045 ? s / 12.92 : pow((s + 0.055) / 1.055, 2.4);
}

WGPURenderPassEncoder __wrap_wgpuCommandEncoderBeginRenderPass(WGPUCommandEncoder encoder, const WGPURenderPassDescriptor *pass) {
    if (chosen < 0 || pass->colorAttachmentCount != 1 || pass->colorAttachments[0].clearValue.a != 1.0)
        return __real_wgpuCommandEncoderBeginRenderPass(encoder, pass);
    WGPURenderPassColorAttachment window = pass->colorAttachments[0];
    window.clearValue = color;
    WGPURenderPassDescriptor changed = *pass;
    changed.colorAttachments = &window;
    return __real_wgpuCommandEncoderBeginRenderPass(encoder, &changed);
}

// The colour as 0xrrggbb. Returns 1 when the next frames start with it, and 0 when that isn't possible.
int32_t vein_clear_to(int32_t rgb) {
    if (!__real_wgpuCommandEncoderBeginRenderPass) return 0;
    if (rgb != chosen) color = (WGPUColor){ linear(rgb >> 16), linear(rgb >> 8), linear(rgb), 1.0 };
    chosen = rgb;
    return 1;
}
#else
int32_t vein_clear_to(int32_t rgb) { (void)rgb; return 0; }
#endif
