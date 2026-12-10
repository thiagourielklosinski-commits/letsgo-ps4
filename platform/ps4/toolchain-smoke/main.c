#include <stdint.h>
#include <stdio.h>
#include <sys/types.h>

/* Compile against OpenOrbis' PS4 target and headers; this is not a game runtime. */
uint64_t ps4_toolchain_smoke(uint64_t value) {
    (void)printf("OpenOrbis compile check: %llu\n", (unsigned long long)value);
    return value + (uint64_t)sizeof(void*);
}
