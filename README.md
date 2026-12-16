# FunKey S Battery Monitor (`BatteryMonitor.opk`)

A zero-dependency graphical `/dev/fb0` battery & power telemetry OPK built for the **FunKey S** handheld (240×240 IPS display, Allwinner V3s + AXP209 PMIC).

## Features

- **240×240 Framebuffer UI (`src/opk/gui.py`)**: Pure Python 3 standard library rendering directly to `/dev/fb0` with auto-detected 16bpp RGB565 / 32bpp BGRA/RGBA pixel format, stride, and `yoffset`.
- **Two Interactive Pages**:
  - **Dashboard**: Date & live blinking clock, USB/BAT source badge, animated color-coded battery gauge, charging/discharging state, voltage (`V`), instantaneous current flow (`+mA IN` / `-mA OUT`), power (`W`), and temperature (when exposed).
  - **Live Telemetry Graph** (D-Pad Left/Right): Rolling 60-sample sparklines for voltage (`MIN` / `MAX` / `NOW`) and current (`mA`), plus session accumulated `NET mAh` and detected sysfs power supplies.
- **Safe Console & Input Handling**: Switches `/dev/tty0` to graphics mode (`KD_GRAPHICS`) during run and restores `KD_TEXT` on exit; drains launcher bounce events on startup; ignores `KEY_POWER`; polls input at 20 Hz while sampling sensors at 2 Hz (~1% CPU) to avoid CPU-induced voltage droop.
- **Minimal-Firmware Fallback (`src/opk/run_gui.sh`)**: Falls back to a live-refreshing `/dev/tty0` shell readout if `python3` is absent on the firmware.

## Controls on FunKey S

- **D-Pad Left / Right / Up / Down**: Switch between Dashboard and Live Telemetry Graph.
- **Any Face / Start / Select Button**: Exit cleanly back to the launcher.

## Building the OPK

Requires `python3` and `mksquashfs` (`brew install squashfs` on macOS):

```sh
./scripts/build_opk.sh
```

This generates `src/opk/icon.png` and packages `dist/BatteryMonitor.opk`.

## Installing on FunKey S

Copy `dist/BatteryMonitor.opk` to the `Applications/` folder on your FunKey S SD card (e.g. `/mnt/Applications/BatteryMonitor.opk` or via USB mass storage).

## Testing & Desktop Preview

```sh
python3 -m unittest discover -s tests -v
python3 scripts/preview_gui.py
```
