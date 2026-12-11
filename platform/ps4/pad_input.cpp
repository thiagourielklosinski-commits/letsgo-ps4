#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 199309L
#endif
#include <time.h>

#include "pad_input.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include <orbis/Pad.h>
#include <orbis/UserService.h>

namespace ps4::input {
namespace {
int g_pad_handle = -1;
bool g_pad_initialized = false;
int32_t g_user_id = -1;

constexpr uint64_t bit(unsigned n) { return uint64_t{1} << n; }
enum : unsigned {
    A = 0, B = 1, X = 2, Y = 3, L_STICK = 4, R_STICK = 5,
    L = 6, R = 7, ZL = 8, ZR = 9, PLUS = 10, MINUS = 11,
    LEFT = 12, UP = 13, RIGHT = 14, DOWN = 15
};

int32_t axis_to_switch(uint8_t value, bool invert) {
    int32_t centered = (static_cast<int32_t>(value) - 128) * 258;
    centered = std::clamp(centered, -32767, 32767);
    return invert ? -centered : centered;
}
} // namespace

bool initialize() {
    if (g_pad_initialized) return true;

    // UserService supplies the active local user required by scePadOpen.
    int rc = sceUserServiceInitialize(nullptr);
    if (rc != 0 && static_cast<uint32_t>(rc) != 0x80960003u) return false;

    if (sceUserServiceGetInitialUser(&g_user_id) != 0 || g_user_id < 0)
        return false;

    if (scePadInit() != 0) return false;

    g_pad_handle = scePadOpen(g_user_id, ORBIS_PAD_PORT_TYPE_STANDARD, 0, nullptr);
    if (g_pad_handle < 0) return false;

    g_pad_initialized = true;
    return true;
}

void poll() {
    if (!g_pad_initialized || g_pad_handle < 0) return;

    OrbisPadData data{};
    if (scePadRead(g_pad_handle, &data, 1) != 0 || !data.connected) {
        /* Never leave a held button stuck after a disconnect/read error. */
        rt::hid::set_host_input(rt::hid::InputState{});
        return;
    }

    rt::hid::InputState state{};
    const uint32_t b = data.buttons;

    // DS4 face positions are translated to the Switch's labelled A/B/X/Y.
    if (b & ORBIS_PAD_BUTTON_CROSS)    state.buttons |= bit(A);
    if (b & ORBIS_PAD_BUTTON_CIRCLE)   state.buttons |= bit(B);
    if (b & ORBIS_PAD_BUTTON_SQUARE)   state.buttons |= bit(X);
    if (b & ORBIS_PAD_BUTTON_TRIANGLE) state.buttons |= bit(Y);

    if (b & ORBIS_PAD_BUTTON_L3)      state.buttons |= bit(L_STICK);
    if (b & ORBIS_PAD_BUTTON_R3)      state.buttons |= bit(R_STICK);
    if (b & ORBIS_PAD_BUTTON_L1)      state.buttons |= bit(L);
    if (b & ORBIS_PAD_BUTTON_R1)      state.buttons |= bit(R);
    if (data.analogButtons.l2 > 127)  state.buttons |= bit(ZL);
    if (data.analogButtons.r2 > 127)  state.buttons |= bit(ZR);
    if (b & ORBIS_PAD_BUTTON_OPTIONS) state.buttons |= bit(PLUS);
    if (b & ORBIS_PAD_BUTTON_TOUCH_PAD) state.buttons |= bit(MINUS);

    if (b & ORBIS_PAD_BUTTON_LEFT)  state.buttons |= bit(LEFT);
    if (b & ORBIS_PAD_BUTTON_UP)    state.buttons |= bit(UP);
    if (b & ORBIS_PAD_BUTTON_RIGHT) state.buttons |= bit(RIGHT);
    if (b & ORBIS_PAD_BUTTON_DOWN)  state.buttons |= bit(DOWN);

    state.stick_l[0] = axis_to_switch(data.leftStick.x, false);
    state.stick_l[1] = axis_to_switch(data.leftStick.y, true);
    state.stick_r[0] = axis_to_switch(data.rightStick.x, false);
    state.stick_r[1] = axis_to_switch(data.rightStick.y, true);

    rt::hid::set_host_input(state);
}

void set_rumble(float low, float high) {
    if (!g_pad_initialized || g_pad_handle < 0) return;
    OrbisPadVibeParam vibe{};
    vibe.lgMotor = static_cast<uint8_t>(std::lround(std::clamp(low, 0.0f, 1.0f) * 255.0f));
    vibe.smMotor = static_cast<uint8_t>(std::lround(std::clamp(high, 0.0f, 1.0f) * 255.0f));
    scePadSetVibration(g_pad_handle, &vibe);
}

void shutdown() {
    if (g_pad_handle >= 0) {
        OrbisPadVibeParam stop{};
        scePadSetVibration(g_pad_handle, &stop);
        scePadClose(g_pad_handle);
        g_pad_handle = -1;
    }
    g_pad_initialized = false;
}
} // namespace ps4::input
