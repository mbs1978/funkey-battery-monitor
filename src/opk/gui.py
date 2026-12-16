#!/usr/bin/env python3
"""Framebuffer Battery & Power Telemetry UI for FunKey S (240x240)."""

from collections import deque
import fcntl
import glob
import os
import struct
import sys
import time
import zlib

W, H = 240, 240
HISTORY_LEN = 60

# Linux ioctl constants
FBIOGET_VSCREENINFO = 0x4600
FBIOGET_FSCREENINFO = 0x4602
KDSETMODE = 0x4B3A
KD_TEXT = 0
KD_GRAPHICS = 1

# Linux input event codes (EV_KEY: standard arrows + FunKey-OS fkgpiod keys)
EV_KEY = 1
KEY_R = 19
KEY_U = 22
KEY_D = 32
KEY_K = 37  # FN modifier
KEY_L = 38
KEY_N = 49  # R shoulder
KEY_M = 50  # L shoulder
KEY_UP = 103
KEY_LEFT = 105
KEY_RIGHT = 106
KEY_DOWN = 108
KEY_POWER = 116
IGNORED_KEYS = {KEY_POWER, KEY_K}
NAV_LEFT_CODES = {KEY_LEFT, KEY_UP, KEY_L, KEY_U, KEY_M}
NAV_RIGHT_CODES = {KEY_RIGHT, KEY_DOWN, KEY_R, KEY_D, KEY_N}

# Crisp 5x7 bitmap font (complete ASCII coverage for telemetry & labels)
FONT = {
    '0': [0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E],
    '1': [0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E],
    '2': [0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F],
    '3': [0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E],
    '4': [0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02],
    '5': [0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E],
    '6': [0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E],
    '7': [0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08],
    '8': [0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E],
    '9': [0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C],
    ':': [0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00],
    '.': [0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C],
    ',': [0x00, 0x00, 0x00, 0x00, 0x0C, 0x04, 0x08],
    '-': [0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00],
    '+': [0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00],
    '%': [0x19, 0x19, 0x02, 0x04, 0x08, 0x13, 0x13],
    '/': [0x01, 0x01, 0x02, 0x04, 0x08, 0x10, 0x10],
    '<': [0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02],
    '>': [0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08],
    '(': [0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02],
    ')': [0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08],
    '[': [0x0E, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0E],
    ']': [0x0E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0E],
    '=': [0x00, 0x00, 0x1F, 0x00, 0x1F, 0x00, 0x00],
    '!': [0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04],
    '?': [0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04],
    '_': [0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F],
    '°': [0x06, 0x09, 0x06, 0x00, 0x00, 0x00, 0x00],
    ' ': [0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00],
    'A': [0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11],
    'B': [0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E],
    'C': [0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E],
    'D': [0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C],
    'E': [0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F],
    'F': [0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10],
    'G': [0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F],
    'H': [0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11],
    'I': [0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E],
    'J': [0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C],
    'K': [0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11],
    'L': [0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F],
    'M': [0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11],
    'N': [0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11],
    'O': [0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E],
    'P': [0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10],
    'Q': [0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D],
    'R': [0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11],
    'S': [0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E],
    'T': [0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04],
    'U': [0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E],
    'V': [0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04],
    'W': [0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11],
    'X': [0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11],
    'Y': [0x11, 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04],
    'Z': [0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F],
    'h': [0x10, 0x10, 0x16, 0x19, 0x11, 0x11, 0x11],
    'm': [0x00, 0x00, 0x1A, 0x15, 0x15, 0x11, 0x11],
}


