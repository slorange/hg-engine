"""Separate the Blackthorn Gym, Dragon Shrine trial, and Silver's Den battle."""

import struct
import sys
from pathlib import Path

from scripts.build.patch_olivine_story import write_events
from scripts.build.patch_route42_story import words
from tools.append_scr_seq_script import script_offset
from tools.patch_zone_event_r32_badge import object_fields, parse_zone_event

DEN_BATTLE_STATE = 0x415E
FLAG_GAME_CLEAR = 2404


def jump(source: int, target: int) -> bytes:
    return struct.pack("<Hi", 22, target - source - 6)


def if_equal(skip: int) -> bytes:
    return struct.pack("<HBi", 28, 1, skip)


def message(index: int) -> bytes:
    return struct.pack("<HB", 45, index)


def redirect_entry(data: bytearray, slot: int, destination: int) -> None:
    struct.pack_into("<i", data, slot * 4, destination - slot * 4 - 4)


def patch_city(path: Path) -> None:
    data = bytearray(path.read_bytes())
    load = script_offset(data, 5)
    if load != script_offset(data, 4) or data[load:load + 6] != words(17, 0x40C4, 1):
        raise ValueError("Unexpected Blackthorn map initializer")
    entry = len(data)
    blocked = words(31, 514, 30, 515)
    admitted = words(30, 514, 31, 515)
    data.extend(words(294, 7, 0x800C, 17, 0x800C, 1) + if_equal(len(blocked) + 6))
    data.extend(blocked)
    data.extend(jump(len(data), load))
    data.extend(admitted)
    data.extend(jump(len(data), load))
    for slot in (4, 5):
        redirect_entry(data, slot, entry)
    path.write_bytes(data)


def patch_den(path: Path) -> None:
    data = bytearray(path.read_bytes())
    load = script_offset(data, 2)
    if data[load:load + 4] != words(32, 393):
        raise ValueError("Unexpected Dragon's Den map initializer")
    for phase in (1, 2):
        compare = data.index(words(17, 0x40FC, phase), load)
        struct.pack_into("<H", data, compare + 2, DEN_BATTLE_STATE)

    # Keep the old completion write for callers outside the Den.
    finish = data.index(words(41, 0x40FC, 2, 41, 0x4119, 1), script_offset(data, 4))
    data[finish:finish + 6] = jump(finish, len(data))
    data.extend(words(41, DEN_BATTLE_STATE, 2, 41, 0x40FC, 2))
    data.extend(jump(len(data), finish + 6))

    prepare_battle = words(41, DEN_BATTLE_STATE, 1, 31, 736)
    wait_for_champion = words(41, DEN_BATTLE_STATE, 0, 30, 736)
    champion_check = words(32, FLAG_GAME_CLEAR) + if_equal(len(wait_for_champion) + 6)
    pending = len(champion_check) + len(wait_for_champion) + 6 + len(prepare_battle) + 6
    legacy_check = words(17, 0x40FC, 2) + if_equal(pending)
    entry = len(data)
    data.extend(words(17, DEN_BATTLE_STATE, 2) + if_equal(len(legacy_check) + pending))
    data.extend(legacy_check)
    data.extend(champion_check)
    data.extend(wait_for_champion)
    data.extend(jump(len(data), load))
    data.extend(prepare_battle)
    data.extend(jump(len(data), load))
    data.extend(words(41, DEN_BATTLE_STATE, 2, 30, 736))
    data.extend(jump(len(data), load))
    redirect_entry(data, 2, entry)

    # A save can already have the coordinate trigger armed from an earlier build.
    battle = script_offset(data, 4)
    if data[battle:battle + 4] != words(609, 96):
        raise ValueError("Unexpected Dragon's Den battle entry")
    redirect_entry(data, 4, len(data))
    blocked = words(41, DEN_BATTLE_STATE, 0, 2)
    data.extend(words(32, FLAG_GAME_CLEAR) + if_equal(len(blocked)) + blocked)
    data.extend(jump(len(data), battle))

    # Keep Clair's photo interaction and skip the Pokégear registration branch.
    phone = script_offset(data, 3) + 8
    if data[phone:phone + 6] != words(147, 27, 0x4001):
        raise ValueError("Unexpected Clair phone-number check")
    photo = data.index(message(29) + words(746, 748, 0x800C), phone)
    data[phone:phone + 6] = jump(phone, photo)
    path.write_bytes(data)


