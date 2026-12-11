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

- `runtime/log_orbis.cpp`: POSIX/Orbis logger and monotonic clock implementation replacing the Win32 logger APIs.
- `runtime/memory_orbis.cpp`: FreeBSD `mmap`/`mprotect` guest-memory backend replacing `VirtualAlloc`/`VirtualProtect`. Because Orbis has no `GetWriteWatch` equivalent in this layer, it conservatively marks watched ranges dirty rather than risk stale GPU textures; this can cost performance.
- `runtime/runtime_bridge.h/.cpp`: now connects persistent storage, the SceVideoOut startup framebuffer and the DualShock 4 adapter in one Orbis lifecycle. It displays a missing-input status panel when the three expected files are absent, exposes loading-progress/missing-game hooks, polls input and presents the framebuffer. The two scanout buffers are kept coherent between flips. CI cross-compiles the bridge, logger, guest-memory backend and display/input adapters, then links them into a relocatable Orbis platform-slice object. This verifies the platform slice's cross-object integration, but it is still not linked into the upstream runtime entry point.
- `graphics/graphics_backend.h/.cpp`: an implemented CPU-framebuffer startup-display backend using OpenOrbis `SceVideoOut`, kernel direct memory, two framebuffers and flip submission. It includes simple loading and missing-game panel drawing primitives. CI cross-compiles this source as an object, but it is not linked into the bootstrap, called at runtime, or verified on a PS4. It is not the game's accelerated GNM/GNMX renderer and currently has no readable text/font or packaged title-art layer.
- `pad_input.cpp`: DualShock 4 input adapter. CI cross-compiles it, but it is not linked into the bootstrap or connected to a running game loop.
- `package/build_pkg.sh`: production packaging requires `runtime/build/eboot.bin` and refuses to fall back to the bootstrap.
- Both package builders include the OpenOrbis support modules `libc.prx`, `libSceFios2.prx`, and `right.sprx`, built from the official v0.5.4 source during CI. They are not stored as binary assets in this repository.
- `package/build_bootstrap_pkg.sh`: separate bootstrap-only packaging smoke test used by CI.

## Installer status

The installer core now stages the three expected inputs (`base.nsp`, `update.nsp` and `prod.keys`) as one set, requires a separate validator for each, limits each input size, gates URL callbacks to HTTPS and refuses to overwrite existing destinations. It uses temporary files and only publishes the complete set after all three validators pass. A PS4 file picker, URL-entry UI, production TLS downloader/MediaFire redirect logic and real trusted NSP/key validators remain unimplemented; the current callbacks are interfaces, not a working end-user installer.

## Major remaining work

The upstream runtime is Windows-oriented and uses SDL3/Vulkan. The Orbis lifecycle bridge, logger, guest-memory backend and kernel thread boundary are native platform slices, not a complete port: `main.cpp`, `setup.cpp`, `nx.cpp`, `nvn.cpp`, and the Vulkan GPU files still contain Win32/SDL/Vulkan dependencies. The kernel now uses POSIX pthreads, monotonic clock ticks, aligned POSIX allocation and scheduler yield; the platform event loop waits on guest-thread state rather than a Win32 thread HANDLE. CI cross-compiles the kernel translation unit, but this does not prove runtime integration or hardware behavior. The Orbis memory backend is not yet selected by a runtime build target. The startup-display backend does not replace the game's renderer. A real PS4 port still needs an Orbis entry point, platform-neutral startup and OS services, filesystem, virtual memory, threads/synchronization, timing, guest runtime integration, audio, and a separately implemented GNM/GNMX renderer. The bootstrap must only be reconnected to storage and graphics after those startup paths are tested safely; changing compiler flags alone cannot provide these services.

See [PS4_BUILD_STATUS.md](../../docs/PS4_BUILD_STATUS.md) for the full milestone checklist. Use only game data the user is legally entitled to use; never commit dumps, keys, firmware or proprietary SDK files.
