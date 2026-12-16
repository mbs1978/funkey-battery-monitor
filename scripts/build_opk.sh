#!/bin/sh
set -eu

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
OPK_SRC="$ROOT_DIR/src/opk"
OUT_DIR="$ROOT_DIR/dist"
OUT_OPK="${1:-$OUT_DIR/BatteryMonitor.opk}"

if ! command -v mksquashfs >/dev/null 2>&1; then
  echo "Error: mksquashfs not found. Install squashfs-tools (e.g. brew install squashfs)." >&2
  exit 1
fi

python3 "$ROOT_DIR/scripts/generate_icon.py"
rm -rf "$OPK_SRC/__pycache__"
chmod +x "$OPK_SRC/run_gui.sh" "$OPK_SRC/gui.py"
mkdir -p "$(dirname "$OUT_OPK")"

mksquashfs "$OPK_SRC" "$OUT_OPK" -all-root -noappend -no-exports -no-xattrs -wildcards -e "__pycache__" "*.pyc"
echo "Built OPK: $OUT_OPK"