def patch_shrine(path: Path) -> None:
    data = bytearray(path.read_bytes())
    legacy_quiz = script_offset(data, 3)
    questions = data.index(message(0) + words(41, 0x8004, 0) + message(1), legacy_quiz)
    success = data.index(bytes.fromhex("be 00 00") + message(6) + words(53), questions)
    finish = words(50, 53, 97, 2)
    collected = message(33) + finish
    full = message(34) + finish
    grant = words(20, 2033, 30, 1357, 53) + collected
    offer = words(41, 0x8004, 311, 41, 0x8005, 1, 127, 0x8004, 0x8005, 0x800C, 17, 0x800C, 0)

    # Preserve the original menu and incorrect-answer branches. Redirect only its successful exit.
    passed = len(data)
    data[success:success + 6] = jump(success, passed)
    data.extend(words(30, 234) + message(6) + words(50, 53))
    reward = len(data)
    data.extend(offer + if_equal(len(grant)) + grant + full)
    entry = len(data)
    intro = message(0) + words(50)
    data.extend(words(73, 1500, 96, 104, 32, 1357) + if_equal(11 + len(intro) + 6))
    data.extend(words(32, 234) + struct.pack("<HBi", 28, 1, reward - (len(data) + 11)))
    data.extend(intro)
    data.extend(jump(len(data), questions + len(message(0))))
    data.extend(collected)
    redirect_entry(data, 0, entry)
    path.write_bytes(data)


def remove_legacy_frame_script(path: Path, expected: str) -> None:
    header = path.read_bytes()
    if header != bytes.fromhex(expected):
        raise ValueError(f"Unexpected map header {path}")
    load = header[:5] if header[0] == 2 else header[5:10]
    path.write_bytes(load + bytes(3))


def patch_events(path: Path, object_id: int, coord_id: int | None = None) -> None:
    bgs, objects, warps, coords = parse_zone_event(path.read_bytes())
    kept = [obj for obj in objects if object_fields(obj)[0] != object_id]
    triggers = [coord for coord in coords if coord[0] != coord_id]
    if len(kept) != len(objects) - 1 or len(triggers) != len(coords) - (coord_id is not None):
        raise ValueError(f"Unexpected Dragon's Den event layout in {path}")
    if coord_id is not None:
        if len(triggers) != 1 or (triggers[0][0], triggers[0][6], triggers[0][7]) != (5, 1, 0x40FC):
            raise ValueError("Unexpected Silver double battle trigger")
        triggers[0][7] = DEN_BATTLE_STATE
    write_events(path, bgs, kept, warps, triggers)


if __name__ == "__main__":
    mode, target = sys.argv[1:]
    folder = Path(target)
    if mode == "scripts":
        patch_city(folder / "2_941")
        patch_den(folder / "2_111")
        patch_shrine(folder / "2_112")
        remove_legacy_frame_script(folder / "2_714", "02 06 00 00 00 01 01 00 00 00 00 7b 40 01 00 08 00 00 00 00")
        remove_legacy_frame_script(folder / "2_373", "01 06 00 00 00 02 05 00 00 00 00 c3 40 00 00 04 00 00 00 00")
    elif mode == "events":
        patch_events(folder / "2_239", 6, 1)
        patch_events(folder / "2_259", 3)
    else:
        raise ValueError(f"Unknown Blackthorn patch mode: {mode}")
