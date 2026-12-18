"""Check the original Olivine fisherman and both sides of his doorway."""
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from tools.patch_zone_event_t23_azalea import object_fields, parse_zone_event


def verify(house: bytes, city: bytes) -> None:
    _, people, exits, _ = parse_zone_event(house)
    _, outside, doors, _ = parse_zone_event(city)
    if len(people) != 1 or object_fields(people[0]) != [0, 347, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 5, 5]:
        raise ValueError("Expected the original Olivine fisherman on script 1")
    if exits != struct.pack("<6H", 4, 8, 77, 4, 0, 0) or struct.unpack_from("<4H", doors, 48) != (273, 247, 230, 0):
        raise ValueError("Unexpected Olivine fishing house warps")
    if any(object_fields(o)[12:] in ([273, 247], [273, 248]) for o in outside):
        raise ValueError("Olivine fishing house entrance blocked")


if __name__ == "__main__":
    path = Path(sys.argv[1])
    verify(path.read_bytes(), path.with_name("2_074").read_bytes())
    print("Olivine fishing house and doorway OK")
