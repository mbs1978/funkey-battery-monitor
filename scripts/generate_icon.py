#!/usr/bin/env python3
"""Generate a crisp 32x32 RGBA PNG icon for the FunKey S Battery Monitor OPK."""

import os
import struct
import zlib


def make_png(width: int, height: int, pixels: list[tuple[int, int, int, int]]) -> bytes:
    """Encode an RGBA pixel list into a valid PNG byte stream."""
    raw = bytearray()
    for y in range(height):
        raw.append(0)  # filter type 0 (None)
        row_start = y * width
        for x in range(width):
            raw.extend(pixels[row_start + x])

    def chunk(tag: bytes, data: bytes) -> bytes:
        crc = zlib.crc32(tag + data) & 0xFFFFFFFF
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", crc)

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    idat = zlib.compress(bytes(raw), 9)
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", idat) + chunk(b"IEND", b"")


def render_icon(size: int = 32) -> list[tuple[int, int, int, int]]:
    """Render a 32x32 rounded badge icon with a high-contrast battery glyph."""
    px: list[tuple[int, int, int, int]] = [(0, 0, 0, 0)] * (size * size)
    cx = (size - 1) / 2.0
    cy = (size - 1) / 2.0

    for y in range(size):
        for x in range(size):
            # Rounded-square badge (Chebyshev + Manhattan corner chamfer)
            dx, dy = abs(x - cx), abs(y - cy)
            in_badge = dx <= 14.5 and dy <= 14.5 and (dx + dy <= 25.0)
            if in_badge:
                is_edge = dx >= 13.5 or dy >= 13.5 or (dx + dy >= 24.0)
                if is_edge:
                    px[y * size + x] = (96, 134, 170, 255)
                else:
                    # Subtle top-to-bottom slate gradient
                    shade = int(y * 0.6)
                    px[y * size + x] = (max(24, 48 - shade), max(40, 68 - shade), max(60, 94 - shade), 255)

            # Battery positive terminal nub
            if 12 <= x <= 19 and 4 <= y <= 6:
                px[y * size + x] = (232, 241, 248, 255)

            # Battery outer shell & inner dark well
            if 8 <= x <= 23 and 7 <= y <= 27:
                is_corner = (x in (8, 23)) and (y in (7, 27))
                if not is_corner:
                    if x in (8, 9, 22, 23) or y in (7, 8, 26, 27):
                        px[y * size + x] = (232, 241, 248, 255)
                    else:
                        px[y * size + x] = (20, 30, 42, 255)

            # Three charge bars inside
            if 11 <= x <= 20:
                if 21 <= y <= 24:
                    px[y * size + x] = (74, 214, 128, 255)
                elif 16 <= y <= 19:
                    px[y * size + x] = (108, 232, 152, 255)
                elif 11 <= y <= 14:
                    px[y * size + x] = (152, 246, 184, 255)

    return px


def main() -> None:
    out_path = os.path.join(
        os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
        "src",
        "opk",
        "icon.png",
    )
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    png_bytes = make_png(32, 32, render_icon(32))
    with open(out_path, "wb") as f:
        f.write(png_bytes)
    print(f"Generated {out_path} ({len(png_bytes)} bytes)")


if __name__ == "__main__":
    main()
