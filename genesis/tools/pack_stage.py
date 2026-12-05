#!/usr/bin/env python3
"""Crop Background1 into a 16-color Genesis image and declare the fight samples."""

import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "data" / "backgrounds" / "Background1" / "000_00.png"
OUT_PNG = ROOT / "genesis" / "res" / "gfx" / "stage.png"
OUT_RES = ROOT / "genesis" / "res" / "stage.res"
# 512 pixels is one 64-tile plane. The crop keeps the old 320-pixel view in the middle.
CROP_X = 144
CROP_Y = 36
CROP_W = 512
CROP_H = 224


def paeth(a, b, c):
    estimate = a + b - c
    da, db, dc = abs(estimate - a), abs(estimate - b), abs(estimate - c)
    if da <= db and da <= dc:
        return a
    if db <= dc:
        return b
    return c


def load_indexed(path):
    data = Path(path).read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise SystemExit(f"{path} is not a PNG")
    pos = 8
    width = height = bit_depth = color_type = None
    palette = b""
    idat = b""
    while pos < len(data):
        length = struct.unpack(">I", data[pos:pos + 4])[0]
        tag = data[pos + 4:pos + 8]
        chunk = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if tag == b"IHDR":
            width, height, bit_depth, color_type = struct.unpack(">IIBB", chunk[:10])
        elif tag == b"PLTE":
            palette = chunk
        elif tag == b"IDAT":
            idat += chunk
        elif tag == b"IEND":
            break
    if color_type != 3 or bit_depth != 8:
        raise SystemExit(f"{path} must be an 8-bit indexed PNG")
    raw = zlib.decompress(idat)
    rows = []
    index = 0
    previous = bytearray(width)
    for _y in range(height):
        filt = raw[index]
        index += 1
        row = bytearray(raw[index:index + width])
        index += width
        if filt == 1:
            for x in range(width):
                row[x] = (row[x] + (row[x - 1] if x else 0)) & 255
        elif filt == 2:
            for x in range(width):
                row[x] = (row[x] + previous[x]) & 255
        elif filt == 3:
            for x in range(width):
                left = row[x - 1] if x else 0
                row[x] = (row[x] + ((left + previous[x]) // 2)) & 255
        elif filt == 4:
            for x in range(width):
                left = row[x - 1] if x else 0
                up_left = previous[x - 1] if x else 0
                row[x] = (row[x] + paeth(left, previous[x], up_left)) & 255
        elif filt != 0:
            raise SystemExit(f"unsupported PNG filter {filt}")
        rows.append(row)
        previous = row
    colors = [tuple(palette[i:i + 3]) for i in range(0, len(palette), 3)]
    return width, height, rows, colors


def write_indexed(path, width, height, indices, palette):
    raw = bytearray()
    for y in range(height):
        raw.append(0)
        raw.extend(indices[y * width:(y + 1) * width])

    def chunk(tag, payload):
        return struct.pack(">I", len(payload)) + tag + payload + struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF)

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 3, 0, 0, 0)
    plte = b"".join(bytes(color) for color in palette)
    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", ihdr)
    png += chunk(b"PLTE", plte)
    png += chunk(b"IDAT", zlib.compress(bytes(raw), 9))
    png += chunk(b"IEND", b"")
    path.write_bytes(png)


def nearest(color, palette):
    best = 0
    best_distance = 1 << 30
    for index, entry in enumerate(palette):
        distance = (color[0] - entry[0]) ** 2 + (color[1] - entry[1]) ** 2 + (color[2] - entry[2]) ** 2
        if distance < best_distance:
            best = index
            best_distance = distance
    return best


