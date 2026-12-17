#!/usr/bin/env python3
"""Verify the indoor Route 12 guru and the clear doorway outside."""
import struct
import sys
from pathlib import Path

ROD_GURU_OBJECT_ID = 0
ROD_GURU_X = 5
ROD_GURU_Z = 5
ROD_GURU_SCRIPT_ID = 1
SPRITE_FISHING_2 = 347


def main(argv: list[str]) -> int:
    if len(argv) != 2:
        print(f"usage: {argv[0]} <build/a032/2_485>", file=sys.stderr)
        return 1

    data = Path(argv[1]).read_bytes()
    pos = 0
    bg = struct.unpack_from("<I", data, pos)[0]
    pos += 4 + bg * 20
    n = struct.unpack_from("<I", data, pos)[0]
    pos += 4

    found = False
    for _ in range(n):
        f = struct.unpack_from("<14H", data, pos)
        pos += 32
        if f[0] == ROD_GURU_OBJECT_ID:
            found = True
            if (
                f[1] != SPRITE_FISHING_2
                or f[2] != 17
                or f[3] != 0
                or f[5] != ROD_GURU_SCRIPT_ID
                or f[6] != 3
                or f[12] != ROD_GURU_X
                or f[13] != ROD_GURU_Z
            ):
                raise SystemExit(
                    f"FAIL: id={ROD_GURU_OBJECT_ID} @({f[12]},{f[13]}) "
                    f"scr={f[5]} face={f[6]} expected scr={ROD_GURU_SCRIPT_ID} "
                    f"face=3 @({ROD_GURU_X},{ROD_GURU_Z})"
                )
            print(f"OK: obj {ROD_GURU_OBJECT_ID} script={f[5]} @({f[12]},{f[13]})")

    if not found:
        raise SystemExit(f"FAIL: object id {ROD_GURU_OBJECT_ID} not found")
    outside = Path(argv[1]).with_name("2_017").read_bytes()
    pos = 4 + struct.unpack_from("<I", outside)[0] * 20
    for i in range(struct.unpack_from("<I", outside, pos)[0]):
        if struct.unpack_from("<HH", outside, pos + 4 + i * 32 + 24) == (1429, 319):
            raise SystemExit("Route 12 fishing house entrance blocked")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
