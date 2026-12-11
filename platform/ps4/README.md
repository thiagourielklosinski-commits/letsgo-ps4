# PS4 platform layer

OpenOrbis scaffolding for the PS4 port of the upstream Pokémon: Let's Go, Pikachu! PC runtime.

## Verified baseline

CI verifies the OpenOrbis toolchain smoke build, bootstrap ELF/EBOOT generation, host storage and installer-core tests, and a bootstrap-only fake PKG. These checks do not prove that the game runtime runs on PS4.

## Bootstrap startup check

The bootstrap now checks for three non-empty, regular user-provided files:

- `/data/ps4lgp/game/base.nsp` — base game dump
- `/data/ps4lgp/game/update.nsp` — update 1.0.2 dump
- `/data/ps4lgp/game/prod.keys` — user-provided keys

If one is missing or empty, it logs and prints the missing-input message. If all are present, it logs that the inputs were detected. This is only a presence check, not cryptographic/content validation, and it does not launch the Pokémon runtime. Host tests cover missing, partial, complete and empty-file cases.

## Integration interfaces added

- `runtime/runtime_bridge.h/.cpp`: platform init, per-frame input polling and shutdown. It connects persistent storage and the existing DualShock 4 adapter. It still must be wired into the actual game runtime entry point and compiled with the runtime.
- `graphics/graphics_backend.h/.cpp`: first native PS4 startup-display backend using OpenOrbis `SceVideoOut`, kernel direct memory, two CPU framebuffers, flip submission, a loading-bar primitive and a missing-game panel. This is a software 2D startup renderer; it is not the game's accelerated GNM renderer and is not yet called by the bootstrap entry point. The requested Pikachu title image and readable font/text layer still need to be packaged/wired.
- `package/build_pkg.sh`: production packaging requires `runtime/build/eboot.bin` and refuses to fall back to the bootstrap.
- `package/build_bootstrap_pkg.sh`: separate bootstrap-only packaging smoke test used by CI.

The DualShock 4 adapter maps the DS4 touchpad click to Switch Minus and clears stale input on pad disconnect/read failure. CI cross-compiles the adapter, lifecycle bridge and graphics boundary with OpenOrbis; this checks their headers/API syntax, not runtime integration or hardware behavior.

## Installer status

The installer core supports local-file staging and callback-driven HTTPS downloads, requires a validator callback, limits input size and refuses overwrite. A PS4 file picker, URL-entry UI, TLS downloader/MediaFire redirect logic and real trusted dump validator remain unimplemented. The current installer is still a generic single-file staging layer and is not yet adapted to the three required inputs above.

## Major remaining work

The upstream runtime is Windows-oriented and uses SDL3/Vulkan. The startup renderer does not replace the game's renderer. A real PS4 port still needs platform-neutral startup and OS services, filesystem, virtual memory, threads/synchronization, timing, guest runtime integration, audio, and a separately implemented GNM/GNMX renderer. Changing compiler flags alone cannot provide those services.

See [PS4_BUILD_STATUS.md](../../docs/PS4_BUILD_STATUS.md) for the full milestone checklist. Use only game data the user is legally entitled to use; never commit dumps, keys, firmware or proprietary SDK files.
