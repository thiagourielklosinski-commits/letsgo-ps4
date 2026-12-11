#ifndef LETSGO_PS4_PAD_INPUT_H
#define LETSGO_PS4_PAD_INPUT_H

/* libc++'s threading shim needs the POSIX nanosleep declaration. */
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 199309L
#endif
#include <time.h>

#include "../../runtime/src/hle.h"

namespace ps4::input {
bool initialize();
void poll();
void set_rumble(float low, float high);
void shutdown();
} // namespace ps4::input

#endif
