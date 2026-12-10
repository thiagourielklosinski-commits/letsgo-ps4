# PS4 platform layer

This branch contains OpenOrbis scaffolding for a future PS4 port. The bootstrap ELF/SELF is not the Pokémon runtime and is not an installable FPKG.

## Implemented scaffolding

- OpenOrbis toolchain smoke build and bootstrap.
- Persistent data layout under `/data/ps4lgp/{game,saves,config,logs}`.
- First-run settings creation without overwriting existing settings.
- Initial DualShock 4 input adapter source; it is not yet integrated into the game runtime.
- Installer core with manual local-file staging and a callback interface for HTTPS downloads.
- Host tests for storage and installer staging/validation behavior.

## Installer contract

The installer stages data at `game/.incoming.part`, enforces a non-empty regular file and a 16 GiB upper bound, calls a required format/manifest validator, and only then moves it to `game/game-data.bin`. It refuses to overwrite an existing installation and removes failed staging files.

Manual installation currently accepts a local path; a PS4 file-picker UI is not implemented. URL installation currently requires an HTTPS downloader adapter; MediaFire redirect handling, TLS transport, progress UI, and the actual network backend are not implemented. The validator must verify a supported dump format and a trusted manifest/hash policy; a file extension or file size alone is not validation.

Use only game data the user is legally entitled to use. Do not add game dumps, keys, firmware, or proprietary SDK files to the repository or CI artifacts.

## Required platform work

The upstream runtime in `runtime/src` is Windows-oriented. A real port still needs startup/shutdown integration, filesystem, threads, synchronization, virtual memory, guest execution, timing, DualShock integration, audio, graphics/shaders, UI, error handling, and packaging.

Do not compile the existing Windows target by merely changing compiler flags. Its root CMake target links Windows libraries and SDL3/Vulkan-oriented code. A PS4 graphics backend must be selected and validated separately.

## Fake-PKG packaging scaffold

`platform/ps4/package/build_pkg.sh` stages the current bootstrap EBOOT, creates a neutral 512x512 opaque placeholder icon, generates `sce_sys/param.sfo` and `pkg.gp4`, builds a fake PKG with OpenOrbis LibOrbisPkg, and validates the result. CI is configured to upload this bootstrap-only PKG when the packaging step passes. It is a packaging pipeline smoke test, not the Pokémon game package and not proof of PS4 launch compatibility. See `platform/ps4/package/README.md`.
