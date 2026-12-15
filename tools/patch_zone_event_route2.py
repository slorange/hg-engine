"""Open southern Route 2 to Diglett's Cave. Keep the northern forest bypass gated."""

import sys
from pathlib import Path

from tools.patch_zone_event_t23_azalea import object_fields, parse_zone_event, rebuild


def patch(path: Path) -> None:
    bgs, objects, warps, coords = parse_zone_event(path.read_bytes())
    trees = [obj for obj in objects if object_fields(obj)[1] == 86 and object_fields(obj)[5] == 10000]
    if sorted(tuple(object_fields(obj)[12:14]) for obj in trees) != [(1041, 200), (1041, 210), (1041, 218)]:
        raise ValueError("Unexpected southern Route 2 Cut trees")
    path.write_bytes(rebuild(bgs, [obj for obj in objects if obj not in trees], warps, coords))


if __name__ == "__main__":
    patch(Path(sys.argv[1]))
