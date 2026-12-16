"""Check original entry points after all guru, ferry and story patches."""

import sys
from pathlib import Path

from tools.append_scr_seq_script import find_scrdef_end, script_offset


def verify(original: bytes, current: bytes, member: int) -> None:
    _, count = find_scrdef_end(original)
    _, total = find_scrdef_end(current)
    extra = 2 if member == 257 else 1  # Route 44 also adds the ferry.
    if total != count + extra:
        raise ValueError(f"Member {member}: expected {count + extra} entries, got {total}")
    # The table grows by one word per new script. Original entries can be
    # out of order or share code, so compare each target independently.
    for slot in range(count):
        expected = script_offset(original, slot) + 4 * extra
        actual = script_offset(current, slot)
        if actual != expected:
            raise ValueError(f"Member {member}, script {slot + 1}: expected offset {expected}, got {actual}")
    if script_offset(current, count) != len(original) + 4 * extra:
        raise ValueError(f"Member {member}: guru must follow the entire original script bank")


if __name__ == "__main__":
    directory = Path(sys.argv[1])
    for member in (199, 215, 216, 232, 237, 257, 741, 776, 807, 911):
        name = f"2_{member}"
        verify((directory.parent / "a012_vanilla" / name).read_bytes(),
               (directory / name).read_bytes(), member)
    print("Fishing Guru script layouts verified on all 10 maps")
