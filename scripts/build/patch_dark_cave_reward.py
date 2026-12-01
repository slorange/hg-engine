"""Replace the Dark Cave man's Black Glasses with the Dread Plate."""

import struct
import sys
from pathlib import Path

from tools.append_scr_seq_script import script_offset


def main(path: Path) -> None:
    data = bytearray(path.read_bytes())
    # The existing Bag check and gift both read the item from VAR 0x8004.
    original = struct.pack("<6H", 41, 0x8004, 240, 41, 0x8005, 1)
    reward = data.index(original, script_offset(data, 0))
    struct.pack_into("<H", data, reward + 4, 312)
    path.write_bytes(data)


if __name__ == "__main__":
    main(Path(sys.argv[1]))
