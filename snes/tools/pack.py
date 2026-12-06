#!/usr/bin/env python3
"""Convert the checked-in console art and PCM samples to SNES ROM data."""

import os
import re
import shlex
import struct
import subprocess
import wave
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

PLATFORM = Path(__file__).resolve().parents[1]
GENESIS = PLATFORM.parent / "genesis" / "res"
OUT = Path(os.environ["SNES_BUILD_DIR"])
CATALOG_RES = OUT / "catalog" / "genesis" / "res"
TILE_BYTES = 32


def tile_data(image):
    """Encode eight rows of four SNES bitplanes."""
    pixels = list(image.getdata())
    planes = [bytearray() for _ in range(2)]
    for row in range(8):
        for bit in range(4):
            value = sum(((pixels[row * 8 + x] >> bit) & 1) << (7 - x) for x in range(8))
            planes[bit // 2].append(value)
    return planes[0] + planes[1]


def palette_data(colors):
    return b"".join(struct.pack("<H", (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10))
                    for r, g, b in colors)


def indexed_palette(image):
    colors = image.getpalette()[:48]
    return palette_data(list(zip(colors[0::3], colors[1::3], colors[2::3])))


class Resources:
    def __init__(self):
        self.data = bytearray()
        self.asm = ['.include "hdr.asm"']
        self.declarations = {}
        self.blobs = {}

    def blob(self, name, data, c_type="u8"):
        key = (c_type, bytes(data))
        if key in self.blobs:
            return self.blobs[key]
        if not data or len(data) > 0x8000:
            raise ValueError(f"{name} does not fit a LoROM bank")
        self.asm.extend((f'.section "{name}" superfree', f"{name}:",
                         f'.incbin "graphics.bin" skip {len(self.data)} read {len(data)}', ".ends"))
        self.data.extend(data)
        self.declarations[name] = c_type
        self.blobs[key] = name
        return name

    def finish(self):
        (OUT / "graphics.bin").write_bytes(self.data)
        (OUT / "graphics.asm").write_text("\n".join(self.asm) + "\n")

    def source(self, name, includes, lines):
        references = set(re.findall(r"\b\w+\b", "\n".join(lines)))
        declarations = [f"extern const {kind} {symbol}[];"
                        for symbol, kind in self.declarations.items() if symbol in references]
        text = [*(f'#include "{header}"' for header in includes), "", *declarations, "", *lines]
        (OUT / "src" / f"{name}.c").write_text("\n".join(text) + "\n")


def asset(path):
    generated = CATALOG_RES / path
    return generated if generated.is_file() else GENESIS / path


def manifest(name):
    return [shlex.split(line) for line in asset(f"{name}.res").read_text().splitlines()
            if line and not line.startswith("#")]


def obj_frame(resources, name, image):
    # OBJ characters are addressed as a 16-tile-wide grid. Reserve the
    # first ten tile rows (40 small OBJ cells) on each fighter's VRAM page.
    atlas = bytearray(160 * TILE_BYTES)
    free = {(x, y) for y in range(5) for x in range(8)}
    cells = {(x, y) for y in range(0, image.height, 16) for x in range(0, image.width, 16)
             if image.crop((x, y, x + 16, y + 16)).getbbox()}
    if len(cells) > len(free):
        raise ValueError(f"{name} exceeds the space reserved per fighter")
    pieces = []
    end = 0

    def pack(x, y, slot_x, slot_y, size):
        nonlocal end
        tile = slot_y * 32 + slot_x * 2
        pieces.extend((x, y, tile | (size == 32)))
        for dy in range(size // 8):
            for dx in range(size // 8):
                start = (tile + dy * 16 + dx) * TILE_BYTES
                box = (x + dx * 8, y + dy * 8, x + dx * 8 + 8, y + dy * 8 + 8)
                atlas[start:start + TILE_BYTES] = tile_data(image.crop(box))
                end = max(end, start + TILE_BYTES)

    # Coalesce filled 2x2 groups into 32x32 OBJs to reduce OAM work.
    large_slots = iter((x, y) for y in (0, 2) for x in (0, 2, 4, 6))
    def row_order(cell):
        return cell[1], cell[0]

    for x, y in sorted(cells, key=row_order):
        group = {(x + dx, y + dy) for dx in (0, 16) for dy in (0, 16)}
        if group <= cells and (slot := next(large_slots, None)) is not None:
            sx, sy = slot
            pack(x, y, sx, sy, 32)
            cells -= group
            free -= {(sx + dx, sy + dy) for dx in (0, 1) for dy in (0, 1)}

    for (x, y), (sx, sy) in zip(sorted(cells, key=row_order), sorted(free, key=row_order)):
        pack(x, y, sx, sy, 16)
    if not pieces:
        return "{ 0, 0, 0, 0 }"
    tiles = resources.blob(f"{name}_tiles", atlas[:end])
    coords = resources.blob(f"{name}_pieces", bytes(pieces))
    return f"{{ {tiles}, {coords}, {end}, {len(pieces) // 3} }}"


def sprites(resources, name, entries):
    lines = []
    headers = ['#include "sprites.h"']
    art = []
    for _, symbol, path, w, h, *_ in entries:
        if name in ("ryu", "tpl") and symbol[-3:].isdigit():
            art.append(f"    &{symbol},")
        sheet = Image.open(asset(path))
        w, h = int(w) * 8, int(h) * 8
        if sheet.mode != "P" or sheet.width % w or sheet.height % h:
            raise ValueError(f"{path} must contain a grid of indexed sprite frames")
        palette = resources.blob(f"{symbol}_palette", indexed_palette(sheet), "u16")
        frames = []
        for y in range(0, sheet.height, h):
            for x in range(0, sheet.width, w):
                frame = sheet.crop((x, y, x + w, y + h))
                if name == "portraits":
                    frame = frame.resize((80, 80), Image.Resampling.NEAREST)
                frames.append(obj_frame(resources, f"{symbol}_frame_{len(frames)}", frame))
        visual_width = 80 if name == "portraits" else w
        lines.extend((f"static const SnesObjFrame {symbol}_frames[] = {{",
                      *(f"    {frame}," for frame in frames), "};",
                      f"const SnesSpriteDefinition {symbol} = {{ {symbol}_frames, {palette}, {visual_width} }};"))
        headers.append(f"extern const SnesSpriteDefinition {symbol};")
    if art:
        lines.extend((f"const SnesSpriteDefinition *const {name}_sprites[] = {{", *art, "};"))
    resources.source(name, ["sprites.h"], lines)
    (OUT / f"{name}.h").write_text("\n".join(headers) + "\n")


def background(resources, name, path, wide):
    sheet = Image.open(asset(path))
    if not wide:
        x = (sheet.width - 256) // 2
        sheet = sheet.crop((x, 0, x + 256, 224))
    tiles = {bytes(TILE_BYTES): 0}
    tilemap = bytearray()
    # Each 32x32 quadrant is consecutive in SNES VRAM.
    for quadrant in range(0, sheet.width, 256):
        for y in range(0, 256, 8):
            for x in range(quadrant, quadrant + 256, 8):
                tile = bytes(tile_data(sheet.crop((x, y, x + 8, y + 8))))
                tilemap += struct.pack("<H", tiles.setdefault(tile, len(tiles)))
    char_data = b"".join(tiles)
    if len(char_data) > 0x6000:
        raise ValueError(f"{name} exceeds the background tile area")
    tile_symbol = resources.blob(f"{name}_tiles", char_data)
    map_symbol = resources.blob(f"{name}_map", tilemap)
    palette = resources.blob(f"{name}_palette", indexed_palette(sheet), "u16")
    return f"const Background {name} = {{ {tile_symbol}, {map_symbol}, {palette}, {len(char_data)}, {int(wide)} }};"


def banner(resources, name, image):
    # Keep the overlay within the SNES text layer and the per-frame DMA budget.
    image.thumbnail((136, 40), Image.Resampling.NEAREST)
    width, height = (image.width + 7) // 8, (image.height + 7) // 8
    pixels = Image.new("P", (width * 8, height * 8))
    pixels.paste(image, ((pixels.width - image.width) // 2, (pixels.height - image.height) // 2))
    data = b"".join(tile_data(pixels.crop((x, y, x + 8, y + 8)))
                    for y in range(0, pixels.height, 8) for x in range(0, pixels.width, 8))
    tiles = resources.blob(f"{name}_tiles", data)
    palette = resources.blob(f"{name}_palette", indexed_palette(image).ljust(32, bytes(1)), "u16")
    return f"const BannerArt {name} = {{ {tiles}, {palette}, {width}, {height} }};"


def fighter_slots(entries):
    strip = Image.new("RGBA", (112, 24))
    for index, (_, _, path, *_) in enumerate(entries):
        image = Image.open(asset(path))
        # Applying the alpha before resizing preserves each console sprite's transparent index.
        mask = Image.frombytes("L", image.size, bytes(255 if color else 0 for color in image.getdata()))
        sprite = image.convert("RGBA")
        sprite.putalpha(mask)
        strip.alpha_composite(sprite.resize((24, 24), Image.Resampling.NEAREST), (4 + index * 40, 0))
    colors = strip.convert("RGB").quantize(colors=15, dither=Image.Dither.NONE)
    result = Image.new("P", strip.size)
    result.putpalette([0, 0, 0] + colors.getpalette()[:45])
    result.putdata([index + 1 if alpha else 0 for index, alpha in zip(colors.getdata(), strip.getchannel("A").getdata())])
    return result


def banners(resources):
    groups = ("splash_round", "splash_fight", "splash_end", "splash_win", "select_mini")
    lines = []
    for group in groups:
        for kind, name, path, *_ in manifest(group):
            if (group == "select_mini" and name != "versus_emblem") or kind not in ("SPRITE", "IMAGE"):
                continue
            image = Image.open(asset(path))
            lines.append(banner(resources, name, image.crop(image.getbbox())))
    miniatures = [entry for entry in manifest("select_mini") if entry[1].startswith("select_mini")]
    lines.append(banner(resources, "select_fighters", fighter_slots(miniatures)))
    resources.source("banners", ["platform_snes.h"], lines)


def interface(resources):
    font = ImageFont.load_default_imagefont()
    glyphs = bytearray(TILE_BYTES)
    for char in range(32, 127):
        tile = Image.new("P", (8, 8))
        draw = ImageDraw.Draw(tile)
        draw.text((2, -2), chr(char), 5, font=font)
        draw.text((1, -2), chr(char), 1, font=font)
        glyphs += tile_data(tile)
    for fill in range(9):
        for trail in range(fill, 9):
            tile = Image.new("P", (8, 8))
            draw = ImageDraw.Draw(tile)
            draw.rectangle((0, 0, 7, 7), fill=5)
            draw.rectangle((0, 1, 7, 6), fill=4)
            if trail:
                draw.rectangle((0, 1, trail - 1, 6), fill=3)
            if fill:
                draw.rectangle((0, 1, fill - 1, 6), fill=1)
                draw.rectangle((0, 1, fill - 1, 1), fill=2)
            glyphs += tile_data(tile)
    resources.blob("interface_tiles", glyphs)

    # Five OBJ rows at the end of page A are reserved for static effects.
    effects = Image.new("P", (128, 32))
    draw = ImageDraw.Draw(effects)
    draw.ellipse((0, 6, 31, 11), fill=1)
    for phase in range(3):
        x = 32 + phase * 16
        draw.ellipse((x + phase, 3, x + 15 - phase, 12), fill=2)
        draw.ellipse((x + 3, 5, x + 12, 10), fill=3)
        draw.line((x + 5, 7, x + 12, 7), fill=4, width=2)
    draw.polygon(((89, 1), (90, 6), (95, 7), (90, 9), (88, 14), (86, 9),
                  (81, 8), (86, 6)), fill=6)
    draw.polygon(((87, 6), (91, 8), (87, 10), (85, 8)), fill=4)
    draw.line((96, 0, 111, 0), fill=7)
    draw.line((112, 0, 112, 15), fill=7)
    data = bytearray()
    for y in range(0, effects.height, 8):
        for x in range(0, effects.width, 8):
            data += tile_data(effects.crop((x, y, x + 8, y + 8)))
    resources.blob("effect_tiles", data)


def encode_sound(path, output):
    # SNESMOD's streaming pitch is in 2 kHz steps. Downsample to mono 8 kHz.
    with wave.open(str(path)) as source:
        if source.getsampwidth() != 2:
            raise ValueError(f"{path} must use 16-bit PCM")
        rate, channels = source.getframerate(), source.getnchannels()
        samples = struct.unpack(f"<{source.getnframes() * channels}h",
                                source.readframes(source.getnframes()))
    mono = []
    for i in range(len(samples) // channels * 8000 // rate):
        first = i * rate // 8000 * channels
        last = (i + 1) * rate // 8000 * channels
        mono.append(sum(samples[first:last]) // (last - first))
    wav = output.with_suffix(".wav")
    with wave.open(str(wav), "wb") as target:
        target.setparams((1, 2, 8000, 0, "NONE", "not compressed"))
        target.writeframes(struct.pack(f"<{len(mono)}h", *mono))
    tool = Path(os.environ["PVSNESLIB_HOME"]) / "devkitsnes" / "tools" / "snesbrr"
    subprocess.run([tool, "-e", wav, output], check=True, stdout=subprocess.DEVNULL)
    return output.read_bytes()


def audio(resources):
    lines = []
    largest = 0
    wave_paths = {name: path for collection in ("stage", "select_mini")
                  for kind, name, path, *_ in manifest(collection) if kind == "WAV"}
    root = PLATFORM.parent / "src"
    sample_list = root / "game_data" / "presentation" / "sound_assets.inc"
    sound_assets = dict(re.findall(r"^SOUND_ASSET\(\s*(\w+)\s*,\s*(\w+)\s*\)$",
                                   sample_list.read_text(), re.MULTILINE))
    events = (root / "core" / "combat" / "fight_events.h").read_text()
    cues = (root / "presentation" / "sound_cues.h").read_text()
    for cue in re.findall(r"^    ((?:FIGHT_SOUND|SOUND_CUE)_\w+)(?: = FIGHT_SOUND_COUNT)?,$",
                          events + cues, re.MULTILINE):
        name = sound_assets[cue]
        data = encode_sound(GENESIS / wave_paths[name], OUT / f"{name}.brr")
        largest = max(largest, len(data))
        sample = resources.blob(f"sfx_{name}", data)
        lines.append(f"    {{ {sample}, {len(data)} }},")
    resources.source("samples", ["audio.h"], [
        "const Sample samples[SOUND_CUE_COUNT] = {", *lines, "};",
        f"const u8 sound_pages = {(largest + 255) // 256 + 1};",
    ])


def main():
    resources = Resources()
    for name in ("ryu", "tpl"):
        sprites(resources, name, manifest(name))
    sprites(resources, "portraits", [entry for entry in manifest("select_mini")
                                     if entry[1].startswith("select_portrait")])
    screens = [background(resources, name, path, group == "stage")
               for group in ("stage", "select_mini") for kind, name, path, *_ in manifest(group)
               if kind == "IMAGE" and name not in ("select_slot", "select_stage_banner", "versus_emblem")]
    resources.source("screens", ["platform_snes.h"], screens)
    interface(resources)
    banners(resources)
    audio(resources)
    resources.finish()


if __name__ == "__main__":
    main()
