/*
 * OpenOrbis bootstrap smoke-test only.
 * This is NOT the Pokémon runtime and does not load game data.
 */
#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>

static int ensure_dir(const char *path) {
    if (mkdir(path, 0777) == 0 || errno == EEXIST) return 0;
    fprintf(stderr, "letsgo-ps4: cannot create %s (errno=%d)\n", path, errno);
    return -1;
}

int main(void) {
    puts("letsgo-ps4: OpenOrbis bootstrap started");
    if (ensure_dir("/data/ps4lgp") != 0) return 1;
    if (ensure_dir("/data/ps4lgp/game") != 0) return 1;
    if (ensure_dir("/data/ps4lgp/saves") != 0) return 1;
    if (ensure_dir("/data/ps4lgp/config") != 0) return 1;
    if (ensure_dir("/data/ps4lgp/logs") != 0) return 1;
    puts("letsgo-ps4: data directories ready");
    return 0;
}
