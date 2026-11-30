"""Update the Route 43 gate and Lake of Rage story."""

import struct
import sys
from pathlib import Path

from scripts.build.patch_olivine_story import write_events
from tools.append_scr_seq_script import script_offset
from tools.patch_zone_event_r32_badge import object_fields, pack_object, parse_zone_event


def patch_gate_scripts(path: Path) -> None:
    data = bytearray(path.read_bytes())
    # The gate runs the toll independently of whether the Rocket objects are visible.
    for slot, opening in ((1, "51 00 0d 04 50 00 58 04"), (2, "20 00 ca 00 1c 00 01")):
        start = script_offset(data, slot)
        expected = bytes.fromhex(opening)
        if data[start:start + len(expected)] != expected:
            raise ValueError(f"Unexpected Route 43 toll script opening in slot {slot}")
        struct.pack_into("<H", data, start, 2)  # End
    path.write_bytes(data)


def patch_gate_header(path: Path) -> None:
    if path.read_bytes() != bytes.fromhex("01 06 00 00 00 02 03 00 00 00 00 0f 41 00 00 02 00 00 00 00"):
        raise ValueError("Unexpected Route 43 gate map script header")
    # Remove both the initializer and the frame trigger that reads VAR 0x410F.
    path.write_bytes(bytes(4))


def patch_gate_events(path: Path) -> None:
    bgs, objects, warps, coords = parse_zone_event(path.read_bytes())
    if [(fields[0], fields[4], fields[5]) for fields in map(object_fields, objects)] != [
        (0, 506, 1), (1, 506, 1), (2, 507, 4)
    ]:
        raise ValueError("Unexpected Route 43 gate actors")
    guard = object_fields(objects[2])
    guard[4] = 0
    guard_record = pack_object(guard, struct.unpack_from("<I", objects[2], 28)[0])
    write_events(path, bgs, [guard_record], warps, coords)


def patch_scripts(path: Path) -> None:
    data = bytearray(path.read_bytes())
    # Retain the battle state writes and skip the actor commands that follow them.
    transitions = (
        (0, bytes.fromhex("1e 00 e3 01 65 00 03 00"), bytes.fromhex("1f 00 e4 01 64 00 08 00 64 00 0a 00")),
        (1, bytes.fromhex("1e 00 6a 01 1b 00"), bytes.fromhex("1f 00 e4 01 65 00 08 00 65 00 0a 00")),
    )
    for start, prefix, actor_commands in transitions:
        scene = data.index(prefix + actor_commands, script_offset(data, start))
        offset = scene + len(prefix)
        struct.pack_into("<Hi", data, offset, 22, len(actor_commands) - 6)
    # Change the item before the Bag check. Keep flag 201 for the reward and lake state.
    reward = data.index(bytes.fromhex("29 00 04 80 de 01 29 00 05 80 01 00"), script_offset(data, 1))
    struct.pack_into("<H", data, reward + 4, 299)  # Splash Plate
    path.write_bytes(data)


def patch_events(path: Path) -> None:
    bgs, objects, warps, coords = parse_zone_event(path.read_bytes())
    removed = {(8, 484, 4), (10, 484, 19), (20, 716, 18)}
    kept = []
    for obj in objects:
        obj_id, _, _, _, flag, script_id, *_ = object_fields(obj)
        event = (obj_id, flag, script_id)
        if event in removed:
            removed.remove(event)
        else:
            kept.append(obj)
    if removed:
        raise ValueError(f"Missing expected Lake of Rage objects: {removed}")
    write_events(path, bgs, kept, warps, coords)


if __name__ == "__main__":
    mode, target = sys.argv[1:]
    if mode == "scripts":
        patch_scripts(Path(target))
    elif mode == "events":
        patch_events(Path(target))
    elif mode == "gate-scripts":
        gate_scripts = Path(target)
        patch_gate_scripts(gate_scripts)
        patch_gate_header(gate_scripts.with_name("2_501"))
    elif mode == "gate-events":
        patch_gate_events(Path(target))
    else:
        raise ValueError(f"Unknown Lake of Rage patch mode: {mode}")
