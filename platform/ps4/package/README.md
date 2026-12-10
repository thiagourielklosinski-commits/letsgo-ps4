# PS4 package staging

This directory prepares an OpenOrbis fake-PKG from the bootstrap. It is a
packaging smoke test only; it is not a Pokémon-ready build.

## Build

After the bootstrap workflow has built `platform/ps4/bootstrap/eboot.bin`:

```bash
export OO_PS4_TOOLCHAIN=/path/to/OpenOrbis-PS4-Toolchain
platform/ps4/package/build_pkg.sh
```

Optional environment variables:
- `PKG_TITLE` (default: `Let's Go PS4 Bootstrap`)
- `PKG_TITLE_ID` (default: `LGPX00001`, 4 letters + 5 digits)
- `PKG_VERSION` (default: `01.00`)
- `PKG_CONTENT_LABEL` (default: `LGPBOOTSTRAP0000`, up to 16 alphanumeric characters)
- `PKG_OUT_DIR` (default: `out/pkg`)

The script copies the current bootstrap EBOOT, creates a neutral opaque 512x512
24-bit placeholder icon, writes `sce_sys/param.sfo`, generates `pkg.gp4`,
builds the fake PKG with OpenOrbis `PkgTool.Core`, then runs
`pkg_validate`. It requires the OpenOrbis `create-gp4` and `PkgTool.Core`
tools and their runtime dependencies.

## Before a real game package

Replace the bootstrap EBOOT with the completed PS4 runtime EBOOT, add only
redistributable runtime modules/assets, use final original app artwork and
metadata, and verify launch/install on the target PS4. Game data must be
provided by the user through the supported installer; never embed or publish
copyrighted game dumps, keys, firmware, or proprietary SDK files in CI.

The placeholder title ID/content ID are development identifiers and must be
reviewed before distributing any package.
