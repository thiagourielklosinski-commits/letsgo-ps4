#include "graphics_backend.h"
/*
 * Fail-closed stub: the upstream Vulkan renderer is not a PS4 renderer.
 * Replace with validated GNM/GNMX command submission, memory, shader and
 * presentation implementation before enabling the game runtime.
 */
extern "C" int ps4_graphics_backend_available(void) { return 0; }
extern "C" int ps4_graphics_backend_init(const ps4_graphics_config *) { return -1; }
extern "C" void ps4_graphics_backend_present(void) {}
extern "C" void ps4_graphics_backend_shutdown(void) {}
