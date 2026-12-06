#!/usr/bin/env python3
"""Fit the fight backgrounds and audio to the Genesis ROM."""

import struct
import zlib
from collections import Counter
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
# The fight reserves 1130 sprite tiles and 33 HUD tiles below the font.
STAGE_TILE_LIMIT = 261
GUILE_PALETTE = [
    (0, 0, 0), (36, 36, 36), (72, 72, 72), (108, 108, 108),
    (144, 144, 144), (180, 180, 180), (216, 216, 216), (252, 252, 252),
    (0, 36, 108), (0, 72, 144), (0, 108, 180), (36, 144, 216),
    (108, 72, 36), (180, 144, 72), (216, 180, 144), (252, 252, 144),
]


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


def tile_pixels(indices):
    pixels = bytes(indices)
    return [
        b"".join(pixels[(y + row) * CROP_W + x:(y + row) * CROP_W + x + 8]
                 for row in range(8))
        for y in range(0, CROP_H, 8) for x in range(0, CROP_W, 8)
    ]


def tile_flips(tile):
    rows = [tile[y:y + 8] for y in range(0, 64, 8)]
    mirrored = [row[::-1] for row in rows]
    return tile, b"".join(mirrored), b"".join(reversed(rows)), b"".join(reversed(mirrored))


def reduce_guile_tiles(indices):
    tiles = tile_pixels(indices)
    weights = Counter()
    for position, tile in enumerate(tiles):
        y, x = divmod(position, CROP_W // 8)
        # Spend more of the tile budget on the foreground crew, crates and ground lettering.
        if 21 <= x < 43 and y >= 24:
            weight = 6
        elif y >= 15 and (x < 9 or x >= 54):
            weight = 3
        else:
            weight = 2 if 12 <= x < 52 and 9 <= y < 27 else 1
        weights[tile] += weight

    # Set one bit per channel level so XOR popcount sums pixel color differences.
    # Count green twice to give brightness changes more weight.
    swatches = [
        bytes((1 << (channel // 36)) - 1 for channel in (red, green, green, blue))
        for red, green, blue in GUILE_PALETTE
    ]

    def encode(tile):
        return int.from_bytes(b"".join(swatches[color] for color in tile), "little")

    candidates = list(weights)
    encoded = [encode(tile) for tile in candidates]
    priorities = [weights[tile] ** 0.6 for tile in candidates]
    unmatched = 64 * 4 * 7 + 1
    errors = [unmatched] * len(candidates)
    matches = [(0, 0, b"")] * len(candidates)
    representatives = []

    def match_tile(group, tile):
        for orientation, variant in enumerate(tile_flips(tile)):
            pattern = encode(variant)
            for index, image in enumerate(encoded):
                distance = (pattern ^ image).bit_count()
                if distance < errors[index]:
                    errors[index] = distance
                    matches[index] = (group, orientation, variant)

    # Add a representative where the current dictionary loses the most detail.
    for group in range(STAGE_TILE_LIMIT):
        index = max(range(len(candidates)), key=lambda i: errors[i] * priorities[i])
        if errors[index] == 0:
            break
        representatives.append(candidates[index])
        match_tile(group, candidates[index])

    # Replace each representative with the best actual tile from its matched group.
    clusters = [Counter() for _ in representatives]
    for tile, (group, orientation, _) in zip(candidates, matches):
        clusters[group][tile_flips(tile)[orientation]] += weights[tile]
    errors[:] = [unmatched] * len(candidates)
    for group, cluster in enumerate(clusters):
        features = {tile: encode(tile) for tile in cluster}
        representative = min(cluster, key=lambda tile: sum(
            (features[tile] ^ features[other]).bit_count() * count
            for other, count in cluster.items()
        ))
        match_tile(group, representative)

    mapping = {tile: match[2] for tile, match in zip(candidates, matches)}
    result = bytearray(CROP_W * CROP_H)
    for position, tile in enumerate(tiles):
        y, x = divmod(position, CROP_W // 8)
        pattern = mapping[tile]
        for row in range(8):
            offset = (8 * y + row) * CROP_W + 8 * x
            result[offset:offset + 8] = pattern[row * 8:row * 8 + 8]
    return result


def pack_image(symbol, source, crop_x, crop_y, scaled_size=None):
    width, height, pixels = load_pixels(source)
    scaled_w, scaled_h = scaled_size or (width, height)
    if crop_x + CROP_W > scaled_w or crop_y + CROP_H > scaled_h:
        raise SystemExit(f"{source.name} crop does not fit")

    samples = [
        pixels[y * height // scaled_h][x * width // scaled_w]
        for y in range(crop_y, crop_y + CROP_H)
        for x in range(crop_x, crop_x + CROP_W)
    ]
    if symbol == "stage_guile":
        palette = GUILE_PALETTE
        colors = {color: nearest(color, palette) for color in set(samples)}
        indices = reduce_guile_tiles([colors[color] for color in samples])
    else:
        indices, palette, _ = quantize(samples)
        if symbol == "stage_bg2":
            # Preserve distinct night-scene colors when ResComp converts each RGB channel to 3 bits.
            palette = [tuple(round(channel / 36) * 36 for channel in color) for color in palette]

    # ResComp reuses H/V-flipped copies of the same tile for an IMAGE resource.
    tile_count = len({min(tile_flips(tile)) for tile in set(tile_pixels(indices))})
    if tile_count > STAGE_TILE_LIMIT:
        raise SystemExit(f"{symbol} uses {tile_count} background tiles, limit is {STAGE_TILE_LIMIT}")
    out = OUT_PNG.parent / f"{symbol}.png"
    out.parent.mkdir(parents=True, exist_ok=True)
    write_indexed(out, CROP_W, CROP_H, indices, palette)
    print(f"{symbol}: {tile_count} of {STAGE_TILE_LIMIT} background tiles")
    return f'IMAGE {symbol} "gfx/{symbol}.png" NONE\n'


def pack():
    backgrounds = ROOT / "data" / "backgrounds"
    images = [
        pack_image("stage", SOURCE, CROP_X, CROP_Y),
        # Leave room for the HUD above the moon and line up the floor with row 204.
        pack_image("stage_bg2", backgrounds / "Background2" / "000_00.png", 0, 4, (512, 264)),
        pack_image("stage_guile", backgrounds / "GuileHD" / "000_00.png", 0, 0, (512, 224)),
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
        'WAV tatsu "../../data/chars/CharTemplate/710.wav" PCM4\n'
        'WAV tpl_shoryu "../../data/chars/CharTemplate/720.wav" PCM4\n'
        'WAV round1 "../../data/sounds/round1.wav" PCM4\n'
        'WAV round2 "../../data/sounds/round2.wav" PCM4\n'
        'WAV round3 "../../data/sounds/round3.wav" PCM4\n'
        'WAV fight "../../data/sounds/fight.wav" PCM4\n'
        'WAV ko "../../data/sounds/ko.wav" PCM4\n'
        'WAV perfect "../../data/sounds/perfect.wav" PCM4\n'
    )


if __name__ == "__main__":
    pack()
