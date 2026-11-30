"""Remove Route 42's Strength gift and give the Karate King a Fist Plate."""

import struct
import sys
from pathlib import Path

from tools.append_scr_seq_script import script_offset
from tools.patch_zone_event_r32_badge import pack_bg, parse_zone_event


def words(*values: int) -> bytes:
    return struct.pack(f"<{len(values)}H", *values)


def patch_route_events(path: Path) -> None:
    bgs, objects, warps, coords = parse_zone_event(path.read_bytes())
    kept = [coord for coord in coords if coord != [1, 434, 172, 1, 5, 0, 0, 0x4091]]
    if len(kept) != len(coords) - 1:
        raise ValueError("Expected one Route 42 Strength trigger")
    path.write_bytes(
        struct.pack("<I", len(bgs)) + b"".join(map(pack_bg, bgs))
        + struct.pack("<I", len(objects)) + b"".join(objects)
        + struct.pack("<I", len(warps) // 12) + warps
        + struct.pack("<I", len(kept)) + b"".join(words(*coord) for coord in kept)
    )


def patch_strength(path: Path) -> None:
    data = bytearray(path.read_bytes())
    start = script_offset(data, 0)
    if data[start:start + 8] != words(609, 96, 94, 255):
        raise ValueError("Unexpected Route 42 Strength scene")
    data[start:start + 2] = words(2)
    path.write_bytes(data)


def patch_karate_king(path: Path) -> None:
    data = bytearray(path.read_bytes())
    # This entry is reached after the first victory and on later reward attempts.
    give = data.index(bytes.fromhex("2d 00 01 4c 01 05 80"), script_offset(data, 0))
    struct.pack_into("<Hi", data, give, 22, len(data) - give - 6)
    close_message = words(53)
    finish = words(49) + close_message + words(97, 2)
    capacity = words(127, 303, 1, 0x800C, 17, 0x800C, 0)
    grant = words(41, 0x8004, 303, 41, 0x8005, 1, 20, 2033, 30, 268)
    success = grant + close_message + struct.pack("<HB", 45, 3) + finish
    full = struct.pack("<HB", 45, 4) + finish
    opening = struct.pack("<HB", 45, 1) + words(49) + close_message
    data.extend(opening + capacity + struct.pack("<HBi", 28, 1, len(success)) + success + full)
    path.write_bytes(data)


if __name__ == "__main__":
    mode, target = sys.argv[1:]
    bank = Path(target)
    if mode == "scripts":
        patch_strength(bank / "2_252")
        patch_karate_king(bank / "2_098")
    elif mode == "events":
        patch_route_events(bank / "2_041")
    else:
        raise ValueError(f"Unknown Route 42 patch mode: {mode}")
