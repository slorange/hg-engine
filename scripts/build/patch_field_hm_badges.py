#!/usr/bin/env python3
"""Add collection move users to the direct interactions in script member 146."""

import argparse
import struct
from pathlib import Path

VANILLA_SIZE = 3380
BADGE_CHECKS = ((105, 1), (674, 0), (1327, 2),
                (1873, 15), (2402, 7), (2559, 6))
MOVE_CHECKS = (
    (86, 15), (173, 15),  # Cut
    (649, 249),  # Rock Smash
    (1308, 70), (1398, 70),  # Strength
    (1854, 431), (1973, 431),  # Rock Climb
    (2099, 57),  # Surf
    (2383, 127), (2470, 127),  # Waterfall
    (2540, 250), (2627, 250),  # Whirlpool
    (2701, 29), (2769, 29),  # Headbutt
)
SHARED_FIELD_MOVE_SLOTS = 19
NICKNAME_CHECKS = (189, 742, 1410, 1985, 2111, 2482, 2639, 2785)
# (Native animation offsets, follower action, continuation). Strength has
# no follower opcode in this block. Headbutt's alternate path falls through.
ANIMATIONS = (
    ((220, 249, 278, 307), 0, 357),
    ((783, 818, 853, 882), 1, 938),
    ((1445, 1468, 1491, 1514), None, 1550),
    ((2816, 2845, 2874, 2903, 2980), 4, 2990),
)


def extension(subcommand: int, arg: int) -> bytes:
    return struct.pack("<HBH", 208, subcommand, arg)


def jump(offset: int, target: int) -> bytes:
    return struct.pack("<Hi", 22, target - (offset + 6))


def patch_member(data: bytes, verify: bool = False) -> bytes:
    result = bytearray(data)
    patches = []
    for offset, badge in BADGE_CHECKS:
        patches.append((offset, struct.pack("<HHH", 294, badge, 0x800C),
                        struct.pack("<HHH", 41, 0x800C, 1)))

    # The full move ID occupies three bytes so the new instruction is the
    # same width as CheckMoveInParty, including for moves above ID 255.
    for offset, move in MOVE_CHECKS:
        patches.append((offset, struct.pack("<HHH", 141, 0x800C, move),
                        extension(31, move) + b"\x00"))

    for offset in NICKNAME_CHECKS:
        var = 0x8004 if offset == 742 else 0x800C
        patches.append((offset, struct.pack("<HBH", 199, 0, var), extension(32, var)))

    tail = bytearray()
    for offsets, follower_action, target in ANIMATIONS:
        entry = VANILLA_SIZE + len(tail)
        followup = b"" if follower_action is None else struct.pack("<HHH", 560, follower_action, 0x8005)
        animation = extension(33, 0x8004) + followup
        tail.extend(animation + jump(entry + len(animation), target))
        for offset in offsets:
            original = struct.pack("<HH", 183, 0x8004) + followup
            if offset + len(original) != target:
                original += jump(offset + len(original), target)
            replacement = jump(offset, entry) + original[6:]
            patches.append((offset, original, replacement))

    actual_tail = result[VANILLA_SIZE:]
    if len(result) < VANILLA_SIZE or (actual_tail != tail and (verify or actual_tail)):
        raise ValueError("unexpected shared HM script size or animation extension")
    for offset, original, replacement in patches:
        actual = result[offset:offset + len(original)]
        if actual != replacement and (verify or actual != original):
            raise ValueError(f"unexpected shared HM script bytes at {offset:#x}")
        result[offset:offset + len(original)] = replacement
    result[VANILLA_SIZE:] = tail
    return bytes(result)


def append_cave_flash(data: bytes, script: bytes) -> bytes:
    table_end = 4 * SHARED_FIELD_MOVE_SLOTS
    if struct.unpack_from("<H", data, table_end)[0] != 0xFD13:
        raise ValueError("expected cave Flash at shared field-move slot 19")

    # Several entries point into other scripts. Insert only a table entry
    # so their targets and all relative jumps in the bodies stay intact.
    offsets = struct.unpack_from(f"<{SHARED_FIELD_MOVE_SLOTS}i", data)
    table = struct.pack(f"<{SHARED_FIELD_MOVE_SLOTS}i", *(offset + 4 for offset in offsets))
    flash_offset = len(data) - table_end
    return table + struct.pack("<i", flash_offset) + data[table_end:] + script


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--verify", action="store_true")
    parser.add_argument("--cave-flash", type=Path)
    args = parser.parse_args()
    path = args.directory / "2_146"
    data = path.read_bytes()
    table_end = 4 * SHARED_FIELD_MOVE_SLOTS
    if args.verify and struct.unpack_from("<H", data, table_end + 4)[0] == 0xFD13:
        flash_start = table_end + 4 + struct.unpack_from("<i", data, table_end)[0]
        offsets = struct.unpack_from(f"<{SHARED_FIELD_MOVE_SLOTS}i", data)
        table = struct.pack(f"<{SHARED_FIELD_MOVE_SLOTS}i", *(offset - 4 for offset in offsets))
        data = table + data[table_end + 4:flash_start]
    patched = patch_member(data, args.verify)
    patch_member(patched, verify=True)
    if not args.verify:
        if args.cave_flash:
            patched = append_cave_flash(patched, args.cave_flash.read_bytes())
        path.write_bytes(patched)
    print("Direct field move scripts verified")


if __name__ == "__main__":
    main()
