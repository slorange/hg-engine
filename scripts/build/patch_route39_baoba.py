"""Remove Baoba and his Safari Zone introduction from Route 39."""

import struct
import sys
from pathlib import Path

from tools.patch_zone_event_r32_badge import object_fields, pack_bg, parse_zone_event


def main(path: Path) -> None:
    bgs, objects, warps, coords = parse_zone_event(path.read_bytes())
    kept_objects = [obj for obj in objects if object_fields(obj)[:6] != [8, 341, 2, 0, 552, 0]]
    kept_coords = [coord for coord in coords if coord != [3, 278, 171, 1, 3, 0, 0, 0x408F]]
    if len(objects) - len(kept_objects) != 1 or len(coords) - len(kept_coords) != 1:
        raise ValueError("Expected one Baoba actor and one introduction trigger on Route 39")
    path.write_bytes(
        struct.pack("<I", len(bgs)) + b"".join(map(pack_bg, bgs))
        + struct.pack("<I", len(kept_objects)) + b"".join(kept_objects)
        + struct.pack("<I", len(warps) // 12) + warps
        + struct.pack("<I", len(kept_coords))
        + b"".join(struct.pack("<8H", *coord) for coord in kept_coords)
    )


if __name__ == "__main__":
    main(Path(sys.argv[1]))
