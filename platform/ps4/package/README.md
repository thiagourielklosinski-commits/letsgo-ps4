# PS4 package staging

## Bootstrap smoke package

CI uses `build_bootstrap_pkg.sh` to package the OpenOrbis bootstrap for pipeline tests. It is not the game.

Both package scripts require the three standard OpenOrbis support modules:
`sce_module/libc.prx`, `sce_module/libSceFios2.prx`, and
`sce_sys/about/right.sprx`. Build them from the official OpenOrbis v0.5.4
source tree (`src/modules/{libc,libSceFios2,right}`) with the same SDK, then
set `PS4_SUPPORT_MODULES_DIR` to a directory containing that layout. The CI
workflow builds these modules from source at the pinned v0.5.4 tag. The
binaries are generated during packaging and are not committed to this repo. The CI artifact also includes the matching source archive and GPL-3.0 license.

## Production package

`build_pkg.sh` is reserved for the real game runtime. It requires `platform/ps4/runtime/build/eboot.bin`. If that runtime EBOOT does not exist, the script exits instead of silently packaging the bootstrap.

It creates `sce_sys/param.sfo`, `icon0.png`, a GP4 manifest and the production PKG with OpenOrbis LibOrbisPkg, then validates the result. The production package uses the project's custom root `icon0.jpg` by default (or `PS4_ICON_FILE` when set); it refuses to substitute a generated placeholder icon.

Set `OO_PS4_TOOLCHAIN` to the OpenOrbis SDK root. Optional metadata variables are `PKG_TITLE`, `PKG_TITLE_ID`, `PKG_VERSION`, `PKG_CONTENT_LABEL` and `PKG_OUT_DIR`.

Game data is installed separately from user-supplied files. Never embed or publish copyrighted game dumps, keys, firmware or proprietary SDK files.
