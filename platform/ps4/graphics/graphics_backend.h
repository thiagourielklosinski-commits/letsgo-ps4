#ifndef LETSGO_PS4_GRAPHICS_BACKEND_H
#define LETSGO_PS4_GRAPHICS_BACKEND_H
#ifdef __cplusplus
extern "C" {
#endif
typedef struct ps4_graphics_config {
    unsigned width, height, target_fps;
    int vsync;
} ps4_graphics_config;
/* Non-zero only after a real GNM/GNMX backend has been implemented. */
int ps4_graphics_backend_available(void);
int ps4_graphics_backend_init(const ps4_graphics_config *config);
void ps4_graphics_backend_present(void);
void ps4_graphics_backend_shutdown(void);
#ifdef __cplusplus
}
#endif
#endif
