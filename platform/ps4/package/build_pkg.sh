#!/usr/bin/env bash
# Build a smoke-test fake PKG from an already generated OpenOrbis eboot.bin.
# This does NOT contain the Pokémon runtime or proprietary game data.
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PS4_DIR="$(cd "$HERE/.." && pwd)"
REPO_ROOT="$(cd "$PS4_DIR/../.." && pwd)"
BOOTSTRAP_DIR="$PS4_DIR/bootstrap"
SDK="${OO_PS4_TOOLCHAIN:-}"
TOOLS_DIR=""
TITLE="${PKG_TITLE:-Let's Go PS4 Bootstrap}"
TITLE_ID="${PKG_TITLE_ID:-LGPX00001}"
VERSION="${PKG_VERSION:-01.00}"
CONTENT_LABEL="${PKG_CONTENT_LABEL:-LGPBOOTSTRAP0000}"
OUT_DIR="${PKG_OUT_DIR:-$REPO_ROOT/out/pkg}"
STAGE="$REPO_ROOT/out/pkg-stage"

if [[ -z "$SDK" || ! -d "$SDK" ]]; then
  echo "ERROR: set OO_PS4_TOOLCHAIN to the extracted OpenOrbis SDK root" >&2
  exit 2
fi
[[ "$TITLE_ID" =~ ^[A-Z]{4}[0-9]{5}$ ]] || { echo "Invalid TITLE_ID: expected 4 letters + 5 digits" >&2; exit 2; }
[[ "$VERSION" =~ ^[0-9]{2}\.[0-9]{2}$ ]] || { echo "Invalid VERSION: expected NN.NN" >&2; exit 2; }
CONTENT_LABEL="$(printf '%s' "$CONTENT_LABEL" | tr '[:lower:]' '[:upper:]' | tr -cd 'A-Z0-9')"
[[ ${#CONTENT_LABEL} -le 16 && ${#CONTENT_LABEL} -gt 0 ]] || { echo "CONTENT_LABEL must contain 1-16 alphanumeric characters" >&2; exit 2; }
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
[[ -x "$PKG_TOOL" ]] || { echo "ERROR: PkgTool.Core missing or not executable: $PKG_TOOL" >&2; exit 2; }
[[ -x "$CREATE_GP4" ]] || { echo "ERROR: create-gp4 missing or not executable: $CREATE_GP4" >&2; exit 2; }
[[ -s "$BOOTSTRAP_DIR/eboot.bin" ]] || { echo "ERROR: build bootstrap first; missing eboot.bin" >&2; exit 2; }

rm -rf "$STAGE"
mkdir -p "$STAGE/sce_sys" "$OUT_DIR"
cp "$BOOTSTRAP_DIR/eboot.bin" "$STAGE/eboot.bin"
python3 "$HERE/make_placeholder_icon.py" "$STAGE/sce_sys/icon0.png"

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
  "$CREATE_GP4" -out pkg.gp4 --content-id="$CONTENT_ID" --files "eboot.bin sce_sys/param.sfo sce_sys/icon0.png"
  "$PKG_TOOL" pkg_build pkg.gp4 "$OUT_DIR"
)
PKG_PATH="$OUT_DIR/$CONTENT_ID.pkg"
[[ -s "$PKG_PATH" ]] || { echo "ERROR: expected package not created: $PKG_PATH" >&2; exit 1; }
if "$PKG_TOOL" pkg_validate "$PKG_PATH"; then
  echo "PKG validation passed: $PKG_PATH"
else
  echo "ERROR: package validation failed: $PKG_PATH" >&2
  exit 1
fi
