#!/usr/bin/env python3
"""Render desktop PNG previews of the 240x240 FunKey S Battery Monitor UI."""

import os
import sys
import time

ROOT_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT_DIR, "src", "opk"))

import gui  # noqa: E402


def render_scenarios(out_dir: str) -> None:
    os.makedirs(out_dir, exist_ok=True)
    fixed_time = time.strptime("2026-12-15 20:48:30", "%Y-%m-%d %H:%M:%S")

    # 1. Discharging dashboard
    cfg = gui.FBConfig(bpp=32)
    app = gui.BatteryMonitorApp(cfg)
    discharging = {
        "found": True,
        "supply": "axp20x-battery",
        "volt": 3.842,
        "cap": 68,
        "status": "DISCHARGING",
        "curr_ma": -320.0,
        "power_mw": 3.842 * 320.0,
        "usb_online": False,
        "temp_c": 33.4,
        "supplies": ["axp20x-battery", "axp20x-usb"],
    }
    p1 = os.path.join(out_dir, "preview_discharging.png")
    with open(p1, "wb") as f:
        f.write(app.render_frame(discharging, frame_idx=0, now_struct=fixed_time).to_png_bytes())

    # 2. Charging dashboard
    charging = {
        "found": True,
        "supply": "axp20x-battery",
        "volt": 4.118,
        "cap": 84,
        "status": "CHARGING",
        "curr_ma": 485.0,
        "power_mw": 4.118 * 485.0,
        "usb_online": True,
        "temp_c": 36.1,
        "supplies": ["axp20x-battery", "axp20x-usb"],
    }
    p2 = os.path.join(out_dir, "preview_charging.png")
    with open(p2, "wb") as f:
        f.write(app.render_frame(charging, frame_idx=2, now_struct=fixed_time).to_png_bytes())

    # 3. Live sparkline page
    graph_app = gui.BatteryMonitorApp(cfg)
    graph_app.page = 1
    ts = 100.0
    for idx in range(20):
        s = dict(discharging)
        s["volt"] = 3.88 - idx * 0.003 + (0.008 if idx % 3 == 0 else 0.0)
        s["curr_ma"] = -290.0 - (idx % 5) * 15.0
        graph_app.record_sample(s, now_mono=ts + idx * 0.5)
    p3 = os.path.join(out_dir, "preview_graph.png")
    with open(p3, "wb") as f:
        f.write(graph_app.render_frame(s, frame_idx=0, now_struct=fixed_time).to_png_bytes())

    print(f"Wrote previews:\n- {p1}\n- {p2}\n- {p3}")


if __name__ == "__main__":
    target = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT_DIR, "dist", "previews")
    render_scenarios(target)
