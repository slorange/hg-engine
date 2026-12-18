"""Replace the Route 25 gauntlet Nugget before the Bag check and grant."""

import struct
import sys
from pathlib import Path

NUGGET = 92
ABILITY_PATCH = 1606


def patch_prize(path: Path) -> None:
    data = bytearray(path.read_bytes())
    # Script ID 2, after the prize announcement (message 11).
    start = 8 + struct.unpack_from("<i", data, 4)[0]
    reward = start + 22
    expected = struct.pack("<7H", 41, 0x8004, NUGGET, 41, 0x8005, 1, 127)
    if data[reward:reward + len(expected)] != expected:
        raise ValueError(f"{path}: expected Route 25 single Nugget reward")
    struct.pack_into("<H", data, reward + 4, ABILITY_PATCH)
    path.write_bytes(data)


if __name__ == "__main__":
    patch_prize(Path(sys.argv[1]))
