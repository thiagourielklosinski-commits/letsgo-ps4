/*
 * Minimal OpenOrbis startup diagnostic.
 *
 * Deliberately avoids filesystem, storage, graphics, controller and game
 * runtime calls. This isolates the PS4 process entry/exit path while
 * diagnosing startup crashes. It is not the Pokémon runtime.
 */
#include <stdio.h>

int main(void) {
    puts("letsgo-ps4: minimal bootstrap reached main()");
    fflush(stdout);
    return 0;
}
