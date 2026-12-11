/*
 * Platform lifecycle bridge for the upstream runtime.
 * Not linked into the bootstrap smoke-test target.
 */
#include "runtime_bridge.h"
#include "../pad_input.h"
#include "../bootstrap/storage.h"
namespace { bool g_storage_ready=false; bool g_input_ready=false; }
extern "C" int ps4_runtime_platform_init(void) {
    if (ps4_storage_init()!=0) return -1;
    g_storage_ready=true;
    ps4_storage_log("PS4 runtime platform initialization");
    /* A missing controller must not prevent startup without a pad. */
    g_input_ready=ps4::input::initialize();
    if (!g_input_ready) ps4_storage_log("DualShock 4 unavailable");
    return 0;
}
extern "C" void ps4_runtime_platform_poll(void) {
    if (g_input_ready) ps4::input::poll();
}
extern "C" void ps4_runtime_platform_shutdown(void) {
    if (g_input_ready) { ps4::input::shutdown(); g_input_ready=false; }
    if (g_storage_ready) {
        ps4_storage_log("PS4 runtime platform shutdown");
        ps4_storage_shutdown(); g_storage_ready=false;
    }
}
