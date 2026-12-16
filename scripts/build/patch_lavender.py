"""Keep one Radio Director and replace only his and Mr. Fuji's interactions."""

import struct
import sys
from pathlib import Path

from tools.append_scr_seq_script import script_offset
from tools.patch_zone_event_t23_azalea import object_fields, parse_zone_event, rebuild


def scripts(directory: Path) -> None:
    for member, slot, name, prefix in (
        (774, 0, "fuji", "2d 00 00"),
        (775, 3, "director", "20 00 1f 01"),
    ):
        path = directory / f"2_{member}"
        data = bytearray(path.read_bytes())
        if not data.startswith(bytes.fromhex("49 00 dc 05 60 00 68 00 " + prefix),
                               script_offset(data, slot)):
            raise ValueError(f"Unexpected Lavender {name} script")
        struct.pack_into("<i", data, 4 * slot, len(data) - 4 * slot - 4)
        data.extend((directory.parent / f"lavender_{name}.bin").read_bytes())
        path.write_bytes(data)


def events(directory: Path) -> None:
    path = directory / "2_394"
    bgs, objects, warps, coords = parse_zone_event(path.read_bytes())
    for index, flag in ((2, 600), (5, 601)):
        npc = object_fields(objects[index])
        if npc[0] != index or npc[4:6] != [flag, 4] or npc[12:] != [9, 3]:
            raise ValueError("Unexpected Lavender Radio Director layout")
    # Keep the post-restoration actor regardless of the old Power Plant flags.
    objects[5] = objects[5][:8] + bytes(2) + objects[5][10:]
    del objects[2]
    path.write_bytes(rebuild(bgs, objects, warps, coords))


if __name__ == "__main__":
    {"scripts": scripts, "events": events}[sys.argv[1]](Path(sys.argv[2]))
