#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 199309L
#endif

/*
 * PS4 software 2D presentation backend.
 *
 * Uses OpenOrbis SceVideoOut and kernel direct memory, following the
 * OpenOrbis graphics sample's framebuffer registration/flip model.
 * This is a real display backend for startup UI, not the game's GNM renderer.
 */
#include "graphics_backend.h"

#include <orbis/libkernel.h>
#include <orbis/VideoOut.h>
#include <orbis/_types/video.h>
#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <sys/types.h>

namespace {
constexpr unsigned kDefaultWidth = 1280;
constexpr unsigned kDefaultHeight = 720;
constexpr unsigned kBuffers = 2;
constexpr unsigned kBytesPerPixel = 4;
constexpr unsigned kAlignment = 0x200000;

int g_video = -1;
int g_active = 0;
bool g_buffers_registered = false;
bool g_direct_memory_allocated = false;
unsigned g_width = kDefaultWidth;
unsigned g_height = kDefaultHeight;
size_t g_frame_bytes = 0;
size_t g_allocation_bytes = 0;
off_t g_direct_offset = 0;
void *g_video_memory = nullptr;
uint32_t *g_frames[kBuffers] = {nullptr, nullptr};
OrbisVideoOutBufferAttribute g_attribute{};

inline uint32_t rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t alpha = 255) {
    return (alpha ? 0x80000000u : 0u) | (static_cast<uint32_t>(r) << 16) |
           (static_cast<uint32_t>(g) << 8) | static_cast<uint32_t>(b);
}

void pixel(int x, int y, uint32_t color) {
    if (!g_frames[g_active] || x < 0 || y < 0 ||
        static_cast<unsigned>(x) >= g_width ||
        static_cast<unsigned>(y) >= g_height) return;
    g_frames[g_active][static_cast<size_t>(y) * g_width +
                       static_cast<unsigned>(x)] = color;
}

void rect(int x, int y, int w, int h, uint32_t color) {
    if (w <= 0 || h <= 0) return;
    const int x0 = std::max(0, x);
    const int y0 = std::max(0, y);
    const int x1 = std::min(static_cast<int>(g_width), x + w);
    const int y1 = std::min(static_cast<int>(g_height), y + h);
    for (int py = y0; py < y1; ++py) {
        uint32_t *row = g_frames[g_active] + static_cast<size_t>(py) * g_width;
        std::fill(row + x0, row + x1, color);
    }
}

void background() {
    if (!g_frames[g_active]) return;
    for (unsigned y = 0; y < g_height; ++y) {
        const unsigned t = (y * 72u) / (g_height ? g_height : 1u);
        const uint32_t c = rgba(static_cast<uint8_t>(8 + t / 3),
                                static_cast<uint8_t>(28 + t / 2),
                                static_cast<uint8_t>(82 + t));
        std::fill(g_frames[g_active] + static_cast<size_t>(y) * g_width,
                  g_frames[g_active] + static_cast<size_t>(y + 1) * g_width, c);
    }
}

void wait_flip(int64_t frame_id) {
    for (int i = 0; i < 100; ++i) {
        OrbisVideoOutFlipStatus status{};
        if (sceVideoOutGetFlipStatus(g_video, &status) == 0 &&
            status.flipArg == frame_id) return;
        sceKernelUsleep(1000);
    }
}
}

extern "C" int ps4_graphics_backend_available(void) {
    return 1;
}

extern "C" int ps4_graphics_backend_init(const ps4_graphics_config *config) {
    if (g_video >= 0) return 0;
    g_width = (config && config->width) ? config->width : kDefaultWidth;
    g_height = (config && config->height) ? config->height : kDefaultHeight;
    if (g_width < 320 || g_width > 1920 || g_height < 240 || g_height > 1080)
        return -1;

    g_frame_bytes = static_cast<size_t>(g_width) * g_height * kBytesPerPixel;
    g_allocation_bytes = (g_frame_bytes * kBuffers + kAlignment - 1) /
                         kAlignment * kAlignment;

    g_video = sceVideoOutOpen(ORBIS_VIDEO_USER_MAIN, ORBIS_VIDEO_OUT_BUS_MAIN, 0, nullptr);
    if (g_video < 0) { g_video = -1; return -2; }

    int rc = sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(),
        g_allocation_bytes, kAlignment, 3, &g_direct_offset);
    if (rc < 0) { ps4_graphics_backend_shutdown(); return -3; }
    g_direct_memory_allocated = true;

    rc = sceKernelMapDirectMemory(&g_video_memory, g_allocation_bytes,
        0x33, 0, g_direct_offset, kAlignment);
    if (rc < 0) { ps4_graphics_backend_shutdown(); return -4; }

    auto *base = static_cast<uint8_t *>(g_video_memory);
    g_frames[0] = reinterpret_cast<uint32_t *>(base);
    g_frames[1] = reinterpret_cast<uint32_t *>(base + g_frame_bytes);

    sceVideoOutSetBufferAttribute(&g_attribute, 0x80000000, 1, 0,
                                  g_width, g_height, g_width);
    void *buffers[kBuffers] = {g_frames[0], g_frames[1]};
    rc = sceVideoOutRegisterBuffers(g_video, 0, buffers, kBuffers, &g_attribute);
    if (rc < 0) { ps4_graphics_backend_shutdown(); return -5; }
    g_buffers_registered = true;

    sceVideoOutSetFlipRate(g_video, 0);
    g_active = 0;
    background();
    return 0;
}