class FBConfig:
    """Framebuffer geometry and pixel format configuration."""

    def __init__(self, width=W, height=H, bpp=32, stride=None, yoffset=0,
                 r_off=16, g_off=8, b_off=0):
        self.width = width
        self.height = height
        self.bpp = bpp
        self.bpp_bytes = 2 if bpp == 16 else 4
        self.stride = stride if stride else width * self.bpp_bytes
        self.yoffset = yoffset
        self.r_off = r_off
        self.g_off = g_off
        self.b_off = b_off

    @classmethod
    def detect(cls, fb_fd=None):
        """Detect framebuffer geometry via ioctl, sysfs, or safe defaults."""
        width, height, bpp, stride, yoffset = W, H, 32, None, 0
        r_off, g_off, b_off = 16, 8, 0

        if fb_fd is not None:
            try:
                vinfo = bytearray(160)
                fcntl.ioctl(fb_fd, FBIOGET_VSCREENINFO, vinfo)
                xres, yres, _vx, _vy, _xoff, yoff, bits = struct.unpack_from("<7I", vinfo, 0)
                r_o, _r_l, _r_m, g_o, _g_l, _g_m, b_o, _b_l, _b_m = struct.unpack_from("<9I", vinfo, 32)
                if xres > 0 and yres > 0 and bits in (16, 24, 32):
                    width, height, bpp, yoffset = xres, yres, bits, yoff
                    r_off, g_off, b_off = r_o, g_o, b_o
            except Exception:
                pass

            try:
                finfo = bytearray(68)
                fcntl.ioctl(fb_fd, FBIOGET_FSCREENINFO, finfo)
                # line_length is at offset 48 (after id[16], smem_start, smem_len, type, type_aux, visual, xpanstep, ypanstep, ywrapstep, padding)
                # Use sysfs stride as primary when available for portability across 32/64-bit struct padding
            except Exception:
                pass

        try:
            with open("/sys/class/graphics/fb0/bits_per_pixel") as f:
                sys_bpp = int(f.read().strip())
                if sys_bpp in (16, 32):
                    bpp = sys_bpp
        except Exception:
            pass

        try:
            with open("/sys/class/graphics/fb0/stride") as f:
                sys_stride = int(f.read().strip())
                if sys_stride >= width * (2 if bpp == 16 else 4):
                    stride = sys_stride
        except Exception:
            pass

        return cls(width=width, height=height, bpp=bpp, stride=stride,
                   yoffset=yoffset, r_off=r_off, g_off=g_off, b_off=b_off)

    def pack_color(self, r, g, b):
        """Pack an RGB tuple into native framebuffer bytes."""
        if self.bpp == 16:
            val = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
            return struct.pack("<H", val)
        if self.r_off == 0 and self.b_off == 16:
            return struct.pack("<BBBB", r, g, b, 255)
        return struct.pack("<BBBB", b, g, r, 255)


