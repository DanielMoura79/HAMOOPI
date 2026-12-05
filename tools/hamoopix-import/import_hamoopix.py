#!/usr/bin/env python3
"""Convert HAMOOPIX characters and stages into the HAMOOPI data format.

HAMOOPIX keeps per-frame pivots (pivot.txt), frame times in char.txt, collision
boxes in chbox.txt and layered parallax stages. HAMOOPI only supports one pivot
per state, per-frame boxes in chbox.ini and a single background image, so the
sprites are re-canvased per state and the stage layers are flattened.
"""
import argparse
import re
import shutil
import sys
from pathlib import Path

from PIL import Image

# One HAMOOPI align/box unit is 2 screen pixels and the playfield is 240 units
# tall. HAMOOPIX characters are sized relative to their NativeResVertical; a
# 224-line arcade character maps to exactly one unit per source pixel.
UNITS_PER_SCREEN_HEIGHT = 224

# HAMOOPIX state -> HAMOOPI state for moves numbered differently.
STATE_REMAP = {
    504: 511, 505: 512, 506: 513,  # standing body hit
    507: 504, 508: 505, 509: 506,  # crouching hit
    615: 616,                      # time over lose
    710: 720,                      # Shoryuken uses the template's 720 special
}
# HAMOOPI states with no HAMOOPIX counterpart, filled from another state.
STATE_FALLBACK = {507: 550}  # air hit -> fall start
# Guard (107-110, 207-210) is not implemented by the engine; 311-316, 603 and
# 605 are derived by the engine from 321-326 and 604.
SKIPPED_STATES = {107, 108, 109, 110, 207, 208, 209, 210, 610,
                  311, 312, 313, 314, 315, 316, 603, 605}
FIREBALL_STATE = 701
FIREBALL_MAX_FRAMES = 10  # play.c only advances fireball frames 0..9
SPRITE_SIZE = 480
DEFAULT_FRAME_TIME = 6
FLOOR_MARGIN = 20      # play.c: AlturaPiso = bg_test->h - 20
MIN_STAGE_HEIGHT = 260  # camera shows 240 rows; matches Background1

FRAME_RE = re.compile(r"^(\d{3})_(\d{2})\.png$")


def read_ini(path):
    sections, current = {}, None
    if not path.exists():
        return sections
    for raw in path.read_text(encoding="latin-1").splitlines():
        line = raw.split("//")[0].split("#")[0].strip()
        m = re.match(r"^\[(.+)\]$", line)
        if m:
            current = m.group(1).strip()
            sections.setdefault(current, {})
        elif "=" in line and current is not None:
            key, value = line.split("=", 1)
            sections[current][key.strip()] = value.strip().rstrip(";").strip()
    return sections


def ini_get(section, key, default=None):
    for k, v in section.items():
        if k.lower() == key.lower():
            return v
    return default


def int_list(value):
    return [int(float(v)) for v in value.split(",") if v.strip()]


def pixels(im):
    return getattr(im, "get_flattened_data", im.getdata)()


def binary_alpha(im):
    alpha = im.getchannel("A").point(lambda a: 255 if a >= 128 else 0)
    im.putalpha(alpha)
    return im


