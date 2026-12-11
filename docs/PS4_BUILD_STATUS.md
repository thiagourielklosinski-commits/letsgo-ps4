# PS4 runtime integration status

Last updated: 2026-12-11

## CI-verified baseline

- OpenOrbis v0.5.4 bootstrap compiles to ELF/SELF and EBOOT.
- Host storage and installer-core tests pass.
- The graphics backend, runtime bridge and DualShock 4 adapter are cross-compiled to object files.
- Bootstrap-only fake PKG is built and validated by LibOrbisPkg in CI.
- Package staging includes the standard OpenOrbis support PRXs (`libc.prx`, `libSceFios2.prx`, and `right.sprx`); CI builds them from the pinned upstream v0.5.4 source. This fixes a known missing-module cause of launch-time corruption errors, but hardware validation is still required.
- These are compile/package checks, not a playable game build or hardware-tested FPKG.

## Current bootstrap state

The current `platform/ps4/bootstrap/main.c` is deliberately a minimal diagnostic: it prints a message and returns. It does not initialize storage, graphics or controller input, check game files, show a loading screen, or start the Pokémon runtime. This was kept minimal while isolating the earlier startup crash; do not describe the current PKG as having a working UI or game-data startup check.

## Integration work added

- Runtime lifecycle bridge for platform initialization, frame polling and shutdown. It calls the persistent storage layer and DualShock 4 adapter, but is not linked into the bootstrap or actual game runtime.
- Native PS4 CPU-framebuffer startup-display implementation in `graphics/graphics_backend.cpp`, using OpenOrbis `SceVideoOut` and kernel direct memory. It has basic loading-bar and missing-game panel drawing primitives. CI only cross-compiles it; it is not linked into the bootstrap or tested on PS4 hardware. It is not the game's GNM/GNMX renderer.
- DualShock 4 adapter maps the DS4 touchpad click to Minus and clears held input on disconnect/read errors. CI cross-compiles it, but it is not yet connected to a running game loop.
- Production package script requires `platform/ps4/runtime/build/eboot.bin`.
- Bootstrap packaging has a separate smoke-test script so CI cannot silently package the bootstrap as the game.

## Game-data format

The upstream player loader does not consume one generic `game-data.bin`. Its current setup expects three separate user-owned inputs: the base game NSP, the 1.0.2 update NSP, and `prod.keys`; it checks/decrypts them and opens the game from those sources. The storage helper can check whether these three files exist and are non-empty, but that helper is not called by the current bootstrap and does not validate their contents. The installer core now stages `base.nsp`, `update.nsp` and `prod.keys` as a set with mandatory per-file validator callbacks and no-overwrite destination creation. It still lacks the PS4 file picker, URL-entry UI, production TLS/MediaFire downloader and real trusted NSP/key validators, so it is not yet a usable end-user installer.

## Remaining gates for a playable port

1. Refactor upstream Windows-only entry points and OS services into platform-neutral runtime hooks; compile the actual runtime with OpenOrbis.
2. Implement PS4 filesystem, virtual memory, threads/synchronization, timing, audio and guest runtime integration.
3. Implement and validate a GNM/GNMX renderer: GPU memory/resources, command buffers, shaders, render passes, synchronization and display.
4. Safely integrate and hardware-test the platform lifecycle bridge, storage, startup display and DualShock mappings/rumble.
5. Complete the interactive manual/HTTPS installer, MediaFire redirect handling, and real dump format + trusted manifest validation.
6. Produce the runtime EBOOT, then build the production FPKG using `build_pkg.sh`; never fall back to the bootstrap EBOOT.
7. Test install, launch, saves, controls, rendering, audio and stability on a real PS4.

## Game-data policy

Only accept user-supplied game data the user is entitled to use. Never commit or package copyrighted game dumps, keys, firmware or proprietary SDK material.
