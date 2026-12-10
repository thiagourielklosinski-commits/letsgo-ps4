# PS4 build status

Last updated: 2026-12-10

## Verified in CI

- Dedicated `Ps4-port` branch; upstream `main` is kept separate.
- OpenOrbis v0.5.4 archive download and SHA-256 verification pass in GitHub Actions.
- OpenOrbis CMake toolchain smoke target configures and compiles.
- Bootstrap C sources compile and link into an ELF; OpenOrbis `create-fself` produces `eboot.bin`.
- Workflow run #21 (2026-12-10) succeeded, including host storage tests, CMake smoke, ELF/eboot generation, and artifact upload.

These are CI build checks only. The bootstrap has not been launched on PS4 hardware. The DualShock adapter is not integrated into the game runtime or exercised on a controller.

## Implemented scaffolding

- OpenOrbis toolchain configuration and bootstrap.
- Persistent storage under `/data/ps4lgp/{game,saves,config,logs}`.
- Default settings creation without overwriting user settings.
- Initial DualShock 4-to-runtime input adapter source.
- Installer core for local-file staging and HTTPS downloader callback, with mandatory validator callback.
- Host-side storage tests and installer-core tests are included in CI.

## Not implemented or not verified yet

- Complete PS4 runtime integration or Pokémon game execution.
- PS4 file-picker UI and URL-entry UI.
- HTTPS networking/downloader, MediaFire redirect handling, TLS transport and download progress.
- Real game-dump format/manifest validator and trusted hash policy.
- Integration of the installer into the bootstrap's interactive application flow.
- Runtime filesystem, timing, threads, memory, graphics and audio backends.
- Working in-game DualShock 4 input and rumble.
- Real PS4 launch test and FPKG packaging.
- Stable 30 FPS or any other performance target.

## Next gates

1. Pass the new installer-core CI tests and OpenOrbis build.
2. Validate bootstrap launch on real PS4 hardware.
3. Implement an actual PS4 file picker and URL-entry screen.
4. Add an HTTPS transport with TLS, redirect validation, response-type checks, size limits and progress reporting.
5. Implement a validator for the supported user-supplied game-data format and trusted manifest/hash.
6. Integrate the installer with the runtime's expected game-data layout.
7. Integrate and test DualShock input, runtime services, graphics and audio.
8. Build and test a real FPKG only after the runtime is functional.

The workflow must not claim to produce a Pokémon-ready FPKG until runtime and packaging are real and reproducibly validated. Never include proprietary game data, keys, firmware or SDK files in repository contents or public CI artifacts.

## PKG packaging scaffold

- A repeatable fake-PKG staging script now creates `sce_sys/param.sfo`, a neutral placeholder `icon0.png`, a GP4 manifest, and a PKG from the current bootstrap EBOOT.
- The CI workflow now attempts to build and validate this bootstrap-only PKG and upload it with the ELF/EBOOT artifacts.
- This package contains only the bootstrap smoke-test application. It does not contain the Pokémon runtime or game data, and has not been tested on PS4 hardware.
