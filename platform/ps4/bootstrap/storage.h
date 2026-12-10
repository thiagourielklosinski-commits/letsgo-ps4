#ifndef LETSGO_PS4_STORAGE_H
#define LETSGO_PS4_STORAGE_H

/* Persistent storage owned by the PS4 homebrew application. */
int ps4_storage_init(void);
void ps4_storage_log(const char *message);
void ps4_storage_shutdown(void);

#endif
