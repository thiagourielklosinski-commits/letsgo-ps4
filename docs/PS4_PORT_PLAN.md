# PS4 port plan

Experimental PS4 porting track. The upstream `main` branch remains unchanged.

## Goals
- Aim for an initial 30 FPS, subject to real hardware testing.
- Keep all PS4 work on `Ps4-port`.
- Use the user's own legally obtained game dump locally. Never commit or upload game data, keys, firmware, or proprietary SDK files.
- Create `/data/ps4lgp/` with `game/`, `saves/`, `config/`, and `logs/` on first launch.
- Produce an FPKG only after a real PS4 executable and local packaging flow are implemented and validated.

## Technical reality
The inherited upstream project is a Windows x86-64 runtime with Windows-specific dependencies and a Vulkan graphics path. It is not yet a PS4 port. A real port requires a verified PS4 homebrew toolchain, platform/runtime adaptations, graphics/audio/input/filesystem implementations, and hardware testing. Do not assume Vulkan is available on PS4 or promise compatibility before testing.

## Milestones
1. Verify a legally usable PS4 homebrew toolchain by building a minimal ELF.
2. Add a platform abstraction while preserving the Windows build.
3. Port guest execution, memory, threads, and ABI handling.
4. Implement a verified PS4 graphics backend, audio, and controller input.
5. Add first-launch data-directory creation and save/config handling.
6. Add local-only game dump selection and FPKG packaging; never upload proprietary game data to CI.
7. Test on each supported PS4 model and firmware.

No PS4 backend, ELF, or FPKG is claimed to exist until built and validated.