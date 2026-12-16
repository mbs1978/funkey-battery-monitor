"""Unit tests for FunKey S Battery Monitor GUI, telemetry parser, and icon generator."""

import os
import struct
import sys
import tempfile
import time
import unittest

ROOT_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT_DIR, "src", "opk"))
sys.path.insert(0, os.path.join(ROOT_DIR, "scripts"))

import generate_icon  # noqa: E402
import gui  # noqa: E402


class TestIconGenerator(unittest.TestCase):
    def test_generates_valid_32x32_rgba_png(self):
        png = generate_icon.make_png(32, 32, generate_icon.render_icon(32))
        self.assertTrue(png.startswith(b"\x89PNG\r\n\x1a\n"))
        width, height, bit_depth, color_type = struct.unpack(">IIBB", png[16:26])
        self.assertEqual((width, height, bit_depth, color_type), (32, 32, 8, 6))


class TestFBConfigAndFont(unittest.TestCase):
    def test_pack_color_16bpp_and_32bpp(self):
        cfg16 = gui.FBConfig(bpp=16)
        self.assertEqual(cfg16.bpp_bytes, 2)
        self.assertEqual(cfg16.stride, 480)
        # Pure red in RGB565 -> 0xF800 little-endian
        self.assertEqual(cfg16.pack_color(255, 0, 0), struct.pack("<H", 0xF800))

        cfg32_bgra = gui.FBConfig(bpp=32, r_off=16, g_off=8, b_off=0)
        self.assertEqual(cfg32_bgra.pack_color(10, 20, 30), struct.pack("<BBBB", 30, 20, 10, 255))

        cfg32_rgba = gui.FBConfig(bpp=32, r_off=0, g_off=8, b_off=16)
        self.assertEqual(cfg32_rgba.pack_color(10, 20, 30), struct.pack("<BBBB", 10, 20, 30, 255))

    def test_font_covers_all_ui_characters(self):
        required = set("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:.,-+%/<>()[]=! ?_°hm")
        missing = required - set(gui.FONT.keys())
        self.assertEqual(missing, set())

    def test_funkey_and_arrow_key_decoding(self):
        for code in (gui.KEY_LEFT, gui.KEY_UP, gui.KEY_L, gui.KEY_U, gui.KEY_M):
            self.assertEqual(gui.decode_key_action(code), "left")
        for code in (gui.KEY_RIGHT, gui.KEY_DOWN, gui.KEY_R, gui.KEY_D, gui.KEY_N):
            self.assertEqual(gui.decode_key_action(code), "right")
        for code in (gui.KEY_POWER, gui.KEY_K):
            self.assertIsNone(gui.decode_key_action(code))
        for code in (30, 48, 31, 16):  # A, B, Start, Menu
            self.assertEqual(gui.decode_key_action(code), "exit")


class TestReadPower(unittest.TestCase):
    def _write_file(self, directory, name, content):
        with open(os.path.join(directory, name), "w") as f:
            f.write(str(content))

    def test_no_sensors(self):
        with tempfile.TemporaryDirectory() as tmp:
            t = gui.read_power(power_supply_dir=tmp, thermal_dir=tmp)
            self.assertFalse(t["found"])
            self.assertEqual(t["status"], "NO SENSOR")
            self.assertEqual(t["volt"], 0.0)

    def test_axp209_discharging_unsigned_current(self):
        with tempfile.TemporaryDirectory() as tmp:
            bat = os.path.join(tmp, "axp20x-battery")
            usb = os.path.join(tmp, "axp20x-usb")
            os.makedirs(bat)
            os.makedirs(usb)

            self._write_file(bat, "type", "Battery\n")
            self._write_file(bat, "voltage_now", "3850000\n")
            self._write_file(bat, "current_now", "310000\n")  # unsigned magnitude
            self._write_file(bat, "capacity", "65\n")
            self._write_file(bat, "status", "Discharging\n")
            self._write_file(bat, "temp", "345\n")
            self._write_file(usb, "type", "USB\n")
            self._write_file(usb, "online", "0\n")

            t = gui.read_power(power_supply_dir=tmp, thermal_dir=tmp)
            self.assertTrue(t["found"])
            self.assertEqual(t["supply"], "axp20x-battery")
            self.assertAlmostEqual(t["volt"], 3.85, places=3)
            self.assertEqual(t["cap"], 65)
            self.assertEqual(t["status"], "DISCHARGING")
            self.assertAlmostEqual(t["curr_ma"], -310.0, places=1)
            self.assertFalse(t["usb_online"])
            self.assertAlmostEqual(t["temp_c"], 34.5, places=1)

    def test_charging_with_voltage_fallback_capacity(self):
        with tempfile.TemporaryDirectory() as tmp:
            bat = os.path.join(tmp, "axp20x-battery")
            usb = os.path.join(tmp, "axp20x-usb")
            os.makedirs(bat)
            os.makedirs(usb)

            self._write_file(bat, "type", "Battery\n")
            self._write_file(bat, "voltage_now", "4150000\n")
            self._write_file(bat, "current_now", "500000\n")
            self._write_file(bat, "status", "Charging\n")
            self._write_file(usb, "type", "USB\n")
            self._write_file(usb, "online", "1\n")

            t = gui.read_power(power_supply_dir=tmp, thermal_dir=tmp)
            self.assertTrue(t["found"])
            self.assertEqual(t["cap"], 100)
            self.assertAlmostEqual(t["curr_ma"], 500.0, places=1)
            self.assertTrue(t["usb_online"])


class TestAppRenderingAndIntegration(unittest.TestCase):
    def test_renders_both_pages_in_16bpp_and_32bpp(self):
        fixed_time = time.strptime("2026-12-15 20:48:30", "%Y-%m-%d %H:%M:%S")
        sample = {
            "found": True,
            "supply": "axp20x-battery",
            "volt": 3.912,
            "cap": 75,
            "status": "CHARGING",
            "curr_ma": 450.0,
            "power_mw": 3.912 * 450.0,
            "usb_online": True,
            "temp_c": 35.0,
            "supplies": ["axp20x-battery", "axp20x-usb"],
        }
        for bpp in (16, 32):
            cfg = gui.FBConfig(bpp=bpp, stride=(240 * (2 if bpp == 16 else 4) + 16))
            app = gui.BatteryMonitorApp(cfg)
            app.record_sample(sample, now_mono=10.0)
            app.record_sample(sample, now_mono=19.0)  # 9s at 450 mA = +1.125 mAh
            self.assertAlmostEqual(app.session_mah, 1.125, places=3)

            for page in (0, 1):
                app.page = page
                canvas = app.render_frame(sample, frame_idx=1, now_struct=fixed_time)
                png = canvas.to_png_bytes()
                self.assertTrue(png.startswith(b"\x89PNG\r\n\x1a\n"))
                w, h = struct.unpack(">II", png[16:24])
                self.assertEqual((w, h), (240, 240))


if __name__ == "__main__":
    unittest.main()
