#!/usr/bin/env python3
"""Build the console content derived from the shared Lua catalog."""

import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/config"))

from lua_config import read_config


def load_catalog():
    records = subprocess.check_output(
        [os.environ.get("LUA", "lua"), ROOT / "tools/catalog/export.lua", ROOT / "data"],
        text=True,
    )
    fighters, stages, profiles = [], [], {}
    for line in records.splitlines():
        tag, *fields = line.split("\t")
        if tag == "fighter":
            fighters.append(fields)
        elif tag == "stage":
            stages.append(fields)
        elif tag == "profile":
            kind, folder, states, projectile, tatsumaki = fields
            profiles[kind] = (folder, states.split(), projectile, None if tatsumaki == "-" else tatsumaki)
        elif tag == "match":
            match = fields
    return match, fighters, stages, profiles


def macro(name, rows):
    return f"#define {name}(X) \\" + "\n    " + " \\\n    ".join(
        "X(" + ", ".join(row) + ")" for row in rows
    )


def write_header(path, match, fighters, stages):
    lines = [
        "/* Generated from data/catalog.lua. */",
        "#ifndef HAMOOPI_ROM_CATALOG_H",
        "#define HAMOOPI_ROM_CATALOG_H",
        f"#define CONSOLE_FIGHTER_COUNT {len(fighters)}",
        f"#define CONSOLE_STAGE_COUNT {len(stages)}",
        "#define CATALOG_MATCH_VALUES " + ", ".join(match),
        macro("CATALOG_FIGHTERS", [
            (json.dumps(name), "0" if kind == "tpl" else "1",
             f"select_mini{i}", f"select_portrait{i}", hud)
            for i, (_, name, kind, hud) in enumerate(fighters, start=1)
        ]),
        macro("CATALOG_STAGES", [
            (json.dumps(name), symbol, x, y, snes_x, snes_y)
            for _, name, symbol, x, y, snes_x, snes_y, *_ in stages
        ]),
        macro("CATALOG_STAGE_ARENAS", [row[12:] for row in stages]),
        "#endif",
        "",
    ]
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("\n".join(lines))


def write_normal_hits(path, fighters):
    lines = ["/* Generated from each catalog fighter's char.lua. */"]
    tables = []
    for slot, (folder, *_) in enumerate(fighters):
        source = ROOT / "data" / "chars" / folder / "char.lua"
        rows = []
        for state, section in sorted(read_config(source).items()):
            if len(state) != 3 or not state.isascii() or not state.isdecimal() or not 100 <= int(state) < 700:
                continue
            fields = {key.lower(): value for key, value in section.items()}
            values = []
            for key, limit in (("Damage", 1000), ("HitPause", 32767)):
                raw = section.get(key, fields.get(key.lower(), 0))
                try:
                    base = 16 if isinstance(raw, str) and raw.strip().lower().startswith("0x") else 10
                    value = int(raw, base) if isinstance(raw, str) else int(raw)
                except (TypeError, ValueError, OverflowError):
                    value = -1
                if isinstance(raw, bool) or (isinstance(raw, float) and raw != value) or not 0 <= value <= limit:
                    raise SystemExit(f"{source} [{state}].{key} must be an integer from 0 to {limit}")
                values.append(value)
            if any(values):
                rows.append(f"    {{ {state}, {values[0]}, {values[1]} }},")
        if rows:
            name = f"catalog_normal_hits_{slot}"
            lines.extend([f"static const FightNormalHit {name}[] = {{", *rows, "};", ""])
            tables.append(f"    {{ {name}, {len(rows)} }},")
        else:
            tables.append("    { 0, 0 },")
    lines.extend(["static const FightNormalHits catalog_normal_hits[] = {", *tables, "};", ""])
    path.write_text("\n".join(lines))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("platform", choices=("genesis", "snes"))
    parser.add_argument("output", type=Path, nargs="?")
    args = parser.parse_args()
    if args.platform == "snes" and args.output is None:
        parser.error("SNES requires a build directory")
    output = args.output.resolve() if args.output else ROOT / "genesis/inc"
    pack_root = output / "catalog" if args.platform == "snes" else ROOT
    os.environ["HAMOOPI_PACK_ROOT"] = str(pack_root)
    sys.path.insert(0, str(ROOT / "genesis/tools"))

    import pack_state
    import pack_stage
    import pack_select

    match, fighters, stages, profiles = load_catalog()
    output.mkdir(parents=True, exist_ok=True)
    write_normal_hits(output / "rom_normal_hits.h", fighters)
    for path in (pack_state.OUT_DATA, pack_state.OUT_PRESENTATION):
        path.mkdir(parents=True, exist_ok=True)
    for kind, (folder, states, projectile, tatsumaki) in profiles.items():
        extras = [] if projectile == "-" else [f"own:{projectile}"]
        pack_state.pack(folder, states + extras, kind, tatsumaki)
    pack_stage.pack(stages, profiles["tpl"][0], profiles["ryu"][0])
    pack_select.pack([row[0] for row in fighters])
    if args.platform == "genesis":
        import pack_portrait
        import pack_shadow

        portraits = sorted((hud, folder) for folder, _, kind, hud in fighters if kind == "ryu")
        pack_portrait.pack(portraits or [("portrait", profiles["ryu"][0])])
        for kind, (folder, states, projectile, tatsumaki) in profiles.items():
            extras = [] if projectile == "-" else [projectile]
            pack_shadow.pack(folder, states + extras, "shadow" if kind == "ryu" else "tpl", tatsumaki)
    write_header(output / "rom_catalog.h", match, fighters, stages)


if __name__ == "__main__":
    main()
