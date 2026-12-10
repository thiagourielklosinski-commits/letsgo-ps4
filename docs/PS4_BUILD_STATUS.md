# PS4 build status

Last updated: 2026-12-10

## Verified in CI

- Dedicated `Ps4-port` branch; upstream `main` is kept separate.
- OpenOrbis v0.5.4 archive download and SHA-256 verification pass in GitHub Actions.
- OpenOrbis CMake toolchain smoke target configures and compiles.
- Bootstrap C sources compile and link into an ELF; OpenOrbis `create-fself` produces `eboot.bin`.
- The DualShock 4 adapter source compiles against OpenOrbis headers in the smoke target.
- Workflow run #15 completed successfully and uploaded `ps4-openorbis-bootstrap`.

These are CI build checks only. The generated bootstrap has not been launched on PS4 hardware, and the controller adapter is not yet linked into a game runtime or exercised on a controller.

## Implemented scaffolding

- Separate OpenOrbis toolchain configuration and bootstrap build.
- Initial PS4 storage layer targeting `/data/ps4lgp/{game,saves,config,logs}`.
- Default settings file creation without overwriting an existing settings file.
- Initial DualShock 4-to-runtime input translation source.
- Automated host-side storage tests are now included in CI for first startup, repeat startup, settings preservation, and log appending; their result is pending the next workflow run.

## Not implemented or not verified yet

- A complete PS4 runtime/platform implementation or integration with the upstream game runtime.
- Runtime startup, filesystem, timing, threads, memory, graphics, and audio backends.
- Working in-game DualShock 4 input and rumble.
- A real PS4 application launch test, including the target console/firmware matrix.
- Local game-dump selection/integration and FPKG packaging.
- Stable 30 FPS or any other performance target.

## Next gates

1. Pass the new automated storage tests and OpenOrbis CI checks.
2. Validate bootstrap launch on real PS4 hardware and record the exact model/firmware/result.
3. Integrate and exercise the DualShock 4 adapter with the actual runtime input interface.
4. Implement runtime startup, file I/O, timing, threads, and memory services.
5. Select and implement a graphics/audio strategy supported by PS4 homebrew.
6. Add local-only game-data integration and FPKG packaging after the executable is real.
7. Test functionality and performance on hardware.

The workflow must not claim to produce a Pokémon-ready FPKG until the runtime and packaging steps are real and reproducibly validated. Proprietary game data, keys, firmware, and SDK files must never enter repository contents or public CI artifacts.