class Canvas:
    """240x240 software framebuffer canvas with primitive drawing helpers."""

    def __init__(self, cfg: FBConfig):
        self.cfg = cfg
        self.stride = cfg.stride
        self.bpp_bytes = cfg.bpp_bytes
        self.bg_buf = self._build_gradient_bg()
        self.buf = bytearray(self.bg_buf)

    def _build_gradient_bg(self):
        bg = bytearray(self.stride * H)
        for y in range(H):
            t = y / (H - 1)
            r = int(20 + t * 22)
            g = int(38 + t * 30)
            b = int(58 + t * 40)
            row = self.cfg.pack_color(r, g, b) * W
            off = y * self.stride
            bg[off:off + len(row)] = row
        return bytes(bg)

    def clear(self):
        self.buf[:] = self.bg_buf

    def fill_rect(self, x, y, w, h, col):
        x0, y0 = max(0, int(x)), max(0, int(y))
        x1, y1 = min(W, int(x + w)), min(H, int(y + h))
        if x1 <= x0 or y1 <= y0:
            return
        row_data = col * (x1 - x0)
        row_len = len(row_data)
        for py in range(y0, y1):
            idx = py * self.stride + x0 * self.bpp_bytes
            self.buf[idx:idx + row_len] = row_data

    def draw_rounded_card(self, x, y, w, h, fill_col, border_col=None):
        """Draw a rectangle with 2px chamfered corners and optional 1px border."""
        if border_col is not None:
            self.fill_rect(x + 2, y, w - 4, h, border_col)
            self.fill_rect(x, y + 2, w, h - 4, border_col)
            self.fill_rect(x + 1, y + 1, w - 2, h - 2, border_col)
            self.fill_rect(x + 2, y + 1, w - 4, h - 2, fill_col)
            self.fill_rect(x + 1, y + 2, w - 2, h - 4, fill_col)
        else:
            self.fill_rect(x + 2, y, w - 4, h, fill_col)
            self.fill_rect(x, y + 2, w, h - 4, fill_col)
            self.fill_rect(x + 1, y + 1, w - 2, h - 2, fill_col)

    def draw_line(self, x0, y0, x1, y1, col):
        """Draw a crisp 1px Bresenham line."""
        x0, y0, x1, y1 = int(x0), int(y0), int(x1), int(y1)
        dx = abs(x1 - x0)
        dy = -abs(y1 - y0)
        sx = 1 if x0 < x1 else -1
        sy = 1 if y0 < y1 else -1
        err = dx + dy
        while True:
            self.fill_rect(x0, y0, 1, 1, col)
            if x0 == x1 and y0 == y1:
                break
            e2 = 2 * err
            if e2 >= dy:
                err += dy
                x0 += sx
            if e2 <= dx:
                err += dx
                y0 += sy

    def draw_text(self, x, y, text, scale, col, shadow_col=None):
        cx = int(x)
        cy = int(y)
        for ch in text:
            glyph = FONT.get(ch, FONT.get(ch.upper(), FONT[' ']))
            for r_idx, row in enumerate(glyph):
                for c_idx in range(5):
                    if row & (1 << (4 - c_idx)):
                        px = cx + c_idx * scale
                        py = cy + r_idx * scale
                        if shadow_col is not None:
                            self.fill_rect(px + 1, py + 1, scale, scale, shadow_col)
                        self.fill_rect(px, py, scale, scale, col)
            cx += 6 * scale

    def to_png_bytes(self):
        """Export current 240x240 canvas as RGBA PNG bytes (for desktop preview/tests)."""
        raw = bytearray()
        is_16 = self.cfg.bpp == 16
        rgb_order = (self.cfg.r_off == 0 and self.cfg.b_off == 16)
        for y in range(H):
            raw.append(0)
            row_base = y * self.stride
            for x in range(W):
                idx = row_base + x * self.bpp_bytes
                if is_16:
                    val = struct.unpack_from("<H", self.buf, idx)[0]
                    r = (val >> 8) & 0xF8
                    g = (val >> 3) & 0xFC
                    b = (val << 3) & 0xF8
                else:
                    c0, c1, c2, _ = self.buf[idx:idx + 4]
                    if rgb_order:
                        r, g, b = c0, c1, c2
                    else:
                        b, g, r = c0, c1, c2
                raw.extend((r, g, b, 255))

        def chunk(tag, data):
            crc = zlib.crc32(tag + data) & 0xFFFFFFFF
            return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", crc)

        ihdr = struct.pack(">IIBBBBB", W, H, 8, 6, 0, 0, 0)
        return (
            b"\x89PNG\r\n\x1a\n"
            + chunk(b"IHDR", ihdr)
            + chunk(b"IDAT", zlib.compress(bytes(raw), 6))
            + chunk(b"IEND", b"")
        )


def _read_int(path):
    try:
        with open(path) as f:
            return int(f.read().strip())
    except Exception:
        return None


def _read_str(path):
    try:
        with open(path) as f:
            return f.read().strip()
    except Exception:
        return None


