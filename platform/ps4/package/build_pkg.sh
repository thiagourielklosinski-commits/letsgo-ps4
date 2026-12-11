#!/usr/bin/env bash
# Production game PKG. Requires a separately built real PS4 runtime EBOOT.
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PS4_DIR="$(cd "$HERE/.." && pwd)"
REPO_ROOT="$(cd "$PS4_DIR/../.." && pwd)"
RUNTIME_EBOOT="$PS4_DIR/runtime/build/eboot.bin"
SDK="${OO_PS4_TOOLCHAIN:-}"
TITLE="${PKG_TITLE:-Pokemon Lets Go PS4}"
TITLE_ID="${PKG_TITLE_ID:-LGPX00001}"
VERSION="${PKG_VERSION:-01.00}"
CONTENT_LABEL="${PKG_CONTENT_LABEL:-LGPPS4GAME00000}"
OUT_DIR="${PKG_OUT_DIR:-$REPO_ROOT/out/pkg}"
ICON_FILE="${PS4_ICON_FILE:-$REPO_ROOT/icon0.jpg}"
SUPPORT_DIR="${PS4_SUPPORT_MODULES_DIR:-}"
[[ -s "$SUPPORT_DIR/sce_module/libc.prx" ]] || { echo "ERROR: OpenOrbis support module missing: sce_module/libc.prx (set PS4_SUPPORT_MODULES_DIR)" >&2; exit 2; }
[[ -s "$SUPPORT_DIR/sce_module/libSceFios2.prx" ]] || { echo "ERROR: OpenOrbis support module missing: sce_module/libSceFios2.prx" >&2; exit 2; }
[[ -s "$SUPPORT_DIR/sce_sys/about/right.sprx" ]] || { echo "ERROR: OpenOrbis support module missing: sce_sys/about/right.sprx" >&2; exit 2; }
STAGE="$REPO_ROOT/out/pkg-stage"

if [[ -z "$SDK" || ! -d "$SDK" ]]; then
  echo "ERROR: set OO_PS4_TOOLCHAIN to the extracted OpenOrbis SDK root" >&2
  exit 2
fi
[[ "$TITLE_ID" =~ ^[A-Z]{4}[0-9]{5}$ ]] || { echo "Invalid TITLE_ID" >&2; exit 2; }
[[ "$VERSION" =~ ^[0-9]{2}\.[0-9]{2}$ ]] || { echo "Invalid VERSION" >&2; exit 2; }
CONTENT_LABEL="${CONTENT_LABEL^^}"
CONTENT_LABEL="$(printf "%s" "$CONTENT_LABEL" | tr -cd "A-Z0-9")"
[[ ${#CONTENT_LABEL} -le 16 && ${#CONTENT_LABEL} -gt 0 ]] || { echo "Invalid CONTENT_LABEL" >&2; exit 2; }
CONTENT_LABEL="${CONTENT_LABEL}0000000000000000"
CONTENT_LABEL="${CONTENT_LABEL:0:16}"
CONTENT_ID="IV0000-${TITLE_ID}_00-${CONTENT_LABEL}"

if [[ -x "$SDK/bin/linux/create-gp4" ]]; then
  TOOLS_DIR="$SDK/bin/linux"
elif [[ -x "$SDK/bin/create-gp4" ]]; then
  TOOLS_DIR="$SDK/bin"
else
  echo "ERROR: create-gp4 not found under $SDK/bin" >&2
  exit 2
fi
PKG_TOOL="$TOOLS_DIR/PkgTool.Core"
CREATE_GP4="$TOOLS_DIR/create-gp4"
[[ -x "$PKG_TOOL" ]] || { echo "ERROR: PkgTool.Core missing: $PKG_TOOL" >&2; exit 2; }
[[ -x "$CREATE_GP4" ]] || { echo "ERROR: create-gp4 missing: $CREATE_GP4" >&2; exit 2; }
[[ -s "$RUNTIME_EBOOT" ]] || { echo "ERROR: real runtime EBOOT missing: $RUNTIME_EBOOT (refusing to package bootstrap)" >&2; exit 2; }
[[ -s "$ICON_FILE" ]] || { echo "ERROR: custom icon not found: $ICON_FILE" >&2; echo "Place your own icon0.jpg in the repository root or set PS4_ICON_FILE." >&2; exit 2; }

rm -rf "$STAGE"
mkdir -p "$STAGE/sce_sys/about" "$STAGE/sce_module" "$OUT_DIR"
cp "$RUNTIME_EBOOT" "$STAGE/eboot.bin"
cp "$SUPPORT_DIR/sce_module/libc.prx" "$STAGE/sce_module/libc.prx"
cp "$SUPPORT_DIR/sce_module/libSceFios2.prx" "$STAGE/sce_module/libSceFios2.prx"
cp "$SUPPORT_DIR/sce_sys/about/right.sprx" "$STAGE/sce_sys/about/right.sprx"
convert "$ICON_FILE" -resize 512x512^ -gravity center -extent 512x512 -strip -define png:color-type=2 "$STAGE/sce_sys/icon0.png"

SFO="$STAGE/sce_sys/param.sfo"
export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1
"$PKG_TOOL" sfo_new "$SFO"
set_entry() {
  "$PKG_TOOL" sfo_setentry "$SFO" "$1" --type "$2" --maxsize "$3" --value "$4"
}
set_entry APP_TYPE Integer 4 1
set_entry ATTRIBUTE Integer 4 0
set_entry CATEGORY Utf8 4 gd
set_entry CONTENT_ID Utf8 48 "$CONTENT_ID"
set_entry TITLE_ID Utf8 12 "$TITLE_ID"
set_entry TITLE Utf8 128 "$TITLE"
set_entry VERSION Utf8 8 "$VERSION"
set_entry APP_VER Utf8 8 "$VERSION"
set_entry SYSTEM_VER Integer 4 0
set_entry DOWNLOAD_DATA_SIZE Integer 4 0

(
  cd "$STAGE"
  "$CREATE_GP4" -out pkg.gp4 --content-id="$CONTENT_ID" --files "eboot.bin sce_sys/param.sfo sce_sys/icon0.png sce_module/libc.prx sce_module/libSceFios2.prx sce_sys/about/right.sprx"
  echo "Staged PKG files:"
  find . -type f -print | sort
  echo "Generated GP4 manifest:"
  cat pkg.gp4
  "$PKG_TOOL" pkg_build pkg.gp4 "$OUT_DIR"
)
PKG_PATH="$OUT_DIR/$CONTENT_ID.pkg"
[[ -s "$PKG_PATH" ]] || { echo "ERROR: expected package not created: $PKG_PATH" >&2; exit 1; }
"$PKG_TOOL" pkg_validate "$PKG_PATH"
VERIFY_DIR="$(mktemp -d)"
trap 'rm -rf "$VERIFY_DIR"' EXIT
"$PKG_TOOL" pkg_extractinnerpfs "$PKG_PATH" "$VERIFY_DIR/inner.pfs"
"$PKG_TOOL" pfs_extract --verbose "$VERIFY_DIR/inner.pfs" "$VERIFY_DIR/inner"
find "$VERIFY_DIR/inner" -maxdepth 5 -type f -print | sort
for required in \
  sce_module/libc.prx \
  sce_module/libSceFios2.prx \
  sce_sys/about/right.sprx; do
  [[ -s "$VERIFY_DIR/inner/uroot/$required" ]] || {
    echo "ERROR: package inner PFS is missing $required" >&2
    exit 1
  }
done
echo "PKG validation and support-module extraction passed: $PKG_PATH"
