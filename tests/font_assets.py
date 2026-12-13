"""Verify the packaged ZenGin font metrics, alpha and CP1251 glyph order."""
from pathlib import Path
from struct import unpack_from

fonts = Path(__file__).resolve().parents[1] / "fonts"
caps = {20: 10, 24: 13, 28: 15, 34: 19, 41: 23, 47: 27}
for size, cap in caps.items():
    name = f"G2NRI_DIALOG{size}"
    version, texture_name, metrics = (fonts / f"{name}.FNT").read_bytes().split(bytes([10]), 2)
    assert version == b"1" and texture_name == f"{name}.TGA".encode()
    assert unpack_from("<II", metrics) == (size, 256)
    assert len(metrics) == 8 + 256 * 17
    texture = (fonts / f"{name}-C.TEX").read_bytes()
    magic, version, format_id, width, height, mips, ref_w, ref_h, _ = unpack_from("<4s8I", texture)
    assert (magic, version, format_id, mips) == (b"ZTEX", 0, 0, 1)
    assert (width, height) == (ref_w, ref_h)
    assert len(texture) == 36 + width * height * 4
    assert metrics[8 + ord(" ")] > 0
    glyphs = set()
    for char in "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyzАБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯабвгдеёжзийклмнопрстуфхцчшщъыьэюя":
        code = char.encode("cp1251")[0]
        u0, v0 = unpack_from("<ff", metrics, 264 + code * 8)
        u1, v1 = unpack_from("<ff", metrics, 2312 + code * 8)
        x0, x1, y0, y1 = round(u0 * width), round(u1 * width), round(v0 * height), round(v1 * height)
        assert 0 <= x0 < x1 <= width and 0 <= y0 < y1 <= height
        assert x1 - x0 == metrics[8 + code] and y1 - y0 == size
        mask = b"".join(texture[39 + (y * width + x0) * 4:39 + (y * width + x1) * 4:4] for y in range(y0, y1))
        assert max(mask) > 127, (name, char)
        assert not any(mask[:x1 - x0]) and not any(mask[-(x1 - x0):]), (name, char)
        if char == "Н":
            row_width = x1 - x0
            ink = [row for row in range(size)
                   if max(mask[row * row_width:(row + 1) * row_width]) > 127]
            assert ink[-1] - ink[0] + 1 == cap, (name, ink)
        if char in "ЕЁеё":
            glyphs.add(mask)
    assert len(glyphs) == 4
