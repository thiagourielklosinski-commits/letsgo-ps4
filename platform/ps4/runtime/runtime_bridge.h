#ifndef LETSGO_PS4_RUNTIME_BRIDGE_H
#define LETSGO_PS4_RUNTIME_BRIDGE_H
#ifdef __cplusplus
extern "C" {
#endif

/* Native Orbis services currently available to the runtime integration layer. */
int ps4_runtime_platform_init(void);
void ps4_runtime_platform_poll(void);
void ps4_runtime_platform_set_loading_progress(float progress);
void ps4_runtime_platform_show_missing_game(void);
void ps4_runtime_platform_shutdown(void);

#ifdef __cplusplus
}
#endif
#endif
