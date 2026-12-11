# PS4 runtime integration status

Last updated: 2026-12-11

## CI-verified baseline

- OpenOrbis v0.5.4 bootstrap compiles to ELF/SELF and EBOOT.
- Host storage and installer-core tests pass.
- Bootstrap-only fake PKG is built and validated by LibOrbisPkg in CI.
- This is a packaging smoke test, not a playable game build or hardware-tested FPKG.

## Integration work added

- Runtime lifecycle bridge for platform initialization, frame polling and shutdown.
- The bridge calls the existing DualShock 4 adapter and persistent storage layer. It is not yet wired into or built as part of the real game runtime.
- Explicit PS4 graphics backend API boundary. Its current implementation fails closed and reports unavailable; it is not a renderer.
- Production package script requires `platform/ps4/runtime/build/eboot.bin`.
- Bootstrap packaging has a separate smoke-test script so CI cannot silently package the bootstrap as the game.

- DualShock 4 adapter now maps the DS4 touchpad click to Minus and clears held input on disconnect/read errors.
- CI now cross-compiles the DS4 adapter, runtime bridge and graphics boundary with OpenOrbis. This does not yet link them into the game executable or validate behavior on hardware.
## Important discovery: game-data format

The upstream player loader does not consume one generic `game-data.bin`. Its current setup expects three separate user-owned inputs: the base game NSP, the 1.0.2 update NSP, and `prod.keys`; it checks/decrypts them and opens the game from those sources. Therefore the existing single-file PS4 installer core is only a generic staging prototype and is not yet compatible with the real game's data-loading path. The PS4 port must implement a three-input import/validation flow and adapt the loader/storage paths; do not treat the current installer test fixture as a valid game dump.

## Remaining gates for a playable port

1. Refactor upstream Windows-only entry points and OS services into platform-neutral runtime hooks; compile the actual runtime with OpenOrbis.
2. Implement PS4 filesystem, virtual memory, threads/synchronization, timing, audio and guest runtime integration.
3. Implement and validate a GNM/GNMX renderer: GPU memory/resources, command buffers, shaders, render passes, synchronization and display.
4. Wire the platform lifecycle bridge into the real game main loop and validate DualShock mappings/rumble on hardware.
5. Complete the interactive manual/HTTPS installer, MediaFire redirect handling, and real dump format + trusted manifest validation.
6. Produce the runtime EBOOT, then build the production FPKG using `build_pkg.sh`; never fall back to the bootstrap EBOOT.
7. Test install, launch, saves, controls, rendering, audio and stability on a real PS4.

## Game-data policy

Only accept user-supplied game data the user is entitled to use. Never commit or package copyrighted game dumps, keys, firmware or proprietary SDK material.
