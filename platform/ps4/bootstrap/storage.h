#ifndef LETSGO_PS4_STORAGE_H
#define LETSGO_PS4_STORAGE_H

/* Persistent storage owned by the PS4 homebrew application. */
int ps4_storage_init(void);
void ps4_storage_log(const char *message);
void ps4_storage_shutdown(void);

/*
 * Returns 1 only when all three user-supplied runtime inputs exist and are
 * non-empty in /data/ps4lgp/game: base.nsp, update.nsp and prod.keys.
 * Returns 0 when any input is absent/empty, and -1 on an inspection error.
 */
int ps4_storage_game_ready(void);

#endif
