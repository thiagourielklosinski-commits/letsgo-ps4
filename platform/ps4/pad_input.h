#ifndef LETSGO_PS4_PAD_INPUT_H
#define LETSGO_PS4_PAD_INPUT_H

#include "../../runtime/src/hle.h"

namespace ps4::input {
bool initialize();
void poll();
void set_rumble(float low, float high);
void shutdown();
} // namespace ps4::input

#endif
