"""Keep the border guide optional and place the Earth Plate behind Tohjo Falls."""

import sys
from pathlib import Path

from tools.patch_zone_event_t23_azalea import object_fields, pack_object, parse_zone_event, rebuild


def patch(directory: Path) -> None:
    route = directory / "2_028"
    bgs, objects, warps, coords = parse_zone_event(route.read_bytes())
    # The man's ordinary interaction still uses script 1.
    coords.remove([2, 734, 402, 1, 3, 0, 0, 0x408A])
    route.write_bytes(rebuild(bgs, objects, warps, coords))

    room = directory / "2_269"
    bgs, objects, warps, coords = parse_zone_event(room.read_bytes())
    # Keep clear of the radio and the central aisle used by the Celebi event.
    if any(object_fields(obj)[0] == 6 or object_fields(obj)[12:14] == [9, 3] for obj in objects):
        raise ValueError("Tohjo Falls Earth Plate position or object ID already occupied")
    # Match the main cavern's item ball. FieldPickup_FieldRun fixes the reward by flag.
    objects.append(pack_object([6, 87, 0, 0, 1355, 7173, 0, 0, 0, 0, 0, 0, 9, 3], 0))
    room.write_bytes(rebuild(bgs, objects, warps, coords))


if __name__ == "__main__":
    patch(Path(sys.argv[1]))
