import binascii
from pathlib import Path
import struct
import subprocess
import sys
import tempfile


def record(*values):
    payload = b"HMS\x01" + struct.pack("<6H", *values)
    return payload + struct.pack("<H", binascii.crc_hqx(payload, 0xffff))


def run(*args, succeeds=True):
    result = subprocess.run([sys.argv[1], *map(str, args)], capture_output=True)
    assert (result.returncode == 0) == succeeds, result.stderr.decode(errors="replace")


with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    source = root / "desktop settings.lua"
    source.write_bytes(
        b"return { CONFIG = { rounds = 5, time = 0x07, P1_Energy = 845, P1_Special = 111, "
        b"P2_Energy = 900, P2_Special = 222 } }\r\n"
    )
    target = root / "SETUP.lua"
    baseline = (
        b"-- Header with UTF-8 caf\xc3\xa9\r\nreturn {\r\n"
        b'CHARS = { char1 = "RyuHD" },\r\n'
        b'CONFIG = { rounds = 3, zoom = 1, label = "caf\xc3\xa9", enabled = true },\r\n'
        b"P1_CONTROL = { P1_START = 67 } }\r\n"
    )
    expected = record(5, 7, 845, 111, 900, 222)

    for platform, size, lane, stride in (
        ("snes", 2048, 0, 1),
        ("genesis", 65536, 1, 2),
        ("genesis", 65536, 0, 2),
        ("genesis", 32768, 0, 1),
    ):
        save = root / f"{platform}-{size}-{lane}.srm"
        span = slice(lane, lane + len(expected) * stride, stride)
        # Exercise both newly created saves and non-default layouts in existing saves.
        if size == 32768 or (size == 65536 and lane == 0):
            preexisting = bytearray([0xff] * size)
            preexisting[span] = record(3, 99, 1000, 0, 1000, 0)
            save.write_bytes(preexisting)
        run("export", platform, source, save)
        initial = bytearray(save.read_bytes())
        assert len(initial) == size and initial[span] == expected
        initial[-10:] = b"keep SRAM!"
        if stride == 2:
            initial[1 - lane:36:2] = bytes(range(18))
        save.write_bytes(initial)
        run("export", platform, source, save)
        assert save.read_bytes() == initial

        target.write_bytes(baseline)
        run("import", platform, save, target)
        updated = target.read_bytes()
        for data in (
            b'["char1"] = "RyuHD"',
            b'["zoom"] = 1',
            b'["label"] = "caf\xc3\xa9"',
            b'["enabled"] = true',
            b'["P1_START"] = 67',
        ):
            assert data in updated, updated
        run("export", platform, target, save)
        assert save.read_bytes() == initial

        damaged = initial.copy()
        damaged[lane + 4 * stride] ^= 1
        save.write_bytes(damaged)
        run("import", platform, save, target, succeeds=False)
        assert target.read_bytes() == updated
        run("export", platform, source, save, succeeds=False)
        assert save.read_bytes() == damaged

    missing = root / "new.srm"
    unset = root / "defaults.lua"
    unset.write_text("return { config = { Rounds = 99, TIME = 0 } }\n")
    run("export", "snes", unset, missing)
    assert missing.read_bytes()[:len(expected)] == record(5, 1, 1000, 0, 1000, 0)
    run("import", "genesis", missing, target, succeeds=False)

    data = root / "data"
    data.mkdir()
    (data / "catalog.lua").write_text(
        "return { match = { rounds = 4, time = 77, health = {800, 600}, special = {50, 90} } }\n"
    )
    unset.write_text("return { CONFIG = { P2_Special = 120 } }\n")
    run("export", "snes", unset, missing)
    assert missing.read_bytes()[:len(expected)] == record(4, 77, 800, 50, 600, 120)
