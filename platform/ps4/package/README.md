# PS4 package staging

## Bootstrap smoke package

CI uses `build_bootstrap_pkg.sh` to package the OpenOrbis bootstrap for pipeline tests. It is not the game.

## Production package

`build_pkg.sh` is reserved for the real game runtime. It requires `platform/ps4/runtime/build/eboot.bin`. If that runtime EBOOT does not exist, the script exits instead of silently packaging the bootstrap.

It creates `sce_sys/param.sfo`, `icon0.png`, a GP4 manifest and a fake PKG with OpenOrbis LibOrbisPkg, then validates the result.

Set `OO_PS4_TOOLCHAIN` to the OpenOrbis SDK root. Optional metadata variables are `PKG_TITLE`, `PKG_TITLE_ID`, `PKG_VERSION`, `PKG_CONTENT_LABEL` and `PKG_OUT_DIR`.

Game data is installed separately from user-supplied files. Never embed or publish copyrighted game dumps, keys, firmware or proprietary SDK files.
