# PS4 platform layer

This directory is reserved for the PlayStation 4 homebrew platform implementation.

## Current status

This is scaffolding/documentation only. There is no PS4 executable, ELF, FPKG, graphics backend, audio backend, or controller backend in this branch yet.

## Required implementation

The current runtime in `runtime/src` is Windows-oriented. A PS4 port must replace or abstract, at minimum:

- process startup and shutdown;
- file access and writable application data;
- threads, synchronization, virtual memory, and guest-code execution;
- monotonic timing and frame pacing;
- DualShock input;
- audio output;
- graphics device and shader pipeline;
- error reporting and logging.

Do not compile the existing Windows target by merely changing compiler flags. The current root `CMakeLists.txt` links Windows libraries and SDL3/Vulkan-oriented code.

## Toolchain policy

Before adding build commands, verify the exact OpenOrbis toolchain version, compiler target, linker, SDK headers/libraries, and packaging utilities from their official distribution. Do not download proprietary Sony SDK components or include them in CI.

The first technical milestone is a minimal PS4 homebrew ELF that can be built reproducibly. Only after that succeeds should this directory gain platform source files and CMake targets.

## User data layout

The intended runtime data root is `/data/ps4lgp/`:

- `game/` — locally supplied game data, if the final loader design requires copying it;
- `saves/` — game saves;
- `config/settings.ini` — user settings;
- `logs/` — diagnostic logs.

The application must create these directories at first launch and handle storage errors safely. No game dump, keys, firmware, or copyrighted assets belong in this repository or public CI artifacts.
