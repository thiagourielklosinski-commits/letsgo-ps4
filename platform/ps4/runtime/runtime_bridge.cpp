/*
 * Native Orbis platform lifecycle bridge.
 *
 * This is an integration boundary for the upstream runtime, not yet its
 * process entry point. The Windows/SDL/Vulkan runtime is not linked here.
 */
#include "runtime_bridge.h"
#include "../pad_input.h"
#include "../bootstrap/storage.h"
#include "../graphics/graphics_backend.h"

namespace {
bool g_storage_ready = false;
bool g_input_ready = false;
bool g_graphics_ready = false;
}

extern "C" int ps4_runtime_platform_init(void) {
    if (g_storage_ready || g_graphics_ready || g_input_ready)
        return -1;

    if (ps4_storage_init() != 0)
        return -1;
    g_storage_ready = true;
    ps4_storage_log("PS4 Orbis platform initialization");

    ps4_graphics_config config{};
    config.width = 1280;
    config.height = 720;
    config.target_fps = 60;
    config.vsync = 1;
    if (ps4_graphics_backend_init(&config) == 0) {
        g_graphics_ready = true;
        const int game_ready = ps4_storage_game_ready();
        if (game_ready == 1) {
            ps4_graphics_backend_draw_loading(0.0f);
            ps4_storage_log("base.nsp, update.nsp and prod.keys are present; content validation is still required");
        } else {
            ps4_graphics_backend_draw_missing_game();
            ps4_storage_log(game_ready == 0
                ? "one or more required game files are missing or empty"
                : "could not inspect required game files");
        }
        ps4_graphics_backend_present();
    } else {
        ps4_storage_log("SceVideoOut startup display unavailable");
    }

    /* A missing controller must not prevent startup without a pad. */
    g_input_ready = ps4::input::initialize();
    if (!g_input_ready)
        ps4_storage_log("DualShock 4 unavailable");

    return 0;
}

extern "C" void ps4_runtime_platform_poll(void) {
    if (g_input_ready)
        ps4::input::poll();
    if (g_graphics_ready)
        ps4_graphics_backend_present();
}

extern "C" void ps4_runtime_platform_set_loading_progress(float progress) {
    if (!g_graphics_ready)
        return;
    ps4_graphics_backend_draw_loading(progress);
}

extern "C" void ps4_runtime_platform_show_missing_game(void) {
    if (!g_graphics_ready)
        return;
    ps4_graphics_backend_draw_missing_game();
}

extern "C" void ps4_runtime_platform_shutdown(void) {
    if (g_input_ready) {
        ps4::input::shutdown();
        g_input_ready = false;
    }
    if (g_graphics_ready) {
        ps4_graphics_backend_shutdown();
        g_graphics_ready = false;
    }
    if (g_storage_ready) {
        ps4_storage_log("PS4 Orbis platform shutdown");
        ps4_storage_shutdown();
        g_storage_ready = false;
    }
}
