"""Update the Lighthouse reward, Gym spectators, and city-entry script."""

import struct
import sys
from pathlib import Path

from tools.append_scr_seq_script import script_offset
from tools.patch_zone_event_r32_badge import object_fields, pack_bg, pack_object, parse_zone_event


def words(*values: int) -> bytes:
    return struct.pack(f"<{len(values)}H", *values)


def patch_iron_plate_script(path: Path) -> None:
    data = bytearray(path.read_bytes())
    # Script ID 7058 is an unused standard pickup slot.
    start = script_offset(data, 58)
    if data[start:start + 12] != words(41, 0x8008, 444, 41, 0x8009, 1):
        raise ValueError("Unexpected Olivine Iron Plate pickup slot")
    struct.pack_into("<H", data, start + 4, 313)
    path.write_bytes(data)


def patch_baoba_call(path: Path) -> None:
    data = bytearray(path.read_bytes())
    start = script_offset(data, 3)
    original = words(30, 245, 41, 0x4057, 1, 41, 0x8004, 24, 41, 0x8005, 2,
                     41, 0x8006, 0, 20, 2039, 30, 585, 41, 0x40A5, 3, 2)
    if data[start:start + len(original)] != original:
        raise ValueError("Unexpected Olivine entry phone script")
    # Resolve the map transition state without starting Baoba's Safari sequence.
    replacement = words(30, 585, 41, 0x40A5, 3, 2)
    data[start:start + len(replacement)] = replacement
    path.write_bytes(data)


def patch_city_header(path: Path) -> None:
    header = path.read_bytes()
    expected = bytes.fromhex(
        "02 0d 00 00 00 01 01 00 00 00 00 34 41 04 00 03 00 a5 40 02 00 04 00 00 00 00 00 00"
    )
    if header != expected:
        raise ValueError("Unexpected Olivine city script header")
    # Remove the Rocket frame trigger and retain the initializer and Baoba skip.
    path.write_bytes(header[:11] + header[17:] + bytes(6))


def write_events(path: Path, bgs, objects, warps, coords) -> None:
    path.write_bytes(
        struct.pack("<I", len(bgs)) + b"".join(map(pack_bg, bgs))
        + struct.pack("<I", len(objects)) + b"".join(objects)
        + struct.pack("<I", len(warps) // 12) + warps
        + struct.pack("<I", len(coords)) + b"".join(words(*coord) for coord in coords)
    )


def patch_lighthouse_events(path: Path) -> None:
    bgs, objects, warps, coords = parse_zone_event(path.read_bytes())
    index = next(i for i, obj in enumerate(objects) if object_fields(obj)[5] == 7086)
    source = objects[index]
    ball = object_fields(source)
    if ball[12:14] != [2, 2]:
        raise ValueError("Unexpected Olivine Lighthouse ledge layout")
    ball[4], ball[5] = 1358, 7058
    objects[index] = pack_object(ball, struct.unpack_from("<I", source, 28)[0])
    write_events(path, bgs, objects, warps, coords)


def patch_gym(path: Path) -> None:
    bgs, objects, warps, coords = parse_zone_event(path.read_bytes())
    kept_objects = [obj for obj in objects if object_fields(obj)[4] not in (476, 477)]
    kept_coords = [coord for coord in coords if (coord[0], coord[7]) not in ((2, 0x410E), (3, 0x410E))]
    if len(objects) - len(kept_objects) != 2 or len(coords) - len(kept_coords) != 2:
        raise ValueError("Unexpected Olivine Gym spectator layout")
    write_events(path, bgs, kept_objects, warps, kept_coords)


if __name__ == "__main__":
    mode, target = sys.argv[1:]
    path = Path(target)
    if mode == "scripts":
        patch_iron_plate_script(path / "2_141")
        patch_baoba_call(path / "2_911")
        patch_city_header(path / "2_684")
    elif mode == "events":
        patch_gym(path / "2_134")
        patch_lighthouse_events(path / "2_207")
    else:
        raise ValueError(f"Unknown Olivine patch mode: {mode}")
