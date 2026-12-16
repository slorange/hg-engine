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
    # Movement commands are read directly as halfwords, unlike script bytes.
    # Keep both new lists on word boundaries like the original approach.
    exit_offset = len(win)
    win += words(94, 4) + bytes(4) + depart
    result = words(220, 0x800C, 17, 0x800C, 0, 28) + struct.pack("<Bi", 1, len(win))
    exit_move = tail + len(result) + exit_offset
    body = result + win + loss
    # Mom hides this actor on both new and existing saves. Spawn him only
    # during the encounter before the original SetOWPosition command.
    position = data.index(words(339, 4, 583, 0, 0x4001, 2), start, tail)
    spawn = tail + len(body)
    # The crossing is x=575 on all four rows. After the player turns east,
    # ApplyMovement prepares the follower for scripted movement. Wait until
    # both steps finish before showing Silver on the same row.
    reposition = words(94, 253) + bytes(4) + words(95)
    check_row = words(18, 0x8003, 0x4001, 28) + struct.pack("<Bi", 5, len(reposition))
    check_tile = words(106, 253, 0x8002, 0x8003, 17, 0x8002, 576, 28)
    check_tile += struct.pack("<Bi", 5, len(check_row) + len(reposition)) + check_row + reposition
    body += words(729, 0x800C, 17, 0x800C, 1, 28) + struct.pack("<Bi", 5, len(check_tile))
    body += check_tile
    follower_move = tail + len(body) - len(reposition)
    body += words(31, 412, 100, 4) + data[position:position + 12]
    body += struct.pack("<Hi", 22, position + 12 - (tail + len(body) + 6))
    struct.pack_into("<Hi", data, position, 22, spawn - position - 6)
    # Face east even when entering town from Route 29, then let Silver
    # retrace the seven steps east after battle.
    body += bytes(-(tail + len(body)) % 4)
    reaction = data.index(words(94, 255), start, position)
    struct.pack_into("<i", data, reaction + 4, tail + len(body) - reaction - 8)
    body += words(3, 1, 75, 1, 254, 0)
    body = bytearray(body)
    struct.pack_into("<i", body, exit_move - tail + 4, tail + len(body) - exit_move - 8)
    body += words(15, 7, 254, 0)
    struct.pack_into("<i", body, follower_move - tail + 4, tail + len(body) - follower_move - 8)
    body += words(14, 2, 3, 1, 254, 0)
    if tail + len(body) > limit:
        raise ValueError("Cherrygrove ending overlaps the approach")
    data[tail:limit] = body.ljust(limit - tail, b"\0")
    path.write_bytes(data)


if __name__ == "__main__":
    patch(Path(sys.argv[1]))
