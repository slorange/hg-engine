"""Install Route 10 encounters, the Manager's reward and Rock Tunnel's Plate."""

import struct
import sys
from pathlib import Path

from tools.append_scr_seq_script import script_offset
from tools.patch_zone_event_t23_azalea import object_fields, parse_zone_event, rebuild


def install(data: bytearray, slot: int, prefix: str, body: bytes) -> None:
    if not data.startswith(bytes.fromhex(prefix), script_offset(data, slot)):
        raise ValueError(f"Unexpected Power Plant pass script in slot {slot}")
    struct.pack_into("<i", data, slot * 4, len(data) - slot * 4 - 4)
    data.extend(body)


def scripts(directory: Path) -> None:
    route = directory / "2_191"
    data = bytearray(route.read_bytes())
    # Keep the entrance warp, post-battle cleanup and signs at their original offsets.
    install(data, 1, "26 01 0f 00", (directory.parent / "route10_entry.bin").read_bytes())
    install(data, 2, "49 00 dc 05 60 00 68 00 93 00", b"\x02\x00")
    install(data, 3, "49 00 dc 05 60 00 68 00 4c 00 91 00",
            (directory.parent / "route10_zapdos.bin").read_bytes())
    route.write_bytes(data)

    plant = directory / "2_195"
    data = bytearray(plant.read_bytes())
    install(data, 0, "49 00 dc 05 60 00 68 00 2d 00 03",
            (directory.parent / "power_plant_manager.bin").read_bytes())
    plant.write_bytes(data)

    gym = directory / "2_778"
    data = bytearray(gym.read_bytes())
    # Keep the puzzle initialization, then always show Surge instead of checking the clock.
    start = script_offset(data, 21) + 17
    if not data.startswith(bytes.fromhex("40 01 8e 00 24 00"), start - 2):
        raise ValueError("Unexpected Vermilion Gym initializer")
    struct.pack_into("<3H", data, start, 31, 752, 2)
    gym.write_bytes(data)


def events(directory: Path) -> None:
    cave = directory / "2_407"
    bgs, objects, warps, coords = parse_zone_event(cave.read_bytes())
    # Western pickup beyond the Rock Climb walls. Keep the Plate's save
    # flag independent of whether the old randomized pickup was collected.
    ball = bytearray(objects[18])
    fields = object_fields(ball)
    if fields[:2] != [18, 87] or fields[4:6] != [1296, 7199] or fields[12:] != [15, 31]:
        raise ValueError("Unexpected Rock Tunnel B1F western ledge pickup")
    struct.pack_into("<H", ball, 8, 1352)
    objects[18] = bytes(ball)
    cave.write_bytes(rebuild(bgs, objects, warps, coords))


if __name__ == "__main__":
    {"scripts": scripts, "events": events}[sys.argv[1]](Path(sys.argv[2]))
