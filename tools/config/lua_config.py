"""Read and write the Lua configuration tables used by the game."""

import json
import os
from pathlib import Path
import subprocess


def read_config(path):
    source = Path(path)
    if not source.exists():
        return {}
    reader = Path(__file__).with_name("read.lua")
    result = subprocess.check_output([os.getenv("LUA", "lua"), reader, source], text=True)
    sections = {}
    for line in result.splitlines():
        tag, section, *fields = line.split("\t")
        name = bytes.fromhex(section).decode()
        values = sections.setdefault(name, {})
        if tag == "value":
            key, kind, encoded = fields
            text = bytes.fromhex(encoded).decode()
            values[bytes.fromhex(key).decode()] = parse_value(text) if kind != "string" else text
    return sections


def parse_value(text):
    if text == "true" or text == "false":
        return text == "true"
    try:
        return int(text)
    except ValueError:
        try:
            return float(text)
        except ValueError:
            return text


def lua_value(value):
    if isinstance(value, str):
        escaped = []
        for character in value:
            if character in ('"', "\\"):
                escaped.append("\\" + character)
            elif ord(character) < 32 or ord(character) == 127:
                escaped.append(f"\\{ord(character):03d}")
            else:
                escaped.append(character)
        return '"' + "".join(escaped) + '"'
    return json.dumps(value, allow_nan=False)


def write_config(path, sections):
    with Path(path).open("w", encoding="utf-8") as output:
        output.write("return {\n")
        for section, values in sections.items():
            output.write(f"    [{lua_value(section)}] = {{\n")
            for key, value in values.items():
                output.write(f"        [{lua_value(key)}] = {lua_value(value)},\n")
            output.write("    },\n")
        output.write("}\n")
