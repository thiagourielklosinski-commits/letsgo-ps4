# PS4 build status

Last updated: 2026-12-10

## What exists

- A dedicated `Ps4-port` branch, separate from upstream `main`.
- A documented port plan in `docs/PS4_PORT_PLAN.md`.
- This status record and the platform-layer requirements in `platform/ps4/README.md`.

## What does not exist yet

- A verified PS4 toolchain setup.
- A PS4 CMake toolchain file.
- A PS4 runtime/platform implementation.
- A PS4 graphics, audio, or input backend.
- A PS4 ELF or FPKG.
- A tested ROM/dump selection and local packaging flow.
- PS4 hardware test results.

## Why the current build cannot be reused as-is

The inherited root CMake project builds Windows executables, uses Windows system libraries, SDL3, Vulkan/glslang, and x86-64-v3 compiler flags. A PS4 target needs a separate, verified build configuration and substantial platform work. Replacing the existing CMake file now would break the upstream Windows build without producing a working PS4 build.

## Next gates

1. Verify the official/legal homebrew toolchain and build a minimal ELF.
2. Add a separate PS4 CMake toolchain and target without changing the Windows targets.
3. Implement the PS4 platform abstraction and prove startup, file I/O, timing, and controller input.
4. Implement and profile graphics/audio.
5. Add local-only game-data integration and FPKG packaging.
6. Test on real hardware and record model/firmware/results.

A GitHub Actions workflow must not claim to produce an FPKG until the ELF build and packaging steps are real and reproducibly validated. Proprietary game data and keys must never enter repository contents or public CI artifacts.
