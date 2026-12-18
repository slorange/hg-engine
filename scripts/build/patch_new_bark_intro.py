"""Skip the outdoor Lyra/Ethan and Marill scene while advancing the house state."""

import struct
import sys
from pathlib import Path

from tools.patch_scr_seq_t20_mom import find_scrdef_end, script_offset


def main() -> None:
    target = Path(sys.argv[1])
    data = bytearray(target.read_bytes())
    _, script_count = find_scrdef_end(data)
    if script_count != 18:
        raise ValueError(f"Unexpected New Bark script count: {script_count}")

    start = script_offset(data, 3)
    # Preserve the final state of the original scene without moving any objects.
    replacement = bytearray()
    for object_id, hide_flag in ((3, 417), (4, 418)):  # Marill, Lyra/Ethan
        # CheckFlag, then branch over HidePerson and SetFlag if already hidden.
        replacement.extend(
            struct.pack("<HHHBi4H", 32, hide_flag, 28, 1, 8, 101, object_id, 30, hide_flag)
        )
    replacement.extend(struct.pack("<4H", 41, 0x4106, 2, 2))  # SetVar, End
    end = start + len(replacement)
    if data[start:start + 6] != bytes.fromhex("61 02 60 00 63 00"):
        raise ValueError("Unexpected opening commands in New Bark script T20_003")
    data[start:end] = replacement
    # Both house signs use message 35. Only the original player house
    # needs a different label when Mom lives in another city.
    sign = script_offset(data, 7)
    prefix = bytes.fromhex("be 00 00 38 00 02 00 00 39 00 03 3a 00 3b 00 23")
    if not data.startswith(prefix, sign):
        raise ValueError("Unexpected New Bark player house sign")
    entry = len(data)
    struct.pack_into("<i", data, 7 * 4, entry - 8 * 4)
    data.extend(struct.pack("<4HBi", 17, 0x4031, 0, 28, 1, sign - entry - 13))
    data.extend(data[sign + 3:sign + 15] + bytes([37]) + data[sign + 16:sign + 24])
    target.write_bytes(data)
    print(f"Skipped outdoor friend and Marill scene in {target}")


if __name__ == "__main__":
    main()
