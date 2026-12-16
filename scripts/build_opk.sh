#!/bin/sh
set -eu

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
OPK_SRC="$ROOT_DIR/src/opk"
NATIVE_SRC="$ROOT_DIR/src/native"
OUT_DIR="$ROOT_DIR/dist"
OUT_OPK="${1:-$OUT_DIR/BatteryMonitor.opk}"

if ! command -v mksquashfs >/dev/null 2>&1; then
  echo "Error: mksquashfs not found. Install squashfs-tools (e.g. brew install squashfs)." >&2
  exit 1
fi

if ! command -v arm-none-eabi-gcc >/dev/null 2>&1; then
  echo "Error: arm-none-eabi-gcc not found. Install Arm GNU Toolchain." >&2
  exit 1
fi

arm-none-eabi-gcc \
  -ffreestanding -Wall -Wextra -Werror -Os \
  -march=armv7-a -marm -mfloat-abi=soft \
  -fno-unwind-tables -fno-asynchronous-unwind-tables \
  -ffunction-sections -fdata-sections \
  -nostdlib -static -Wl,--build-id=none -Wl,--gc-sections \
  -T "$NATIVE_SRC/linux_arm.ld" \
  "$NATIVE_SRC/main_arm.c" "$NATIVE_SRC/ui_core.c" -lgcc \
  -o "$OPK_SRC/battery_gui"

arm-none-eabi-strip --strip-all "$OPK_SRC/battery_gui"

python3 "$ROOT_DIR/scripts/generate_icon.py"
rm -rf "$OPK_SRC/__pycache__"
chmod +x "$OPK_SRC/run_gui.sh" "$OPK_SRC/gui.py" "$OPK_SRC/battery_gui"
mkdir -p "$(dirname "$OUT_OPK")"

mksquashfs "$OPK_SRC" "$OUT_OPK" -all-root -noappend -no-exports -no-xattrs -wildcards -e "__pycache__" "*.pyc"
echo "Built OPK: $OUT_OPK"