def read_power(power_supply_dir="/sys/class/power_supply", thermal_dir="/sys/class/thermal"):
    """Read battery voltage, capacity, current flow, USB state, and temperature."""
    supplies = sorted(glob.glob(os.path.join(power_supply_dir, "*")))
    batt_path = None
    usb_online = False
    supply_names = []

    for path in supplies:
        name = os.path.basename(path)
        supply_names.append(name)
        ptype = (_read_str(os.path.join(path, "type")) or "").lower()
        lname = name.lower()

        if ptype in ("usb", "mains") or "usb" in lname or "ac" in lname:
            online = _read_int(os.path.join(path, "online"))
            present = _read_int(os.path.join(path, "present"))
            if online == 1 or present == 1:
                usb_online = True

        if os.path.exists(os.path.join(path, "voltage_now")):
            if batt_path is None or ptype == "battery" or "bat" in lname:
                batt_path = path

    temp_c = None
    if batt_path is not None:
        raw_temp = _read_int(os.path.join(batt_path, "temp"))
        if raw_temp is not None:
            # power_supply temp is tenths of degC in Linux sysfs
            temp_c = raw_temp / 10.0

    if temp_c is None:
        for tpath in sorted(glob.glob(os.path.join(thermal_dir, "thermal_zone*", "temp"))):
            raw_t = _read_int(tpath)
            if raw_t is not None and -40000 < raw_t < 150000:
                temp_c = raw_t / 1000.0 if abs(raw_t) > 200 else float(raw_t)
                break

    if batt_path is None:
        return {
            "found": False,
            "supply": "NONE",
            "volt": 0.0,
            "cap": 0,
            "status": "NO SENSOR",
            "curr_ma": 0.0,
            "power_mw": 0.0,
            "usb_online": usb_online,
            "temp_c": temp_c,
            "supplies": supply_names,
        }

    raw_v = _read_int(os.path.join(batt_path, "voltage_now"))
    volt = (raw_v / 1000000.0) if raw_v is not None else 0.0

    cap = _read_int(os.path.join(batt_path, "capacity"))
    if cap is None:
        cap = int(max(0, min(100, (volt - 3.30) / (4.15 - 3.30) * 100)))
    else:
        cap = max(0, min(100, cap))

    status = (_read_str(os.path.join(batt_path, "status")) or "UNKNOWN").upper()

    raw_c = _read_int(os.path.join(batt_path, "current_now"))
    curr_ma = (raw_c / 1000.0) if raw_c is not None else 0.0
    # Some AXP209 drivers expose unsigned magnitude in current_now while status says DISCHARGING
    if status == "DISCHARGING" and curr_ma > 0:
        curr_ma = -curr_ma
    elif "CHARG" in status and "DIS" not in status and "NOT" not in status and curr_ma < 0:
        curr_ma = -curr_ma

    power_mw = volt * abs(curr_ma)

    return {
        "found": True,
        "supply": os.path.basename(batt_path),
        "volt": volt,
        "cap": cap,
        "status": status,
        "curr_ma": curr_ma,
        "power_mw": power_mw,
        "usb_online": usb_online or ("CHARG" in status and "DIS" not in status),
        "temp_c": temp_c,
        "supplies": supply_names,
    }


def text_width(text, scale):
    return max(0, len(text) * 6 * scale - scale)


def format_status(status):
    """Shorten Linux power_supply status strings cleanly for 240px display."""
    mapping = {
        "DISCHARGING": "DISCHARGE",
        "NOT CHARGING": "NOT CHRG",
        "CHARGING": "CHARGING",
        "FULL": "FULL",
        "NO SENSOR": "NO SENSOR",
        "UNKNOWN": "UNKNOWN",
    }
    return mapping.get(status, status[:9])


