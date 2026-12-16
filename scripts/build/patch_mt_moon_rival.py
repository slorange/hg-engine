"""Place Silver between the Route 3 exit and the rest of Mt. Moon."""

import sys
from pathlib import Path

from tools.patch_zone_event_t23_azalea import object_fields, pack_object, parse_zone_event, rebuild


def patch(path: Path) -> None:
    bgs, objects, warps, coords = parse_zone_event(path.read_bytes())
    silver = object_fields(objects[0])
    if silver != [0, 148, 16, 0, 604, 0, 2, 0, 0, 0, 0, 0, 10, 4] or coords:
        raise ValueError("Unexpected Mt. Moon rival layout")
    silver[2], silver[5] = 0, 1
    silver[12:14] = [7, 3]
    objects[0] = pack_object(silver, 0)
    # Leave all six warp tiles clear. Walking adjacent from either side
    # starts the same encounter, including when approaching via the square.
    for x, z in ((6, 3), (8, 3), (7, 2), (7, 4)):
        coords.append([1, x, z, 1, 1, 0, 0, 0x40F5])
    path.write_bytes(rebuild(bgs, objects, warps, coords))


if __name__ == "__main__":
    patch(Path(sys.argv[1]))
