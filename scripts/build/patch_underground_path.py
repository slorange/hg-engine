"""Remove only the Power Plant roadblocks from both north-south entrances."""

import sys
from pathlib import Path

from tools.patch_zone_event_t23_azalea import object_fields, parse_zone_event, rebuild


def patch(directory: Path) -> None:
    for member, obj_id, x, z in ((10, 0, 1306, 186), (11, 4, 1309, 266)):
        path = directory / f"2_{member:03d}"
        bgs, objects, warps, coords = parse_zone_event(path.read_bytes())
        matches = []
        for obj in objects:
            fields = object_fields(obj)
            if fields[:2] == [obj_id, 328] and fields[4:6] == [600, 1] and fields[12:] == [x, z]:
                matches.append(obj)
        if len(matches) != 1:
            raise ValueError(f"Expected one Underground Path blocker in {path}")
        objects.remove(matches[0])
        path.write_bytes(rebuild(bgs, objects, warps, coords))


if __name__ == "__main__":
    patch(Path(sys.argv[1]))
