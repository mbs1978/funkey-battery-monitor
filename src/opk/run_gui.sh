#!/bin/sh
APP_DIR="$(dirname "$0")"
TZ_OFF="$(date +%z 2>/dev/null || echo "+0000")"

if [ -x "$APP_DIR/battery_gui" ]; then
  "$APP_DIR/battery_gui" "$TZ_OFF"
  rc=$?
  if [ "$rc" -eq 0 ]; then
    exit 0
  fi
fi

if command -v python3 >/dev/null 2>&1; then
  exec python3 "$APP_DIR/gui.py"
fi

# Final fallback for minimal firmware if native binary failed to open /dev/fb0
exec > /dev/tty0 2>&1
printf "\033[?25l"
trap 'printf "\033[?25h\033[2J\033[H"' EXIT

i=0
while [ "$i" -lt 30 ]; do
  printf "\033[2J\033[H"
  echo "=== FUNKEY BATTERY MONITOR ==="
  date "+%Y-%m-%d  %H:%M:%S"
  echo "------------------------------"
  found=0
  for f in /sys/class/power_supply/*; do
    if [ -f "$f/voltage_now" ]; then
      found=1
      v=$(cat "$f/voltage_now" 2>/dev/null || echo 0)
      echo "Supply:  $(basename "$f")"
      [ -f "$f/status" ] && echo "Status:  $(cat "$f/status" 2>/dev/null)"
      [ -f "$f/capacity" ] && echo "Charge:  $(cat "$f/capacity" 2>/dev/null)%"
      awk "BEGIN {printf \"Voltage: %.3f V\n\", $v/1000000}"
      if [ -f "$f/current_now" ]; then
        c=$(cat "$f/current_now" 2>/dev/null || echo 0)
        awk "BEGIN {printf \"Current: %.1f mA\n\", $c/1000}"
      fi
      echo "------------------------------"
    fi
  done
  if [ "$found" -eq 0 ]; then
    echo "No battery sensor found."
  fi
  echo "Auto-exit in $((30 - i))s (press key)"
  if read -r -t 1 _dummy </dev/tty0 2>/dev/null; then
    break
  fi
  i=$((i + 1))
done
