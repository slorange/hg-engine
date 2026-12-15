"""Announce the roaming Unown from the underground landing scene."""

import struct
import sys
from pathlib import Path

from tools.append_scr_seq_script import script_offset


def main() -> None:
    path = Path(sys.argv[1])
    data = bytearray(path.read_bytes())
    # Slot 0 animates the player dropping from above. Hook its landing
    # sound after WaitMovement and the camera effect, before the NPC scene.
    landing = bytes.fromhex("5f 00 31 02 00 00 01 00 01 00 08 00 49 00 46 06 20 00 11 01")
    start = script_offset(data, 0)
    position = data.index(landing, start, start + 0x40) + 12
    notice = Path("build/alph_roamer_notice.bin").read_bytes()
    struct.pack_into("<HiH", data, position, 26, len(data) - position - 6, 0)
    path.write_bytes(data + notice)


if __name__ == "__main__":
    main()
