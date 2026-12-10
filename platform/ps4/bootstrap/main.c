/*
 * OpenOrbis bootstrap and storage-layer smoke test.
 * This is NOT the Pokémon runtime and does not load game data.
 */
#include <stdio.h>

#include "storage.h"

int main(void) {
    puts("letsgo-ps4: OpenOrbis bootstrap started");
    if (ps4_storage_init() != 0) {
        fputs("letsgo-ps4: storage initialization failed\n", stderr);
        return 1;
    }
    ps4_storage_log("letsgo-ps4: storage initialized");
    puts("letsgo-ps4: /data/ps4lgp storage ready");
    ps4_storage_shutdown();
    return 0;
}
