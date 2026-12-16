"""Retire Oak's gifts without interrupting the Embedded Tower quest."""

import struct
import sys
from pathlib import Path

from tools.append_scr_seq_script import script_offset


def replace(data, offset, expected, body):
    prefix = bytes.fromhex(expected)
    if data[offset:offset + len(prefix)] != prefix:
        raise ValueError(f"Unexpected Pallet story script at {offset}")
    data[offset:offset + len(body)] = body


def main(directory: Path):
    # Groom once per day at any hour. Only offer Blue's number on a
    # follow-up visit so declining the number never blocks grooming.
    daisy = directory / "2_738"
    data = bytearray(daisy.read_bytes())
    gate = struct.pack("<3HBi", 32, 2728, 28, 0, 97 - 25)
    gate += struct.pack("<4HBi", 17, 0x4122, 7, 28, 1, 59 - 38)
    gate += struct.pack("<Hi", 22, 48 - 44)
    replace(data, 14, "ea 01 22 41 11 00 22 41 07 00 1c 00 01 1c 00 00 00 "
            "0a 02 0c 80 11 00 0c 80 0f 00 1c 00 01 26 00 00 00", gate)
    # Already registered Blue: use the normal family dialogue.
    replace(data, 71, "1c 00 01 d1 ff ff ff", struct.pack("<HBi", 28, 1, 48 - 78))
    replace(data, 97, "2d 00 01", b"")
    daisy.write_bytes(data)

    lab = bytearray((directory / "2_740").read_bytes())
    red = bytearray((directory / "2_107").read_bytes())
    # Red's victory subroutine used to reveal the balls. Start Mr. Pokémon's
    # orb event directly, checking its own state so rematches never reset it.
    replace(red, 81, "11 00 31 41 00 00 1d 00 01 40 00 00 00",
            struct.pack("<HH", 17, 0x40F9))
    replace(red, 158, "29 00 31 41 01 00 1f 00 fe 02 1f 00 00 03 1f 00 ff 02 1b 00",
            struct.pack("<7H", 41, 0x40F9, 1, 41, 0x4131, 6, 27))

    # On entry hide all three balls. Old saves between Red and starter
    # selection (states 1 and 2) still need the orb event enabled.
    transition = (
        struct.pack("<6H", 30, 766, 30, 767, 30, 768)
        + struct.pack("<4HBi", 17, 0x4131, 0, 28, 1, 19)  # no Red victory
        + struct.pack("<4HBi", 17, 0x40F9, 0, 28, 5, 6)  # already started
        + struct.pack("<4H", 41, 0x40F9, 1, 2)
    )
    replace(lab, script_offset(lab, 10), "11 00 31 41 03 00", transition)
    # Keep the greeting, badge commentary, Dex evaluation and photo. Go
    # straight to the orb checks after locking, skipping both gift branches.
    start = script_offset(lab, 0) + 8
    replace(lab, start, "11 00 96 40 02 00", struct.pack("<Hi", 22, 333 - start - 6))
    replace(lab, 333, "11 00 f9 40 07 00", b"")
    replace(lab, 372, "20 00 85 01 1c 00 01 33 00 00 00", struct.pack("<Hi", 22, 5))
    for slot in (6, 7, 8, 9):
        replace(lab, script_offset(lab, slot), "61 02" if slot == 6 else "11 00 31 41",
                struct.pack("<H", 2))

    # Keep only the transition entries, dropping the automatic starter
    # scene and Viridian's pending Rock Climb phone call on existing saves.
    for member, slot, variable, event in ((513, 11, 0x4131, 7), (514, 9, 0x4096, 12)):
        path = directory / f"2_{member}"
        header = path.read_bytes()
        if header != struct.pack("<BH2xBIx4Hx", 2, slot, 1, 1, variable, 1, event, 0):
            raise ValueError(f"Unexpected level script {member}")
        path.write_bytes(header[:3] + bytes(5))
    (directory / "2_740").write_bytes(lab)
    (directory / "2_107").write_bytes(red)


if __name__ == "__main__":
    main(Path(sys.argv[1]))
