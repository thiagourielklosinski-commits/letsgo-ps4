# OpenOrbis CI and first build gate

The workflow `.github/workflows/ps4-orbis-smoke.yml` is deliberately a **bootstrap smoke build**, not a Pokémon port build. It compiles a tiny test program to prove that the OpenOrbis SDK and LLVM are installed and usable.

## Runner requirement

The workflow uses a self-hosted Linux x86-64 GitHub Actions runner with labels:

- `self-hosted`
- `linux`
- `x64`
- `orbis`

Install the official OpenOrbis release and LLVM/Clang + LLD on that machine. Set `OO_PS4_TOOLCHAIN` to the extracted SDK root and ensure `clang`, `clang++`, `ld.lld`, CMake, and Ninja are on PATH. Follow the official OpenOrbis installation guide: https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain

The runner must be private and trusted. Do not put game dumps, console credentials, keys, or proprietary SDKs on a public/shared runner.

## Retry policy

GitHub Actions does not safely repair source-code or toolchain errors by retrying blindly. Fix deterministic compiler/configuration errors first. For transient runner/network failures, use the GitHub Actions **Re-run failed jobs** action once. Repeated automatic retries can hide persistent failures and waste runner time.

## What this gate proves

A successful run proves only that a minimal OpenOrbis-targeted C program compiled with the configured toolchain. It does not prove that the game runtime, graphics, sound, input, FPKG packaging, or PS4 hardware execution works.

The root CMake project remains the upstream Windows build. Do not replace it until a real PS4 runtime target exists.
