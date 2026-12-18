"""Keep the Celadon conversations and photos independent of phone schedules."""
import struct
import sys
from pathlib import Path

from scripts.build.patch_blackthorn_story import if_equal, jump, message, redirect_entry
from scripts.build.patch_route42_story import words
from tools.patch_zone_event_t23_azalea import pack_object, parse_zone_event, rebuild


def patch_pair(data, start, contact, badges, flags, done, first_slot, scene, photos):
    # Preserve the photo return and Cameron logic before the phone check.
    if data[start:start+6] != words(147, contact, 0x4001):
        raise ValueError("Unexpected Celadon leader schedule")
    leader, partner = flags
    show = words(31, leader, 32, done) + if_equal(6) + words(31, partner, 2, 30, partner, 2)
    hide = start + 25 * len(badges) + len(show)
    pos = start
    for badge in badges:
        data[pos:pos+25] = words(294, badge, 0x800C, 17, 0x800C, 1) + if_equal(6) + jump(pos+19, hide)
        pos += 25
    data[pos:hide+10] = show + words(30, leader, 30, partner, 2)

    # Either speaker starts the original scene. Afterward only the leader
    # stays on reentry, but the partner can still be addressed until then.
    for slot, msg in enumerate(photos, first_slot):
        followup = data.index(words(73, 1500, 96, 104) + message(msg))
        pos = len(data)
        redirect_entry(data, slot, pos)
        data.extend(words(32, done) + if_equal(6) + jump(pos+11, scene) + jump(pos+17, followup))


def patch_scripts(root):
    path = root / "2_785"
    city = bytearray(path.read_bytes())
    scene = city.index(words(73, 1500, 96, 41, 0x4005, 1))
    patch_pair(city, 149, 28, (11, 5), (605, 737), 1346, 16, scene, (24, 29))
    end = city.index(message(18) + words(50, 53, 97, 2), scene) + 7
    city[end:end+8] = words(30, 1346, 97, 2)
    path.write_bytes(city)

    path = root / "2_792"
    shop = bytearray(path.read_bytes())
    scene = shop.index(words(73, 1500, 96, 94, 3))
    patch_pair(shop, 47, 18, (0, 12), (608, 738), 1347, 5, scene, (10, 15))
    for msg, prefix in ((5, b""), (8, words(41, 0x4004, 1))):
        pos = shop.index(prefix + message(msg), scene)
        reply = message(msg) + words(50, 53, 30, 1347, 97, 2)
        shop[pos:pos+len(reply)] = reply
    path.write_bytes(shop)

    # Keep the office init, drop the friend positioning and automatic scene.
    header = root / "2_571"
    if header.read_bytes() != bytes.fromhex("0209000000030c0000000101000000002c4100000b000000"):
        raise ValueError("Unexpected Game Freak triggers")
    header.write_bytes(words(0x902, 0, 0, 0))
    path = root / "2_798"
    office = bytearray(path.read_bytes())
    pos = office.index(words(294, 15, 0x800C), 592)
    office[pos:pos+6] = jump(pos, office.index(words(669, 502, 0x800C), pos))
    path.write_bytes(office)

    # Query the live scaled clock instead of the field time cache.
    path = root / "2_800"
    room = bytearray(path.read_bytes())
    pos = room.index(words(379, 0x4000))
    day = room.index(message(1) + words(50), pos)
    night = room.index(message(2) + words(41, 0x8004), day)
    check = struct.pack("<HBH", 208, 40, 0) + words(17, 0x800C, 1)
    room[pos:pos+24] = check + if_equal(night-pos-18) + jump(pos+18, day)
    path.write_bytes(room)


def patch_roof(path):
    bgs, objects, warps, coords = parse_zone_event(path.read_bytes())
    if len(objects) != 1:
        raise ValueError("Unexpected Celadon rooftop objects")
    # Land 331 has a 0x1234 header before the tiles. The east aisle is x=15.
    objects.append(pack_object([1, 87, 0, 0, 1348, 3, 0, 0, 0, 0, 0, 0, 15, 1], 0))
    path.write_bytes(rebuild(bgs, objects, warps, coords))


if __name__ == "__main__":
    mode, directory = sys.argv[1:]
    if mode == "scripts":
        patch_scripts(Path(directory))
    elif mode == "events":
        patch_roof(Path(directory) / "2_336")
    else:
        raise ValueError(mode)