class BatteryMonitorApp:
    """Renders dashboard and live sparkline views for battery telemetry."""

    def __init__(self, cfg: FBConfig):
        self.cfg = cfg
        self.canvas = Canvas(cfg)
        self.page = 0
        self.start_time = time.monotonic()
        self.volt_history = deque(maxlen=HISTORY_LEN)
        self.curr_history = deque(maxlen=HISTORY_LEN)
        self.min_volt = None
        self.max_volt = None
        self.session_mah = 0.0
        self._last_sample_ts = None

        # Pre-packed theme palette
        self.c_card = cfg.pack_color(17, 29, 43)
        self.c_card_alt = cfg.pack_color(23, 38, 56)
        self.c_border = cfg.pack_color(70, 108, 138)
        self.c_batt_border = cfg.pack_color(180, 210, 232)
        self.c_batt_bg = cfg.pack_color(12, 22, 32)
        self.c_white = cfg.pack_color(244, 248, 252)
        self.c_shadow = cfg.pack_color(10, 16, 24)
        self.c_muted = cfg.pack_color(152, 184, 208)
        self.c_gold = cfg.pack_color(255, 214, 102)
        self.c_green = cfg.pack_color(84, 224, 140)
        self.c_amber = cfg.pack_color(255, 180, 74)
        self.c_red = cfg.pack_color(242, 92, 96)
        self.c_cyan = cfg.pack_color(96, 216, 242)
        self.c_grid = cfg.pack_color(34, 54, 74)

    def record_sample(self, telemetry, now_mono=None):
        if now_mono is None:
            now_mono = time.monotonic()
        if telemetry["found"]:
            v = telemetry["volt"]
            self.volt_history.append(v)
            self.curr_history.append(telemetry["curr_ma"])
            self.min_volt = v if self.min_volt is None else min(self.min_volt, v)
            self.max_volt = v if self.max_volt is None else max(self.max_volt, v)
            if self._last_sample_ts is not None:
                dt = max(0.0, now_mono - self._last_sample_ts)
                self.session_mah += telemetry["curr_ma"] * (dt / 3600.0)
            self._last_sample_ts = now_mono

    def render_frame(self, telemetry, frame_idx=0, now_struct=None):
        """Render the active view into self.canvas and return it."""
        self.canvas.clear()
        if now_struct is None:
            now_struct = time.localtime()

        if self.page == 0:
            self._render_dashboard(telemetry, frame_idx, now_struct)
        else:
            self._render_graph(telemetry)

        return self.canvas

    def _render_dashboard(self, t, frame_idx, now):
        c = self.canvas
        blink = (frame_idx % 2 == 0)
        sep = ":" if blink else " "

        # Top Date, Source Badge & Clock Card
        c.draw_rounded_card(10, 8, 220, 52, self.c_card, self.c_border)
        date_str = time.strftime("%Y-%m-%d", now)
        c.draw_text(20, 14, date_str, 1, self.c_muted)

        badge_text = "USB" if t["usb_online"] else "BAT"
        badge_col = self.c_cyan if t["usb_online"] else self.c_amber
        c.draw_rounded_card(184, 12, 36, 13, self.c_card_alt, badge_col)
        bw = text_width(badge_text, 1)
        c.draw_text(184 + (36 - bw) // 2, 15, badge_text, 1, badge_col)

        time_str = f"{now.tm_hour:02d}{sep}{now.tm_min:02d}{sep}{now.tm_sec:02d}"
        tw = text_width(time_str, 3)
        c.draw_text((W - tw) // 2, 30, time_str, 3, self.c_white, self.c_shadow)

        # Animated Battery Gauge
        bx, by, gw, gh = 50, 68, 134, 42
        c.draw_rounded_card(bx - 3, by - 3, gw + 6, gh + 6, self.c_batt_bg, self.c_batt_border)
        c.fill_rect(bx + gw + 3, by + 11, 7, 20, self.c_batt_border)

        status = t["status"]
        cap = t["cap"]
        is_charging = ("CHARG" in status and "DIS" not in status and "NOT" not in status)

        if not t["found"]:
            disp_pct = 0
            bar_col = self.c_red
        elif is_charging:
            phase = (frame_idx % 4) * 10
            disp_pct = min(100, max(12, cap - 15 + phase) if cap < 96 else (86 + (frame_idx % 2) * 14))
            bar_col = self.c_green
        else:
            disp_pct = cap
            bar_col = self.c_green if cap > 40 else (self.c_amber if cap > 20 else self.c_red)

        inner_w = gw - 8
        fill_w = int(inner_w * (disp_pct / 100.0))
        if fill_w > 0:
            c.fill_rect(bx + 4, by + 4, fill_w, gh - 8, bar_col)

        pct_str = f"{cap}%" if t["found"] else "--%"
        pw = text_width(pct_str, 2)
        c.draw_text(bx + (gw - pw) // 2, by + 14, pct_str, 2, self.c_white, self.c_shadow)

        # Telemetry Data Card (rows cleanly fit inside x=20..220)
        c.draw_rounded_card(10, 118, 220, 96, self.c_card, self.c_border)

        stat_label = format_status(status)
        if not t["found"]:
            stat_col = self.c_red
        elif is_charging or status == "FULL":
            stat_col = self.c_green
        elif cap <= 20:
            stat_col = self.c_red
        else:
            stat_col = self.c_amber

        self._draw_kv_row(126, "STATE", stat_label, stat_col)
        self._draw_kv_row(148, "VOLT", f"{t['volt']:.3f} V", self.c_gold)

        curr = t["curr_ma"]
        if curr > 0.5:
            flow_str = f"+{curr:.0f}mA IN"
            flow_col = self.c_green
        elif curr < -0.5:
            flow_str = f"{curr:.0f}mA OUT"
            flow_col = self.c_amber
        else:
            flow_str = "0 mA"
            flow_col = self.c_cyan
        self._draw_kv_row(170, "FLOW", flow_str, flow_col)

        pwr_w = t["power_mw"] / 1000.0
        if t["temp_c"] is not None:
            pwr_str = f"{pwr_w:.2f}W {t['temp_c']:.0f}°C"
        else:
            pwr_str = f"{pwr_w:.2f} W"
        self._draw_kv_row(192, "POWER", pwr_str, self.c_cyan)

        hint = "< > GRAPH   BTN:EXIT"
        hw = text_width(hint, 1)
        c.draw_text((W - hw) // 2, 224, hint, 1, self.c_muted)

    def _draw_kv_row(self, y, key, val, val_col):
        c = self.canvas
        c.draw_text(20, y, key, 2, self.c_muted)
        vw = text_width(val, 2)
        vx = max(92, 220 - vw)
        c.draw_text(vx, y, val, 2, val_col)

    def _render_graph(self, t):
        c = self.canvas
        elapsed = int(time.monotonic() - self.start_time)
        mins, secs = divmod(elapsed, 60)

        c.draw_text(12, 10, "LIVE TELEMETRY", 2, self.c_white, self.c_shadow)
        dur = f"{mins:02d}:{secs:02d}"
        c.draw_text(228 - text_width(dur, 1), 13, dur, 1, self.c_muted)

        # Voltage sparkline card
        c.draw_rounded_card(10, 30, 220, 86, self.c_card, self.c_border)
        v_now = f"{t['volt']:.3f}V"
        c.draw_text(18, 36, "VOLT", 1, self.c_muted)
        c.draw_text(222 - text_width(v_now, 1), 36, v_now, 1, self.c_gold)

        self._draw_sparkline(18, 48, 204, 50, list(self.volt_history), self.c_gold,
                             min_span=0.10, zero_line=False)

        if self.min_volt is not None and self.max_volt is not None:
            mm = f"MIN {self.min_volt:.2f}V   MAX {self.max_volt:.2f}V"
        else:
            mm = "WAITING FOR SAMPLES"
        c.draw_text(18, 104, mm, 1, self.c_muted)

        # Current sparkline card
        c.draw_rounded_card(10, 122, 220, 74, self.c_card, self.c_border)
        c_now = f"{t['curr_ma']:+.0f}mA"
        c_col = self.c_green if t["curr_ma"] >= 0 else self.c_amber
        net_str = f"NET {self.session_mah:+.2f}mAh"
        c.draw_text(18, 128, net_str, 1, self.c_muted)
        c.draw_text(222 - text_width(c_now, 1), 128, c_now, 1, c_col)

        self._draw_sparkline(18, 140, 204, 48, list(self.curr_history), c_col,
                             min_span=50.0, zero_line=True)

        # Supplies strip
        sup = t["supply"][:18]
        usb_txt = "USB:ON" if t["usb_online"] else "USB:OFF"
        c.draw_text(12, 204, f"SYS:{sup}", 1, self.c_muted)
        c.draw_text(228 - text_width(usb_txt, 1), 204, usb_txt, 1,
                    self.c_cyan if t["usb_online"] else self.c_muted)

        hint = "< > MAIN    BTN:EXIT"
        hw = text_width(hint, 1)
        c.draw_text((W - hw) // 2, 224, hint, 1, self.c_muted)

    def _draw_sparkline(self, x, y, w, h, values, line_col, min_span=0.1, zero_line=False):
        c = self.canvas
        c.fill_rect(x, y, w, h, self.c_batt_bg)
        # Subtle mid gridline
        c.fill_rect(x, y + h // 2, w, 1, self.c_grid)

        if not values:
            return

        lo = min(values)
        hi = max(values)
        if zero_line:
            lo = min(lo, 0.0)
            hi = max(hi, 0.0)
        if hi - lo < min_span:
            mid = (hi + lo) / 2.0
            lo = mid - min_span / 2.0
            hi = mid + min_span / 2.0

        def map_y(val):
            norm = (val - lo) / (hi - lo)
            return int(y + h - 3 - norm * (h - 6))

        if zero_line and lo <= 0.0 <= hi:
            zy = map_y(0.0)
            c.fill_rect(x, zy, w, 1, self.c_border)

        if len(values) == 1:
            py = map_y(values[0])
            c.fill_rect(x + w - 4, py - 1, 3, 3, line_col)
            return

        step_x = (w - 4) / (HISTORY_LEN - 1)
        start_idx = HISTORY_LEN - len(values)
        pts = [
            (int(x + 2 + (start_idx + i) * step_x), map_y(val))
            for i, val in enumerate(values)
        ]
        for i in range(len(pts) - 1):
            c.draw_line(pts[i][0], pts[i][1], pts[i + 1][0], pts[i + 1][1], line_col)
            c.draw_line(pts[i][0], pts[i][1] + 1, pts[i + 1][0], pts[i + 1][1] + 1, line_col)


def open_input_devices():
    """Open non-blocking evdev devices and drain buffered events."""
    fds = []
    for dev in sorted(glob.glob("/dev/input/event*")):
        try:
            fd = os.open(dev, os.O_RDONLY | os.O_NONBLOCK)
            # Drain any pending key press from launcher
            while True:
                try:
                    data = os.read(fd, 512)
                    if not data:
                        break
                except BlockingIOError:
                    break
                except Exception:
                    break
            fds.append(fd)
        except Exception:
            pass
    return fds


def decode_key_action(code):
    """Map an EV_KEY keycode to ('left'|'right'|'exit'|None)."""
    if code in IGNORED_KEYS:
        return None
    if code in NAV_LEFT_CODES:
        return "left"
    if code in NAV_RIGHT_CODES:
        return "right"
    return "exit"


def poll_input(ev_fds):
    """Return ('left'|'right'|'exit'|None) for new key-down events."""
    ev_fmt = "@llHHi"
    ev_size = struct.calcsize(ev_fmt)
    for fd in ev_fds:
        try:
            data = os.read(fd, 512)
        except BlockingIOError:
            continue
        except Exception:
            continue

        for off in range(0, len(data) - ev_size + 1, ev_size):
            _, _, ev_type, code, val = struct.unpack_from(ev_fmt, data, off)
            if ev_type == EV_KEY and val == 1:
                action = decode_key_action(code)
                if action is not None:
                    return action
    return None


def set_tty_graphics(enabled):
    """Toggle /dev/tty0 graphics mode to suppress blinking text cursor."""
    try:
        tty_fd = os.open("/dev/tty0", os.O_RDWR)
        try:
            fcntl.ioctl(tty_fd, KDSETMODE, KD_GRAPHICS if enabled else KD_TEXT)
        finally:
            os.close(tty_fd)
    except Exception:
        pass


def run_framebuffer():
    fb = open("/dev/fb0", "r+b", buffering=0)
    cfg = FBConfig.detect(fb.fileno())
    app = BatteryMonitorApp(cfg)
    ev_fds = open_input_devices()
    set_tty_graphics(True)

    fb_offset = cfg.yoffset * cfg.stride
    frame_idx = 0
    last_draw = 0.0
    last_nav = 0.0
    start = time.monotonic()

    try:
        while True:
            now_mono = time.monotonic()
            # Ignore bounce during the first 250ms after launch
            action = poll_input(ev_fds)
            if now_mono - start > 0.25:
                if action == "exit":
                    break
                elif action in ("left", "right") and (now_mono - last_nav) > 0.20:
                    app.page = 1 - app.page
                    last_nav = now_mono
                    last_draw = 0.0

            if now_mono - last_draw >= 0.5:
                telemetry = read_power()
                app.record_sample(telemetry, now_mono=now_mono)
                canvas = app.render_frame(telemetry, frame_idx=frame_idx)
                fb.seek(fb_offset)
                fb.write(canvas.buf)
                frame_idx += 1
                last_draw = now_mono

            time.sleep(0.05)
    finally:
        set_tty_graphics(False)
        fb.close()
        for fd in ev_fds:
            try:
                os.close(fd)
            except Exception:
                pass


def main():
    if len(sys.argv) >= 3 and sys.argv[1] == "--preview":
        out_path = sys.argv[2]
        page = int(sys.argv[3]) if len(sys.argv) >= 4 else 0
        cfg = FBConfig(bpp=32)
        app = BatteryMonitorApp(cfg)
        app.page = page
        sample = {
            "found": True,
            "supply": "axp20x-battery",
            "volt": 3.874,
            "cap": 72,
            "status": "DISCHARGING",
            "curr_ma": -315.0,
            "power_mw": 3.874 * 315.0,
            "usb_online": False,
            "temp_c": 34.2,
            "supplies": ["axp20x-battery", "axp20x-usb"],
        }
        for v_delta, c_delta in [(-0.02, -40), (-0.01, -20), (0.01, 10), (0.0, 0)]:
            s = dict(sample)
            s["volt"] = sample["volt"] + v_delta
            s["curr_ma"] = sample["curr_ma"] + c_delta
            app.record_sample(s)
        canvas = app.render_frame(sample, frame_idx=0)
        with open(out_path, "wb") as f:
            f.write(canvas.to_png_bytes())
        print(f"Wrote preview to {out_path}")
        return

    run_framebuffer()


if __name__ == "__main__":
    main()
