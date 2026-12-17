"""Keep the Aqua side quest independent of travel and Brock independent of calls."""

import struct
import sys
from pathlib import Path

from scripts.build.patch_blackthorn_story import if_equal, jump, message, redirect_entry
from scripts.build.patch_route42_story import words
from tools.append_scr_seq_script import script_offset
from tools.patch_zone_event_t23_azalea import object_fields, parse_zone_event, rebuild

QUEST = 0x40CB
ABILITY_PATCH = 1606


def put(data, pos, prefix, body):
    if not data.startswith(prefix, pos) or pos + len(body) > len(data):
        raise ValueError(f"Unexpected Vermilion script at {pos}")
    data[pos:pos + len(body)] = body


def brock(data):
    # Preserve the photo return hook at the start of the map initializer.
    phone = words(147, 33, 0x4001)
    put(data, 31, phone, words(294, 8, 0x4002, 17, 0x4002, 1) + if_equal(6)
        + words(30, 610, 2, 31, 610, 2))
    # The native trade and photo bodies retain their party and album checks.
    # After the trade, keep the Thunder Fang follow-up for this visit.
    put(data, 272, phone, words(32, 357) + if_equal(526 - 283) + jump(283, 658))
    put(data, 701, if_equal(838 - 708), if_equal(539 - 708))


def deck(data):
    # 0 = fresh save, 7 = a previous crossing automatically marked complete.
    # Start at 1 so neither the hallway collision (0) nor B1F blockade (2)
    # fires. Keep progress across trips, including 6 = reward collected.
    init = script_offset(data, 7)
    if not data.startswith(words(32, 235), init):
        raise ValueError("Unexpected Aqua deck initializer")
    redirect_entry(data, 7, len(data))
    data.extend(words(30, 533, 17, QUEST, 0) + if_equal(15))
    data.extend(words(17, QUEST, 7) + if_equal(2) + words(2))
    data.extend(words(41, QUEST, 1, 31, 534, 31, 535, 31, 538, 2))
    put(data, 285, words(41, QUEST, 7), words(0, 0, 0))


def captain(data):
    # During hide-and-seek keep his clue. Otherwise tell the Plate story.
    # Retire the entire Earth Badge, daily flag, Plate and Nugget sequence.
    clue = message(5) + words(50, 53, 97, 2)
    hint = message(7) + words(50, 53, 97, 2)
    start = script_offset(data, 0) + 8
    end = script_offset(data, 1)
    body = words(17, QUEST, 4) + if_equal(len(hint)) + hint + clue
    put(data, start, words(17, QUEST, 6), body.ljust(end - start, b"\0"))


def sleeping_sailor(data):
    # The two approach directions have separate victory paths. Flag 538
    # retires both sailors, so neither path needs to rewind the girl's quest.
    for pos in (139, 250):
        put(data, pos, words(41, QUEST, 3, 101, 0, 30, 538), words(0, 0, 0))


def grandfather(data):
    # Only hide the reunited pair after a successful grant. On a full Bag,
    # leave stage 5 intact and let the player retry by speaking to Grandpa.
    put(data, 18, words(17, QUEST, 7), words(17, QUEST, 6))
    put(data, 189, words(41, 0x8004, 233), words(41, 0x8004, ABILITY_PATCH))
    # No destination-specific arrival announcement or trainer roster change.
    put(data, 232, words(30, 554), words(53, 97, 2))
    put(data, 265, jump(265, 226), words(97, 2))
    talk = script_offset(data, 0)
    redirect_entry(data, 0, len(data))
    data.extend(words(17, QUEST, 5) + if_equal(6) + jump(len(data) + 13, talk))
    data.extend(words(73, 1500, 96, 104))
    data.extend(jump(len(data), 189))


def scripts(directory):
    for member, patch in [(5, brock), (156, deck), (157, captain),
                          (158, sleeping_sailor), (161, grandfather)]:
        path = directory / f"2_{member:03}"
        data = bytearray(path.read_bytes())
        patch(data)
        path.write_bytes(data)

    # Keep the first ticket check, then share the regular Olivine roster.
    path = directory / "2_152"
    data = bytearray(path.read_bytes())
    put(data, 495, words(30, 556, 30, 555), jump(495, 734))
    path.write_bytes(data)


def events(path):
    # The duty sailor can ask for help in either direction. He leaves when
    # his sleeping colleague does, independently of the passenger trainers.
    bgs, objects, warps, coords = parse_zone_event(path.read_bytes())
    sailor = bytearray(objects[1])
    if object_fields(sailor)[4:6] != [554, 1]:
        raise ValueError("Unexpected Aqua duty sailor")
    struct.pack_into("<H", sailor, 8, 538)
    objects[1] = bytes(sailor)
    path.write_bytes(rebuild(bgs, objects, warps, coords))


if __name__ == "__main__":
    {"scripts": scripts, "events": events}[sys.argv[1]](Path(sys.argv[2]))
