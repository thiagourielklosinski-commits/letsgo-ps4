/*
 * OpenOrbis bootstrap and user-data readiness check.
 * This is NOT the Pokémon runtime and does not load game data.
 */
#include <stdio.h>

#include "storage.h"

int main(void) {
    int game_ready;

    puts("letsgo-ps4: OpenOrbis bootstrap started");
    if (ps4_storage_init() != 0) {
        fputs("letsgo-ps4: storage initialization failed\n", stderr);
        return 1;
    }

    game_ready = ps4_storage_game_ready();
    if (game_ready < 0) {
        ps4_storage_log("letsgo-ps4: game file inspection failed");
        fputs("letsgo-ps4: game file inspection failed\n", stderr);
        ps4_storage_shutdown();
        return 2;
    }

    if (game_ready) {
        ps4_storage_log("letsgo-ps4: all required user files detected");
        puts("letsgo-ps4: game inputs detected; runtime integration is still pending");
    } else {
        ps4_storage_log("letsgo-ps4: required game inputs missing");
        puts("ROM no detectada. Coloca los archivos en /data/ps4lgp/game/");
        puts("Se requieren base.nsp, update.nsp y prod.keys.");
    }

    ps4_storage_shutdown();
    return 0;
}
