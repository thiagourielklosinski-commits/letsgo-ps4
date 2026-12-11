# PS4 platform layer

OpenOrbis scaffolding for the PS4 port of the upstream Pokémon: Let's Go, Pikachu! PC runtime.

## Verified baseline

CI verifies the OpenOrbis toolchain smoke build, bootstrap ELF/EBOOT generation, host storage and installer-core tests, and a bootstrap-only fake PKG. These checks do not prove that the game runtime runs on PS4 or that the PKG launches on hardware.

## Current bootstrap behavior

The current `platform/ps4/bootstrap/main.c` is intentionally a minimal startup diagnostic. It prints a message and exits. It does **not** initialize storage, inspect game files, initialize graphics or input, display a loading screen, or launch the Pokémon runtime.

The storage module separately provides helpers for creating `/data/ps4lgp/` directories and checking for three non-empty files:

- `/data/ps4lgp/game/base.nsp`
- `/data/ps4lgp/game/update.nsp`
- `/data/ps4lgp/game/prod.keys`

Those helpers are covered by host tests, but are not currently called by the bootstrap entry point. Their presence check is not cryptographic or content validation.

## Integration interfaces added

- `runtime/runtime_bridge.h/.cpp`: now connects persistent storage, the SceVideoOut startup framebuffer and the DualShock 4 adapter in one Orbis lifecycle. It displays a missing-input status panel when the three expected files are absent, exposes loading-progress/missing-game hooks, polls input and presents the framebuffer. The two scanout buffers are kept coherent between flips. CI cross-compiles the bridge and backend as objects, but this bridge is still not linked into the upstream runtime entry point.
- `graphics/graphics_backend.h/.cpp`: an implemented CPU-framebuffer startup-display backend using OpenOrbis `SceVideoOut`, kernel direct memory, two framebuffers and flip submission. It includes simple loading and missing-game panel drawing primitives. CI cross-compiles this source as an object, but it is not linked into the bootstrap, called at runtime, or verified on a PS4. It is not the game's accelerated GNM/GNMX renderer and currently has no readable text/font or packaged title-art layer.
- `pad_input.cpp`: DualShock 4 input adapter. CI cross-compiles it, but it is not linked into the bootstrap or connected to a running game loop.
- `package/build_pkg.sh`: production packaging requires `runtime/build/eboot.bin` and refuses to fall back to the bootstrap.
- `package/build_bootstrap_pkg.sh`: separate bootstrap-only packaging smoke test used by CI.

## Installer status

The installer core now stages the three expected inputs (`base.nsp`, `update.nsp` and `prod.keys`) as one set, requires a separate validator for each, limits each input size, gates URL callbacks to HTTPS and refuses to overwrite existing destinations. It uses temporary files and only publishes the complete set after all three validators pass. A PS4 file picker, URL-entry UI, production TLS downloader/MediaFire redirect logic and real trusted NSP/key validators remain unimplemented; the current callbacks are interfaces, not a working end-user installer.

## Major remaining work

The upstream runtime is Windows-oriented and uses SDL3/Vulkan. The Orbis lifecycle bridge is a first native platform slice, not a port of the runtime entry point: `main.cpp`, `setup.cpp`, `kernel.cpp`, `memory.cpp`, `nx.cpp` and other core files still contain Win32 dependencies. The startup-display backend does not replace the game's renderer. A real PS4 port still needs an Orbis entry point, platform-neutral startup and OS services, filesystem, virtual memory, threads/synchronization, timing, guest runtime integration, audio, and a separately implemented GNM/GNMX renderer. The bootstrap must only be reconnected to storage and graphics after those startup paths are tested safely; changing compiler flags alone cannot provide these services.

See [PS4_BUILD_STATUS.md](../../docs/PS4_BUILD_STATUS.md) for the full milestone checklist. Use only game data the user is legally entitled to use; never commit dumps, keys, firmware or proprietary SDK files.