class Character:
    def __init__(self, src, dst, template, name=None):
        self.src, self.dst, self.template = src, dst, template
        self.char = read_ini(src / "char.txt")
        self.pivot = read_ini(src / "pivot.txt")
        self.chbox = read_ini(src / "chbox.txt")
        info = self.char.get("INFO", {})
        native_v = float(ini_get(info, "NativeResVertical", 1080))
        scale = float(ini_get(info, "scaleY", ini_get(info, "scale", 1.0)))
        units_per_px = UNITS_PER_SCREEN_HEIGHT * scale / native_v
        if abs(units_per_px - 1.0) < 0.15:
            # Pixel-art character: kept 1:1, the engine doubles it (Type 1).
            self.type, self.resize, self.unit = 1, 1.0, 1.0
        else:
            # High-res character: resampled to screen pixels (Type 2).
            self.type, self.resize, self.unit = 2, 2 * units_per_px, 0.5
        self.box_scale = self.resize * self.unit
        self.name = name or ini_get(info, "name", src.name)
        self.frames = {}
        for f in src.iterdir():
            m = FRAME_RE.match(f.name)
            if m:
                self.frames.setdefault(int(m.group(1)), []).append(int(m.group(2)))
        for v in self.frames.values():
            v.sort()
        self.states = {}  # dest state -> dict(logical, sprite, frames, align...)

    def warn(self, msg):
        print(f"[{self.dst.name}] warning: {msg}", file=sys.stderr)

    def plan_states(self):
        logical = set(self.frames) | {int(s) for s in self.char if s.isdigit()}
        plan = {}
        for state in sorted(logical):
            if state < 100 or state in SKIPPED_STATES:
                continue
            sec = self.char.get(str(state), {})
            sprite = int(ini_get(sec, "spr", state))
            if sprite not in self.frames:
                continue
            dest = STATE_REMAP.get(state, state)
            if dest in SKIPPED_STATES:
                continue
            if dest in plan:
                self.warn(f"state {dest} produced twice, keeping {plan[dest][0]}")
                continue
            plan[dest] = (state, sprite)
        for dest, src_state in STATE_FALLBACK.items():
            if dest not in plan:
                for d, (logical_state, sprite) in plan.items():
                    if logical_state == src_state:
                        plan[dest] = (logical_state, sprite)
                        break
        return plan

    def load_frame(self, logical, sprite, frame):
        im = Image.open(self.src / f"{sprite:03d}_{frame:02d}.png").convert("RGBA")
        piv = self.pivot.get(f"{logical:03d}_{frame:02d}") or self.pivot.get(f"{sprite:03d}_{frame:02d}") or {}
        px = im.width / 2 - float(ini_get(piv, "axisX", 0))
        py = im.height - float(ini_get(piv, "axisY", 0))
        if self.resize != 1.0:
            w = max(1, round(im.width * self.resize))
            h = max(1, round(im.height * self.resize))
            im = im.resize((w, h), Image.LANCZOS)
            px, py = px * self.resize, py * self.resize
        return binary_alpha(im), round(px), round(py)

    def build_state(self, dest, logical, sprite):
        frames = self.frames[sprite]
        if dest == FIREBALL_STATE and len(frames) > FIREBALL_MAX_FRAMES:
            frames = frames[:FIREBALL_MAX_FRAMES]
        loaded = [self.load_frame(logical, sprite, f) for f in frames]
        left = max(px for _, px, _ in loaded)
        top = max(py for _, _, py in loaded)
        right = max(im.width - px for im, px, _ in loaded)
        bottom = max(im.height - py for im, _, py in loaded)
        canvases = []
        for im, px, py in loaded:
            c = Image.new("RGBA", (left + right, top + bottom), (0, 0, 0, 0))
            c.paste(im, (left - px, top - py))
            canvases.append(c)
        boxes = [c.getchannel("A").getbbox() for c in canvases]
        boxes = [b for b in boxes if b]
        x0 = min(b[0] for b in boxes)
        y0 = min(b[1] for b in boxes)
        x1 = max(b[2] for b in boxes)
        y1 = max(b[3] for b in boxes)
        if self.type == 2:
            # Align is stored in 2-pixel units, keep the pivot on an even pixel.
            x0 -= (left - x0) % 2
            y0 -= (top - y0) % 2
        canvases = [c.crop((x0, y0, x1, y1)) for c in canvases]
        ax, ay = left - x0, top - y0
        limit = SPRITE_SIZE // (2 if self.type == 1 else 1)
        if canvases[0].width > limit or canvases[0].height > limit:
            self.warn(f"state {dest} is {canvases[0].size}, engine clamps at {limit}px")
        self.states[dest] = {
            "logical": logical, "frames": canvases,
            "ax": ax, "ay": ay,
            "XAlign": round(ax * self.unit), "YAlign": round(ay * self.unit),
        }

    def frame_times(self, dest):
        st = self.states[dest]
        n = len(st["frames"])
        sec = self.char.get(str(st["logical"]), {})
        anim = ini_get(sec, "anim")
        times = int_list(anim) if anim else []
        if len(times) == 1:
            times = times * n
        times = (times + [times[-1] if times else DEFAULT_FRAME_TIME] * n)[:n]
        variants = {}
        for v, key in (("V1", "animA"), ("V2", "animB"), ("V3", "animC")):
            value = ini_get(sec, key)
            if value:
                t = int_list(value)
                t = t * n if len(t) == 1 else t
                variants[v] = (t + [t[-1]] * n)[:n]
        return times, variants

    def write_sprites(self):
        for dest, st in self.states.items():
            for i, im in enumerate(st["frames"]):
                im.save(self.dst / f"{dest:03d}_{i:02d}.png", optimize=True)

    def write_char_ini(self):
        tpl = read_ini(self.template / "char.ini")
        out = [f"# {self.name} - imported from HAMOOPIX", "", "[Info]",
               f"Name = {self.name}", f"Type = {self.type}", ""]
        for dest in sorted(self.states):
            st = self.states[dest]
            times, variants = self.frame_times(dest)
            out.append(f"[{dest}]")
            out.append(f"XAlign = {st['XAlign']}")
            out.append(f"YAlign = {st['YAlign']}")
            for i, t in enumerate(times):
                out.append(f"FrameTime_{i:02d} = {t}")
            tsec = tpl.get(str(dest), {})
            if dest >= 700:
                for v in ("V1", "V2", "V3"):
                    for i in range(len(times)):
                        t = variants.get(v, [None] * len(times))[i]
                        if t is None and not ini_get(self.char.get(str(st["logical"]), {}), "anim"):
                            t = ini_get(tsec, f"{v}_FrameTime_{i:02d}")
                        out.append(f"{v}_FrameTime_{i:02d} = {t if t is not None else times[i]}")
            for k, v in tsec.items():
                if k in ("XAlign", "YAlign") or "FrameTime_" in k:
                    continue
                out.append(f"{k} = {v}")
            out.append("")
        (self.dst / "char.ini").write_text("\n".join(out), encoding="latin-1")

    def box(self, value):
        return [round(v * self.box_scale) for v in int_list(value)]

    def boxes_for(self, logical, frame, keyword):
        sec = self.chbox.get(f"{logical:03d}_{frame:02d}", {})
        found = [(k, v) for k, v in sec.items() if k.lower().startswith(keyword.lower())]
        if not found and keyword == "BodyBox":
            found = [(k, v) for k, v in self.chbox.get("DEFAULTS", {}).items()
                     if k.lower().startswith("bodybox")]
        found.sort(key=lambda kv: int(re.sub(r"\D", "", kv[0]) or 0))
        return [self.box(v) for _, v in found]

    def write_chbox_ini(self):
        out = []
        for dest in sorted(self.states):
            st = self.states[dest]
            for i, im in enumerate(st["frames"]):
                bbox = im.getchannel("A").getbbox()
                if dest == FIREBALL_STATE:
                    hurt, hit = self.fireball_boxes(st, bbox)
                else:
                    hit = self.boxes_for(st["logical"], i, "HitBox")
                    hurt = self.boxes_for(st["logical"], i, "BodyBox")
                    if bbox:
                        # Shared default body boxes don't shrink when crouching
                        # or lying down; clip them to the visible sprite.
                        top = round((bbox[1] - st["ay"]) * self.unit)
                        hurt = [[b[0], max(b[1], top), b[2], b[3]] for b in hurt if max(b[1], top) < b[3]]
                if not hit and not hurt:
                    continue
                out.append(f"[{dest:03d}_{i:02d}]")
                for kind, boxes in (("HitBox", hit), ("HurtBox", hurt)):
                    for n, b in enumerate(boxes[:9]):
                        for axis, v in zip(("x1", "y1", "x2", "y2"), b):
                            out.append(f"{kind}{n + 1:02d}{axis} = {v}")
                out.append("")
        (self.dst / "chbox.ini").write_text("\n".join(out), encoding="latin-1")

    def fireball_boxes(self, st, bbox):
        if not bbox:
            return [], []
        x1 = round((bbox[0] - st["ax"]) * self.unit)
        y1 = round((bbox[1] - st["ay"]) * self.unit)
        x2 = round((bbox[2] - st["ax"]) * self.unit)
        y2 = round((bbox[3] - st["ay"]) * self.unit)
        sx, sy = (x2 - x1) // 5, (y2 - y1) // 5
        return [[x1, y1, x2, y2]], [[x1 + sx, y1 + sy, x2 - sx, y2 - sy]]

    def center_fireball(self):
        st = self.states.get(FIREBALL_STATE)
        if not st:
            return
        w, h = st["frames"][0].size
        st["ax"], st["ay"] = w // 2, h // 2
        if self.type == 2:
            st["ax"] -= st["ax"] % 2
            st["ay"] -= st["ay"] % 2
        st["XAlign"], st["YAlign"] = round(st["ax"] * self.unit), round(st["ay"] * self.unit)

    def throw_point(self):
        st = self.states[700]
        im = st["frames"][-1]
        a = im.getchannel("A")
        xr = a.getbbox()[2] - 1
        ys = [y for x in range(max(0, xr - 3), xr + 1) for y in range(im.height) if a.getpixel((x, y))]
        fb = self.states[FIREBALL_STATE]["frames"][0]
        lead = fb.width // 3
        x = round((xr + lead - st["ax"]) * self.unit)
        y = round((sum(ys) / len(ys) - st["ay"]) * self.unit)
        return x, y

    def write_special_ini(self):
        text = (self.template / "special.ini").read_text(encoding="latin-1")
        blocks = re.split(r"(?m)^(?=\[)", text)
        out = [blocks[0]]
        has_fireball = 700 in self.states and FIREBALL_STATE in self.states
        for block in blocks[1:]:
            state = int(re.match(r"\[(\d+)", block).group(1))
            if state not in self.states:
                continue
            if state == 700 and has_fireball:
                block = re.sub(r"(?m)^ThrowFireball\s*=.*$",
                               f"ThrowFireball = {len(self.states[700]['frames']) - 1}", block)
            if state == FIREBALL_STATE and has_fireball:
                x, y = self.throw_point()
                block = re.sub(r"(?m)^LocalPosX\s*=.*$", f"LocalPosX = {x}", block)
                block = re.sub(r"(?m)^LocalPosY\s*=.*$", f"LocalPosY = {y}", block)
            out.append(block)
        (self.dst / "special.ini").write_text("".join(out), encoding="latin-1")

    def write_portraits(self):
        src = self.src / "000_00.png"
        if not src.exists():
            return
        im = Image.open(src).convert("RGBA")
        big = im.resize((round(im.width * 128 / im.height), 128), Image.LANCZOS)
        canvas = Image.new("RGBA", (128, 128), (0, 0, 0, 0))
        canvas.paste(big, ((128 - big.width) // 2, 0), big)
        binary_alpha(canvas).save(self.dst / "000_00.png", optimize=True)
        side = min(im.width, im.height)
        face = im.crop(((im.width - side) // 2, 0, (im.width + side) // 2, side))
        mini = Image.new("RGBA", (side, side), (0, 0, 0, 255))
        mini.alpha_composite(face)
        mini.convert("RGB").resize((32, 32), Image.LANCZOS).save(self.dst / "000_01.png", optimize=True)

    def write_palette(self):
        pal_dir = self.src / "pal"
        ref_path = self.src / "100_00.png"
        if self.type != 1 or not pal_dir.is_dir() or not ref_path.exists():
            return
        ref = Image.open(ref_path).convert("RGBA")
        pals = sorted(pal_dir.glob("pal*.png"), key=lambda p: int(re.sub(r"\D", "", p.stem) or 0))
        counts = {}
        for px in pixels(ref):
            if px[3]:
                counts[px[:3]] = counts.get(px[:3], 0) + 1
        colors = sorted(counts, key=counts.get, reverse=True)
        if len(colors) > 32:
            self.warn(f"{len(colors)} colors, palette swap limited to 32")
            colors = colors[:32]
        rows = []
        for p in pals:
            im = Image.open(p).convert("RGBA")
            if im.size != ref.size:
                continue
            mapping = {}
            for a, b in zip(pixels(ref), pixels(im)):
                if a[3] and b[3]:
                    mapping.setdefault(a[:3], b[:3])
            row = [mapping.get(c, c) for c in colors]
            if row != colors:
                rows.append(row)
        rows = [colors] + rows[:9]
        out = Image.new("RGB", (32, len(rows)), (255, 0, 255))
        for y, row in enumerate(rows):
            for x, c in enumerate(row):
                out.putpixel((x, y), c)
        out.save(self.dst / "pallete.png")

    def copy_sounds(self):
        for wav in self.template.glob("*.wav"):
            if int(wav.stem) in self.states:
                shutil.copy2(wav, self.dst / wav.name)

    def convert(self):
        if self.dst.exists():
            shutil.rmtree(self.dst)
        self.dst.mkdir(parents=True)
        for dest, (logical, sprite) in sorted(self.plan_states().items()):
            self.build_state(dest, logical, sprite)
        self.center_fireball()
        self.write_sprites()
        self.write_char_ini()
        self.write_chbox_ini()
        self.write_special_ini()
        self.write_portraits()
        self.write_palette()
        self.copy_sounds()
        n = sum(len(s["frames"]) for s in self.states.values())
        print(f"{self.dst.name}: Type {self.type}, {len(self.states)} states, {n} frames")


def convert_stage(src, dst, map_pos, floor_y):
    info = read_ini(src / "bg.txt").get("INFO", {})
    native_v = float(ini_get(info, "NativeResVertical", 1080))
    scale = UNITS_PER_SCREEN_HEIGHT / native_v * float(ini_get(info, "scale", 1.0))
    layers = sorted(p for p in src.glob("*.png") if re.match(r"^\d{3}_00\.png$", p.name))
    images = [Image.open(p).convert("RGBA") for p in layers]
    width = max(im.width for im in images)
    height = max(im.height for im in images)
    # Parallax layers are narrower than the floor; stretching them keeps every
    # element where it would be at both camera extremes.
    composite = Image.new("RGBA", (width, height), (0, 0, 0, 255))
    for im in images:
        if im.size != (width, height):
            im = im.resize((width, im.height), Image.LANCZOS)
        composite.alpha_composite(im, (0, height - im.height))
    out_w, out_h = round(width * scale), round(height * scale)
    bg = composite.resize((out_w, out_h), Image.LANCZOS).convert("RGB")
    # The engine puts the floor 20 units above the image bottom, so the band
    # below the stage floor line is fitted to exactly 20 rows.
    floor = min(round(floor_y * scale), out_h - 1)
    ground = bg.crop((0, floor, out_w, out_h)).resize((out_w, FLOOR_MARGIN), Image.LANCZOS)
    pad_top = max(0, MIN_STAGE_HEIGHT - floor - FLOOR_MARGIN)
    full = Image.new("RGB", (out_w, pad_top + floor + FLOOR_MARGIN))
    full.paste(bg.crop((0, 0, out_w, 1)).resize((out_w, max(pad_top, 1))), (0, 0))
    full.paste(bg.crop((0, 0, out_w, floor)), (0, pad_top))
    full.paste(ground, (0, pad_top + floor))
    bg = full
    if dst.exists():
        shutil.rmtree(dst)
    dst.mkdir(parents=True)
    bg.save(dst / "000_00.png", optimize=True)
    (dst / "config.ini").write_text(f"[DATA]\nMapPosX={map_pos[0]};\nMapPosY={map_pos[1]};\n")
    print(f"{dst.name}: {bg.size[0]}x{bg.size[1]} from {len(images)} layers")


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("hamoopix", type=Path, help="HAMOOPIX root folder")
    ap.add_argument("--data", type=Path, default=Path(__file__).resolve().parents[2] / "data")
    ap.add_argument("--char", nargs=2, action="append", default=[], metavar=("SRC", "DST"),
                    help="chars/SRC -> data/chars/DST")
    ap.add_argument("--stage", nargs=2, action="append", default=[], metavar=("SRC", "DST"),
                    help="bgs/SRC -> data/backgrounds/DST")
    ap.add_argument("--map-pos", nargs=2, type=int, default=(0, 0))
    ap.add_argument("--floor-y", type=int, default=1092,
                    help="native y of the stage floor line where fighters stand")
    args = ap.parse_args()
    template = args.data / "chars" / "CharTemplate"
    for src, dst in args.char:
        Character(args.hamoopix / "chars" / src, args.data / "chars" / dst, template).convert()
    for src, dst in args.stage:
        convert_stage(args.hamoopix / "bgs" / src, args.data / "backgrounds" / dst,
                      args.map_pos, args.floor_y)


if __name__ == "__main__":
    main()