def load_pixels(path):
    """RGB triples for 8-bit indexed, 4-bit indexed, or 8-bit RGB."""
    data = Path(path).read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise SystemExit(f"{path} is not a PNG")
    pos = 8
    width = height = bit_depth = color_type = None
    palette = []
    idat = b""
    while pos < len(data):
        length = struct.unpack(">I", data[pos:pos + 4])[0]
        tag = data[pos + 4:pos + 8]
        chunk = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if tag == b"IHDR":
            width, height, bit_depth, color_type = struct.unpack(">IIBB", chunk[:10])
        elif tag == b"PLTE":
            palette = [tuple(chunk[i:i + 3]) for i in range(0, len(chunk), 3)]
        elif tag == b"IDAT":
            idat += chunk
        elif tag == b"IEND":
            break
    raw = zlib.decompress(idat)
    if color_type == 3:
        channels = 1
        stride = (width * bit_depth + 7) // 8
    elif color_type == 2 and bit_depth == 8:
        channels = 3
        stride = width * 3
    else:
        raise SystemExit(f"{path} is an unsupported PNG")
    rows = []
    index = 0
    previous = bytearray(stride)
    for _y in range(height):
        filt = raw[index]
        index += 1
        row = bytearray(raw[index:index + stride])
        index += stride
        if filt == 1:
            for x in range(stride):
                left = row[x - channels] if x >= channels else 0
                row[x] = (row[x] + left) & 255
        elif filt == 2:
            for x in range(stride):
                row[x] = (row[x] + previous[x]) & 255
        elif filt == 3:
            for x in range(stride):
                left = row[x - channels] if x >= channels else 0
                row[x] = (row[x] + ((left + previous[x]) // 2)) & 255
        elif filt == 4:
            for x in range(stride):
                left = row[x - channels] if x >= channels else 0
                up_left = previous[x - channels] if x >= channels else 0
                row[x] = (row[x] + paeth(left, previous[x], up_left)) & 255
        elif filt != 0:
            raise SystemExit(f"unsupported PNG filter {filt}")
        rows.append(row)
        previous = row
    pixels = []
    for row in rows:
        line = []
        if color_type == 2:
            for x in range(width):
                line.append(tuple(row[x * 3:x * 3 + 3]))
        elif bit_depth == 8:
            for x in range(width):
                line.append(palette[row[x]])
        else:
            for x in range(width):
                byte = row[x // 2]
                idx = (byte >> 4) if x % 2 == 0 else (byte & 15)
                line.append(palette[idx])
        pixels.append(line)
    return width, height, pixels


def quantize(samples):
    counts = {}
    for color in samples:
        counts[color] = counts.get(color, 0) + 1
    palette = sorted(counts, key=counts.get, reverse=True)[:16]
    while len(palette) < 16:
        palette.append((0, 0, 0))
    indices = [nearest(color, palette) for color in samples]
    return indices, palette, len(counts)


def pack_image(symbol, source, crop_x, crop_y, block):
    """block 1 keeps every pixel. A larger block paints that square in one color."""
    width, height, pixels = load_pixels(source)
    if crop_x + CROP_W > width or crop_y + CROP_H > height:
        raise SystemExit(f"{source.name} crop does not fit")
    samples = []
    if block == 1:
        for y in range(crop_y, crop_y + CROP_H):
            for x in range(crop_x, crop_x + CROP_W):
                samples.append(pixels[y][x])
    else:
        small_w = CROP_W // block
        small_h = CROP_H // block
        small = []
        for y in range(small_h):
            for x in range(small_w):
                acc = [0, 0, 0]
                count = block * block
                for by in range(block):
                    sy = crop_y + y * block + by
                    for bx in range(block):
                        color = pixels[sy][crop_x + x * block + bx]
                        acc[0] += color[0]
                        acc[1] += color[1]
                        acc[2] += color[2]
                small.append((acc[0] // count, acc[1] // count, acc[2] // count))
        indices, palette, source_colors = quantize(small)
        samples = []
        for y in range(CROP_H):
            sy = y // block
            for x in range(CROP_W):
                sx = x // block
                samples.append(palette[indices[sy * small_w + sx]])
    indices, palette, source_colors = quantize(samples)
    out = OUT_PNG.parent / f"{symbol}.png"
    out.parent.mkdir(parents=True, exist_ok=True)
    write_indexed(out, CROP_W, CROP_H, indices, palette)
    tiles = set()
    for ty in range(CROP_H // 8):
        for tx in range(CROP_W // 8):
            blob = []
            for y in range(8):
                for x in range(8):
                    blob.append(indices[(ty * 8 + y) * CROP_W + tx * 8 + x])
            tiles.add(bytes(blob))
    print(f"{symbol}: crop {crop_x},{crop_y} block {block}, {min(source_colors, 16)} colors from {source_colors}, {len(tiles)} tiles")
    return f'IMAGE {symbol} "gfx/{symbol}.png" NONE\n'


def pack():
    # Background1 stays on the crop already in the ROM. The floor row is height - 20.
    images = [
        pack_image("stage", SOURCE, CROP_X, CROP_Y, 1),
        pack_image("stage_bg2", ROOT / "data" / "backgrounds" / "Background2" / "000_00.png", 64, 136, 1),
        # The photo has no repeated tiles. 4x4 blocks keep it inside the 261-tile budget.
        pack_image("stage_guile", ROOT / "data" / "backgrounds" / "GuileHD" / "000_00.png", 93, 36, 4),
    ]
    OUT_RES.write_text(
        "".join(images)
        + 'WAV punch "../../data/sounds/attacklvl1.wav" PCM4\n'
        'WAV attack2 "../../data/sounds/attacklvl2.wav" PCM4\n'
        'WAV attack3 "../../data/sounds/attacklvl3.wav" PCM4\n'
        'WAV hit1 "../../data/sounds/hitlvl1.wav" PCM4\n'
        'WAV hit2 "../../data/sounds/hitlvl2.wav" PCM4\n'
        'WAV hit3 "../../data/sounds/hitlvl3.wav" PCM4\n'
        'WAV hadou "../../data/chars/RyuSSF2T/700.wav" PCM4\n'
        'WAV shoryu "../../data/chars/RyuSSF2T/720.wav" PCM4\n'
        'WAV round1 "../../data/sounds/round1.wav" PCM4\n'
        'WAV round2 "../../data/sounds/round2.wav" PCM4\n'
        'WAV round3 "../../data/sounds/round3.wav" PCM4\n'
        'WAV fight "../../data/sounds/fight.wav" PCM4\n'
        'WAV ko "../../data/sounds/ko.wav" PCM4\n'
        'WAV perfect "../../data/sounds/perfect.wav" PCM4\n'
    )


if __name__ == "__main__":
    pack()
