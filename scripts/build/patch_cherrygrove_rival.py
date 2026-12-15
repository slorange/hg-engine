"""Restore Silver on the Route 29 crossing without advancing the intro."""

import struct
import sys
from pathlib import Path

from tools.append_scr_seq_script import script_offset


def words(*values):
    return struct.pack(f"<{len(values)}H", *values)


def patch(path: Path):
    data = bytearray(path.read_bytes())
    start = script_offset(data, 3)
    end = script_offset(data, 4)
    # Preserve the approach from Route 29 and the three starter branches.
    # Use normal rival battle rules instead of the special no-blackout fight.
    for trainer in (495, 496, 497):
        battle = data.index(words(213, trainer, 0, 1), start, end)
        data[battle + 6] = 0
    tail = data.index(words(220, 0x800C, 20, 2070), start, end)
    # Keep the original approach movement, referenced from before the battle.
    approach = data.index(words(94, 4), start, tail)
    limit = approach + 8 + struct.unpack_from("<i", data, approach + 4)[0]
    if data[limit:limit + 8] != words(14, 7, 254, 0):
        raise ValueError("Unexpected Cherrygrove rival approach")

    # No Trainer Card scene, FLAG_MET_PASSERBY_BOY or New Bark scene writes.
    win = words(20, 2070) + struct.pack("<HB", 45, 14) + words(50, 53)
    depart = words(95, 101, 4, 30, 412, 20, 2071, 41, 0x415F, 1, 97, 2)
    loss = words(101, 4, 30, 412, 219, 97, 2)
    # Retrace the seven steps east, away from the player.
    win += words(94, 4) + struct.pack("<i", len(depart) + len(loss)) + depart
    result = words(220, 0x800C, 17, 0x800C, 0, 28) + struct.pack("<Bi", 1, len(win))
    body = result + win + loss + words(15, 7, 254, 0)
    # Mom hides this actor on both new and existing saves. Spawn him only
    # during the encounter before the original SetOWPosition command.
    position = data.index(words(339, 4, 583, 0, 0x4001, 2), start, tail)
    spawn = tail + len(body)
    body += words(31, 412, 100, 4) + data[position:position + 12]
    body += struct.pack("<Hi", 22, position + 12 - (tail + len(body) + 6))
    struct.pack_into("<Hi", data, position, 22, spawn - position - 6)
    # Face east even when entering town from Route 29.
    reaction = data.index(words(94, 255), start, position)
    struct.pack_into("<i", data, reaction + 4, tail + len(body) - reaction - 8)
    body += words(3, 1, 75, 1, 254, 0)
    if tail + len(body) > limit:
        raise ValueError("Cherrygrove ending overlaps the approach")
    data[tail:limit] = body.ljust(limit - tail, b"\0")
    path.write_bytes(data)


if __name__ == "__main__":
    patch(Path(sys.argv[1]))
