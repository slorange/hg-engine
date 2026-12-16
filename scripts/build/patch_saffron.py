"""Preserve Copycat's mimicry and separate her quest from regional travel."""

import struct
import sys
from pathlib import Path

from scripts.build.patch_blackthorn_story import if_equal, jump, redirect_entry
from scripts.build.patch_route42_story import words
from tools.append_scr_seq_script import script_offset

MIND_PLATE_CLAIMED = 1350
HIDE_DOLL = 763


def replace(data: bytearray, pos: int, expected: bytes, body: bytes) -> None:
    if not data.startswith(expected, pos) or len(body) > len(expected):
        raise ValueError(f"Unexpected Saffron script at offset {pos}")
    data[pos:pos + len(body)] = body


def copycat(directory: Path) -> None:
    path = directory / "2_841"
    data = bytearray(path.read_bytes())
    # Preserve the two gender-specific transformation sequences and movements.
    # Skip the original Pass check and use the existing Lost Item branch.
    if script_offset(data, 0) != 92 or not data.startswith(words(669, 479), 119):
        raise ValueError("Unexpected Copycat interaction")
    replace(data, 100, bytes.fromhex("9d02e0010c8011000c8000001c0005ae000000"),
            words(32, MIND_PLATE_CLAIMED) + if_equal(293 - 111) + jump(111, 119))
    # Put the doll in Vermilion when Copycat asks for help.
    replace(data, 138, bytes.fromhex("200018011c0001280000001a00b2000000"),
            words(30, 281, 31, 764) + jump(146, 193))
    replace(data, 233, words(126, 479, 1, 0x800C), jump(233, len(data)))
    data.extend((directory.parent / "copycat_return.bin").read_bytes())
    # The skipped Machine Part quest used to hide the doll in her room.
    init = script_offset(data, 4)
    redirect_entry(data, 4, len(data))
    data.extend(words(32, MIND_PLATE_CLAIMED) + if_equal(4) + words(30, HIDE_DOLL))
    data.extend(jump(len(data), init))
    path.write_bytes(data)

    path = directory / "2_782"
    data = bytearray(path.read_bytes())
    if not data.startswith(words(669, 479), script_offset(data, 2) + 8):
        raise ValueError("Unexpected Fan Club doll owner")
    redirect_entry(data, 2, len(data))
    data.extend((directory.parent / "fan_club_doll.bin").read_bytes())
    path.write_bytes(data)

    # Both speakers use the second line while the doll is missing.
    for member, slot, old_flag in ((827, 2, HIDE_DOLL), (840, 1, 280)):
        path = directory / f"2_{member}"
        data = bytearray(path.read_bytes())
        pos = script_offset(data, slot) + 8
        replace(data, pos, words(32, old_flag) + if_equal(11),
                words(32, MIND_PLATE_CLAIMED, 28) + struct.pack("<Bi", 0, 11))
        path.write_bytes(data)


def main(directory: Path) -> None:
    copycat(directory)
    # Silph guard and Celadon gate guard each have a single unconditional hint.
    for member, slot, flag, skip in ((837, 1, 304, 44), (187, 0, 280, 11)):
        path = directory / f"2_{member}"
        data = bytearray(path.read_bytes())
        replace(data, script_offset(data, slot) + 8, words(32, flag) + if_equal(skip),
                words(45) + bytes([1]) + words(50, 53, 97, 2))
        path.write_bytes(data)

    gym = directory / "2_829"
    data = bytearray(gym.read_bytes())
    replace(data, script_offset(data, 4), words(142, 35, 0x4001), words(31, 753, 2))
    gym.write_bytes(data)


if __name__ == "__main__":
    main(Path(sys.argv[1]))