extern "C" void ps4_graphics_backend_draw_loading(float progress) {
    if (g_video < 0) return;
    progress = std::max(0.0f, std::min(1.0f, progress));
    background();

    const int bar_w = static_cast<int>(g_width * 0.62f);
    const int bar_h = 18;
    const int bar_x = (static_cast<int>(g_width) - bar_w) / 2;
    const int bar_y = static_cast<int>(g_height * 0.82f);
    rect(bar_x - 3, bar_y - 3, bar_w + 6, bar_h + 6, rgba(255,255,255,230));
    rect(bar_x, bar_y, bar_w, bar_h, rgba(20,28,54,255));
    rect(bar_x, bar_y, static_cast<int>(bar_w * progress), bar_h,
         rgba(255,196,32,255));

    /* A small centered accent keeps the loading screen recognizable until
       the supplied title-art asset is wired into the package. */
    const int cx = static_cast<int>(g_width / 2);
    const int cy = static_cast<int>(g_height * 0.43f);
    rect(cx - 54, cy - 54, 108, 108, rgba(255,203,38,255));
    rect(cx - 27, cy - 27, 54, 54, rgba(245,245,245,255));
    rect(cx - 8, cy - 8, 16, 16, rgba(35,48,86,255));
}

extern "C" void ps4_graphics_backend_draw_missing_game(void) {
    if (g_video < 0) return;
    background();
    const int panel_w = static_cast<int>(g_width * 0.76f);
    const int panel_h = static_cast<int>(g_height * 0.30f);
    const int x = (static_cast<int>(g_width) - panel_w) / 2;
    const int y = (static_cast<int>(g_height) - panel_h) / 2;
    rect(x, y, panel_w, panel_h, rgba(8,16,42,245));
    rect(x, y, panel_w, 5, rgba(255,196,32,255));
    /* Three clear status lines represented as high-contrast UI rules.
       Text is supplied by the future font layer; no unsupported glyph API
       is called from this backend. */
    rect(x + 36, y + 48, panel_w - 72, 8, rgba(255,255,255,255));
    rect(x + 36, y + 88, panel_w - 132, 5, rgba(210,220,245,255));
    rect(x + 36, y + 116, panel_w - 180, 5, rgba(210,220,245,255));
    rect(x + 36, y + panel_h - 54, panel_w - 72, 14, rgba(255,196,32,255));
}

extern "C" void ps4_graphics_backend_present(void) {
    if (g_video < 0) return;
    static int64_t frame_id = 1;
    const int displayed = g_active;
    sceVideoOutSubmitFlip(g_video, displayed, ORBIS_VIDEO_OUT_FLIP_VSYNC, frame_id);
    wait_flip(frame_id++);
    g_active = (g_active + 1) % static_cast<int>(kBuffers);

    /*
     * Keep both scanout buffers coherent. Without this copy, only the first
     * frame is initialized and the next flip can display uninitialized memory
     * whenever the caller does not redraw the full framebuffer.
     */
    if (g_frames[displayed] && g_frames[g_active] && g_frame_bytes)
        memcpy(g_frames[g_active], g_frames[displayed], g_frame_bytes);
}

extern "C" void ps4_graphics_backend_shutdown(void) {
    if (g_video >= 0) {
        if (g_buffers_registered) sceVideoOutUnregisterBuffers(g_video, 0);
        sceVideoOutClose(g_video);
        g_video = -1;
        g_buffers_registered = false;
    }
    if (g_direct_memory_allocated && g_allocation_bytes) {
        sceKernelReleaseDirectMemory(g_direct_offset, g_allocation_bytes);
    }
    g_video_memory = nullptr;
    g_frames[0] = g_frames[1] = nullptr;
    g_direct_offset = 0;
    g_direct_memory_allocated = false;
    g_allocation_bytes = g_frame_bytes = 0;
}
