"""Clear the construction crew from the Cliff Edge Gate passage."""

import struct
import sys
from pathlib import Path

from tools.patch_zone_event_r32_badge import object_fields, pack_bg, parse_zone_event


def main(path: Path) -> None:
    bgs, objects, warps, coords = parse_zone_event(path.read_bytes())
    workers = {(0, 585, 2), (1, 585, 3)}
    kept = []
    for obj in objects:
        fields = object_fields(obj)
        if (fields[0], fields[4], fields[5]) not in workers:
            kept.append(obj)
    if len(objects) - len(kept) != len(workers):
        raise ValueError("Expected two Cliff Edge Gate construction workers")
    path.write_bytes(
        struct.pack("<I", len(bgs)) + b"".join(map(pack_bg, bgs))
        + struct.pack("<I", len(kept)) + b"".join(kept)
        + struct.pack("<I", len(warps) // 12) + warps
        + struct.pack("<I", len(coords))
        + b"".join(struct.pack("<8H", *coord) for coord in coords)
    )


if __name__ == "__main__":
    main(Path(sys.argv[1]))
