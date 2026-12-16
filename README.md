# FunKey S Battery Monitor (`BatteryMonitor.opk`)

A zero-dependency native graphical `/dev/fb0` battery & power telemetry OPK built for the **FunKey S** handheld (240×240 IPS display, Allwinner V3s + AXP209 PMIC).

Stock FunKey-OS firmware does not ship with `python3`, so the OPK packages a tiny (~19 KB) statically linked ARMv7 Linux EABI C binary (`battery_gui`) compiled directly with `arm-none-eabi-gcc` using direct Linux syscalls—requiring **no Python runtime and no shared libraries** on the FunKey S.

## Features

- **Native ARMv7 Framebuffer UI (`src/native/`)**: Direct `/dev/fb0` 240×240 rendering with auto-detected 16bpp RGB565 / 32bpp BGRA/RGBA pixel format, stride, and `yoffset`.
- **Two Interactive Pages**:
  - **Dashboard**: Date & live blinking `HH:MM:SS` clock, `USB`/`BAT` source badge, animated color-coded battery gauge, charging/discharging state, voltage (`V`), instantaneous current flow (`+mA IN` / `-mA OUT`), power (`W`), and temperature (`°C`).
  - **Live Telemetry Graph** (D-Pad Left/Right): Rolling 60-sample sparklines for voltage (`MIN` / `MAX` / `NOW`) and current (`mA`), plus session accumulated `NET mAh` and detected sysfs power supply info.
- **Safe Console & Input Handling**: Switches `/dev/tty0` to graphics mode (`KD_GRAPHICS`) during run and restores `KD_TEXT` on exit; drains launcher bounce events on startup; ignores `KEY_POWER`; polls `/dev/input/event*` at 20 Hz while sampling sensors at 2 Hz (~1% CPU) to avoid CPU-induced voltage droop.
- **Fallbacks (`src/opk/run_gui.sh`)**: Runs the native `battery_gui` binary first, with `gui.py` (Python 3) and `/dev/tty0` shell readouts as fallbacks.

## Controls on FunKey S

- **D-Pad Left / Right / Up / Down**: Switch between Dashboard and Live Telemetry Graph.
- **Any Face / Start / Select Button**: Exit cleanly back to the launcher.

## Building the OPK

Requires `arm-none-eabi-gcc`, `python3` (only on the build machine for `icon.png`), and `mksquashfs`:

```sh
./scripts/build_opk.sh
```

This compiles `src/opk/battery_gui`, generates `src/opk/icon.png`, and packages `dist/BatteryMonitor.opk`.

## Installing on FunKey S

Copy `dist/BatteryMonitor.opk` to the `Applications/` folder on your FunKey S SD card.

## Testing & Preview

```sh
cc -Wall -Wextra -Werror -O2 tests/test_native.c src/native/ui_core.c -o /tmp/test_native && /tmp/test_native
python3 -B -m unittest discover -s tests -v
python3 -B scripts/preview_gui.py
```
