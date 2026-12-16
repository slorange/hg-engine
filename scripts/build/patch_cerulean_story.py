"""Keep Misty's cape photo and gate Cerulean Cave on the Hall of Fame."""

import struct
import sys
from pathlib import Path

from tools.append_scr_seq_script import script_offset
from tools.patch_zone_event_t23_azalea import object_fields, parse_zone_event, rebuild

FLAG_GAME_CLEAR = 2404
SPRITE_POLICEMAN = 34


def patch_guard(path: Path) -> None:
    bgs, objects, warps, coords = parse_zone_event(path.read_bytes())
    guard = object_fields(objects[7])
    if guard[:2] != [7, 322] or guard[4:6] != [783, 14] or guard[12:] != [1290, 108]:
        raise ValueError("Unexpected Cerulean Cave guard")
    # The object disappears on map load under the same condition as Mt. Silver.
    officer = bytearray(objects[7])
    struct.pack_into("<H", officer, 2, SPRITE_POLICEMAN)
    struct.pack_into("<H", officer, 8, FLAG_GAME_CLEAR)
    objects[7] = bytes(officer)
    path.write_bytes(rebuild(bgs, objects, warps, coords))


def patch_fan(path: Path) -> None:
    """Always use the Misty fan's post-quest greeting."""
    data = bytearray(path.read_bytes())
    start = script_offset(data, 4) + 8  # Keep fanfare, lock and face player.
    end = script_offset(data, 5)
    if data[start:start + 6] != struct.pack("<3H", 17, 0x4087, 3):
        raise ValueError("Unexpected Cerulean fan script")
    greeting = bytes.fromhex("2d 00 09 32 00 35 00 61 00 02 00")
    data.index(greeting, start, end)
    data[start:start + len(greeting)] = greeting
    path.write_bytes(data)


def patch_photo(path: Path) -> None:
    data = bytearray(path.read_bytes())
    start = script_offset(data, 9) + 8  # After fanfare, lock and face player.
    phone = bytes.fromhex("93 00 1d 00 01 40 11 00 01 40 01 00 1c 00 01")
    if data[start:start + len(phone)] != phone:
        raise ValueError("Unexpected Misty contact check")
    # Go directly to the existing photo eligibility checks, even without her number.
    photo = start + 19 + struct.unpack_from("<i", data, start + 15)[0]
    if data[photo:photo + 4] != bytes.fromhex("b8 00 0c 80"):
        raise ValueError("Missing Misty photo branch")
    struct.pack_into("<Hi", data, start, 22, photo - start - 6)
    path.write_bytes(data)


if __name__ == "__main__":
    {"guard": patch_guard, "fan": patch_fan, "photo": patch_photo}[sys.argv[1]](Path(sys.argv[2]))
