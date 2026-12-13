"""Generate ZenGin bitmap fonts from Noto Sans Bold with Pillow.

Usage: python fonts/generate.py /path/to/NotoSans-Bold.ttf
"""

from math import ceil
from pathlib import Path
from struct import pack
import sys

from PIL import Image, ImageDraw, ImageFont


def generate(font_path, line_height):
    name = f"G2NRI_DIALOG{line_height}"
    # ZenGin indexes the atlas by the original single-byte character.
    characters = [
        bytes([code]).decode("cp1251", errors="replace") if code >= 32 and code != 127 else ""
        for code in range(256)
    ]
    for pixel_size in range(line_height, 0, -1):
        font = ImageFont.truetype(font_path, pixel_size)
        bounds = [font.getbbox(char, anchor="ls") for char in characters]
        top = min(box[1] for box in bounds)
        bottom = max(box[3] for box in bounds)
        if bottom - top <= line_height - 2:
            break

    width, height = (1024, 512) if line_height >= 41 else (512, 256 if line_height == 20 else 512)
    alpha = Image.new("L", (width, height))
    draw = ImageDraw.Draw(alpha)
    widths = []
    upper, lower = [], []
    x = y = 1
    for char, (left, _, right, _) in zip(characters, bounds):
        if not char:
            widths.append(0)
            upper.append((0., 0.))
            lower.append((0., 0.))
            continue
        glyph_width = max(right, ceil(font.getlength(char))) - min(left, 0)
        if x + glyph_width + 1 > width:
            x = 1
            y += line_height + 2
        if y + line_height + 1 > height:
            raise ValueError(f"{name} exceeds its texture dimensions")
        draw.text((x - min(left, 0), y + 1 - top), char, 255, font=font, anchor="ls")
        widths.append(glyph_width)
        upper.append((x / width, y / height))
        lower.append(((x + glyph_width) / width, (y + line_height) / height))
        x += glyph_width + 2

    directory = Path(__file__).resolve().parent
    metrics = f"1\n{name}.TGA\n".encode("ascii")
    metrics += pack("<II", line_height, 256) + bytes(widths)
    metrics += b"".join(pack("<ff", *uv) for uv in upper + lower)
    (directory / f"{name}.FNT").write_bytes(metrics)
    rgba = Image.new("RGBA", alpha.size, (255, 255, 255, 0))
    rgba.putalpha(alpha)
    header = pack("<4s8I", b"ZTEX", 0, 0, width, height, 1, width, height, 0xFFFFFFFF)
    (directory / f"{name}-C.TEX").write_bytes(header + rgba.tobytes())


if __name__ == "__main__":
    for line_height in (20, 24, 28, 34, 41, 47):
        generate(sys.argv[1], line_height)
