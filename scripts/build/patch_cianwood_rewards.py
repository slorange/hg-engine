"""Keep Cianwood's shop and character dialogue while removing obsolete gifts."""

import struct
import sys
from pathlib import Path

from tools.append_scr_seq_script import script_offset


def jump(data: bytearray, offset: int, target: int) -> None:
    struct.pack_into("<Hi", data, offset, 22, target - offset - 6)


def patch_chucks_wife(path: Path) -> None:
    data = bytearray(path.read_bytes())
    # Keep the initial sound, lock and facing, then skip both old reward branches.
    start = script_offset(data, 0) + 8
    if data[start:start + 4] != bytes.fromhex("20 00 64 09"):
        raise ValueError("Unexpected Chuck's wife story check")
    jump(data, start, len(data))
    # Check the Storm Badge, then give pre-battle or post-battle flavor.
    data.extend(bytes.fromhex(
        "26 01 04 00 0c 80 11 00 0c 80 01 00 1c 00 01 0b 00 00 00"
        " 2d 00 00 31 00 35 00 61 00 02 00"
        " 2d 00 05 31 00 35 00 61 00 02 00"
    ))

    # Preserve the Gym-exit congratulations, skipping the entire Fly grant.
    after_win = script_offset(data, 6)
    give = data.index(bytes.fromhex("2d 00 02 29 00 04 80 a5 01"), after_win)
    congratulate = data.index(bytes.fromhex("29 00 16 41 02 00 2d 00 04"), give)
    jump(data, give, congratulate)
    data[congratulate + 8] = 5
    path.write_bytes(data)


def patch_pharmacy(path: Path) -> None:
    data = bytearray(path.read_bytes())
    start = script_offset(data, 0)
    if data[start:start + 4] != bytes.fromhex("20 00 b9 00"):
        raise ValueError("Unexpected Cianwood pharmacy medicine check")
    shop = data.index(bytes.fromhex("49 00 dc 05 60 00 68 00 1e 00 6f 01 2d 00 03"), start)
    jump(data, start, shop)
    path.write_bytes(data)


if __name__ == "__main__":
    directory = Path(sys.argv[1])
    patch_chucks_wife(directory / "2_875")
    patch_pharmacy(directory / "2_881")
