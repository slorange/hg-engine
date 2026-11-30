"""Open Morty's Gym and keep Silver and the Kimono Girls after the Rocket skip."""

import struct
import sys
from pathlib import Path

from tools.append_scr_seq_script import script_offset
from tools.patch_zone_event_r32_badge import object_fields, pack_bg, parse_zone_event


def words(*values: int) -> bytes:
    return struct.pack(f"<{len(values)}H", *values)


def checked_replace(data: bytearray, offset: int, expected: bytes, replacement: bytes) -> None:
    if data[offset:offset + len(expected)] != expected:
        raise ValueError(f"Unexpected Ecruteak command at {offset:#x}")
    data[offset:offset + len(replacement)] = replacement


def call_before(data: bytearray, offset: int, original: bytes, prefix: bytes) -> None:
    call = struct.pack("<Hi", 26, len(data) - offset - 6)
    checked_replace(data, offset, original, call.ljust(len(original), b"\0"))
    data.extend(prefix + original + words(27))


def branch(condition: int, distance: int) -> bytes:
    return struct.pack("<HBi", 28, condition, distance)


def patch_city(data: bytearray) -> None:
    # Elm's old errand used to prepare the post-eight-Johto-badge theater visit.
    # Keep its badge requirement and let Silver's city scene perform the handoff.
    set_ready = words(41, 0x4079, 3, 30, 571)
    badge_checks_size = 19 * 8
    prepare = words(17, 0x410C, 4) + branch(4, 13 + badge_checks_size + len(set_ready))
    prepare += words(17, 0x4079, 3) + branch(4, badge_checks_size + len(set_ready))
    for badge in range(8):
        prepare += words(294, badge, 0x4000, 17, 0x4000, 0)
        prepare += branch(1, 19 * (7 - badge) + len(set_ready))
    prepare += set_ready
    # A saved pre-battle hide flag can come from the previous intro build.
    restore_rival = words(17, 0x40A6, 0) + branch(5, 4) + words(31, 454)
    # Keep branch offsets intact by redirecting the header entry to a new wrapper.
    slot = 15
    previous = script_offset(data, slot)
    struct.pack_into("<i", data, slot * 4, len(data) - (slot + 1) * 4)
    data.extend(prepare + restore_rival)
    data.extend(struct.pack("<Hi", 22, previous - len(data) - 6))


def patch_theater(data: bytearray) -> None:
    # Skip the grunt and Surf reward while preserving the later theater states.
    prepare = words(30, 570, 17, 0x410C, 3) + branch(4, 6) + words(41, 0x410C, 3)
    start = script_offset(data, 13)
    original = bytes.fromhex("11 00 0c 41 01 00")
    call_before(data, start, original, prepare)
    # The former Surf giver now uses his post-event flavor line directly.
    checked_replace(data, script_offset(data, 0) + 8, words(32, 162),
                    bytes.fromhex("2d 00 1d 31 00 35 00 61 00 02 00"))


def patch_burned_tower(data: bytearray) -> None:
    # Older saves can enter with Silver hidden even though the battle is pending.
    reveal = words(32, 454) + branch(0, 8) + words(31, 454, 100, 0)
    call_before(data, script_offset(data, 3), words(609, 96, 20, 2031), reveal)


def patch_beast_release(data: bytearray) -> None:
    # A late visit must not rewind Silver's city or Kimono Girl sequence.
    command = words(41, 0x4079, 2)
    offset = data.index(command, script_offset(data, 0))
    call = struct.pack("<Hi", 26, len(data) - offset - 6)
    checked_replace(data, offset, command, call)
    data.extend(words(17, 0x4079, 2) + branch(4, 6) + command + words(27))


def patch_gym(data: bytearray) -> None:
    # Preserve the dark-floor gimmick and all fall triggers.
    start = script_offset(data, 0)
    end = script_offset(data, 4)
    hide = words(30, 749)
    init = data[start:end]
    if init.count(hide) != 4:
        raise ValueError("Unexpected Morty visibility branches")
    data[start:end] = init.replace(hide, words(31, 749))
    call_before(data, start, words(314, 142, 37, 0x4001), words(30, 583))


def patch_events(path: Path) -> None:
    bgs, objects, warps, coords = parse_zone_event(path.read_bytes())
    kept_objects = [obj for obj in objects if object_fields(obj)[0] not in (9, 12)]
    kept_coords = [coord for coord in coords if coord[0] not in (12, 13)]
    if len(objects) - len(kept_objects) != 2 or len(coords) - len(kept_coords) != 2:
        raise ValueError("Unexpected Dance Theater Rocket event layout")
    path.write_bytes(
        words(len(bgs), 0) + b"".join(map(pack_bg, bgs))
        + words(len(kept_objects), 0) + b"".join(kept_objects)
        + words(len(warps) // 12, 0) + warps
        + words(len(kept_coords), 0) + b"".join(words(*coord) for coord in kept_coords)
    )


def main(directory: Path) -> None:
    for member, patch in ((23, patch_burned_tower), (24, patch_beast_release),
                          (920, patch_city), (922, patch_gym), (928, patch_theater)):
        path = directory / f"2_{member:03}"
        data = bytearray(path.read_bytes())
        patch(data)
        path.write_bytes(data)
    header = directory / "2_695"
    if header.read_bytes() != bytes.fromhex("02 01 00 00 00 01 01 00 00 00 00 79 40 00 00 05 00 00 00 00"):
        raise ValueError("Unexpected Ecruteak Gym level script table")
    # Keep the initializer and remove the elder's automatic ejection script.
    header.write_bytes(bytes.fromhex("02 01 00 00 00 00 00 00 00"))


if __name__ == "__main__":
    mode, target = sys.argv[1:]
    if mode == "events":
        patch_events(Path(target))
    elif mode == "scripts":
        main(Path(target))
    else:
        raise ValueError(f"Unknown Ecruteak patch mode: {mode}")
