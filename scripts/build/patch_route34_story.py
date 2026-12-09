"""Skip the Day Care introduction and change the Route 34 sisters' reward."""

import struct
import sys
from pathlib import Path

from scripts.build.patch_route30_story import replace_entry
from tools.append_scr_seq_script import script_offset
from tools.patch_zone_event_r32_badge import object_fields, pack_bg, parse_zone_event


def patch_daycare_training(path: Path, pickup: bytes) -> None:
    data = bytearray(path.read_bytes())

    def jump(source: int, target: int) -> bytes:
        return struct.pack("<Hi", 22, target - source - 6)

    def jump_if_equal(source: int, target: int) -> bytes:
        return struct.pack("<HBi", 28, 1, target - source - 7)

    # Both deposit branches already buffer the newly deposited Pokémon's name.
    for normal_message in (23, 41):
        cry = struct.pack("<3H", 76, 0x8001, 0)
        deposit_message = cry + struct.pack("<HB", 45, normal_message)
        if data.count(deposit_message) != 1:
            raise ValueError(f"{path}: expected one deposit message {normal_message}")
        source = data.index(deposit_message)
        target = len(data)
        data[source:source + len(cry)] = jump(source, target)
        data.extend(struct.pack("<2H", 146, 6))  # Register the Day-Care Man.
        data.extend(cry)
        data.extend(struct.pack("<HBH2H", 208, 35, normal_message, 47, 0x8002))
        data.extend(jump(len(data), source + len(deposit_message)))

    # The former Egg call subscription now ends with a normal acknowledgement.
    subscription = data.index(bytes.fromhex("be 00 00 84 00 0d 0e ea 02"))
    acknowledgement = len(data)
    data[subscription:subscription + 6] = jump(subscription, acknowledgement)
    data.extend(struct.pack("<HB4H", 45, 15, 50, 53, 97, 2))

    # Redirect the pending-egg branch to the pickup menu. The reused phone
    # trigger belongs to IV training, so neither egg branch should clear it.
    if data[0x86:0x89] != bytes.fromhex("95 00 05") or data[0x94:0x9A] != bytes.fromhex("95 00 05 2d 00 01"):
        raise ValueError(f"{path}: unexpected pending-egg branches")
    data[0x86:0x89] = struct.pack("<HB", 190, 7)
    data[0x94:0x9A] = jump(0x94, len(data))
    data.extend(pickup)

    # Let a full party reach the normal selection, quote, and funds checks.
    if data[0x498:0x4A9] != bytes.fromhex("4c 01 0c 80 11 00 0c 80 06 00 1c 00 01 33 01 00 00"):
        raise ValueError(f"{path}: unexpected withdrawal party-size check")
    data[0x498:0x49E] = jump(0x498, 0x4A9)

    # Run the native retrieval before the fee is deducted. Its species result
    # is zero if neither destination can receive the Pokémon.
    retrieve = bytes.fromhex("69 01 02 80 01 80")
    if data[0x566:0x56C] != retrieve:
        raise ValueError(f"{path}: unexpected retrieval command")
    data[0x566:0x56C] = jump(0x566, len(data))
    data.extend(struct.pack("<3H", 41, 0x800A, 34))
    data.extend(struct.pack("<2H", 332, 0x800C))  # GetPartyCount
    data.extend(struct.pack("<3H", 17, 0x800C, 6))
    # Skip over the party branch and set the PC receipt only for a full party.
    branch = len(data)
    data.extend(jump_if_equal(branch, branch + 7 + 6))
    data.extend(jump(len(data), len(data) + 12))
    data.extend(struct.pack("<3H", 41, 0x800A, 57))
    data.extend(retrieve)
    data.extend(struct.pack("<3H", 17, 0x8002, 0))
    data.extend(jump_if_equal(len(data), 0x5DC))
    data.extend(jump(len(data), 0x56C))

    receipt = bytes.fromhex("2d 00 22 4c 00 02 80 00 00")
    if data.count(receipt) != 1:
        raise ValueError(f"{path}: unexpected withdrawal receipt")
    source = data.index(receipt)
    data[source:source + 6] = jump(source, len(data))
    data.extend(struct.pack("<2H", 47, 0x800A))
    data.extend(receipt[3:])
    data.extend(jump(len(data), source + len(receipt)))
    path.write_bytes(data)


def patch_events(path: Path, actor_ids: set[int]) -> None:
    bgs, objects, warps, coords = parse_zone_event(path.read_bytes())
    actors = [obj for obj in objects if object_fields(obj)[0] in actor_ids]
    if {object_fields(obj)[0] for obj in actors if object_fields(obj)[4] == 557} != actor_ids:
        raise ValueError(f"{path}: expected the Day Care cutscene actors")
    objects = [obj for obj in objects if obj not in actors]
    if path.name == "2_035":
        kept = [coord for coord in coords if (coord[0], coord[7]) != (4, 0x408E)]
        if len(kept) != len(coords) - 1:
            raise ValueError(f"{path}: expected one Day Care introduction trigger")
        coords = kept
    path.write_bytes(
        struct.pack("<I", len(bgs)) + b"".join(map(pack_bg, bgs))
        + struct.pack("<I", len(objects)) + b"".join(objects)
        + struct.pack("<I", len(warps) // 12) + warps
        + struct.pack("<I", len(coords)) + b"".join(struct.pack("<8H", *coord) for coord in coords)
    )


def main() -> None:
    mode, directory = sys.argv[1:]
    directory = Path(directory)
    if mode == "events":
        patch_events(directory / "2_035", {11, 12})
        patch_events(directory / "2_302", {1, 2})
    elif mode == "scripts":
        route = directory / "2_237"
        daycare = directory / "2_238"
        daycare_header = directory / "2_483"
        finish = struct.pack("<4H", 41, 0x408E, 3, 2)
        # Stop both automatic follow-up scenes, including saves between scenes.
        route.write_bytes(replace_entry(route, 1, "61 02 60 00 5e 00 0a 00", finish))
        daycare.write_bytes(replace_entry(daycare, 1, "61 02 60 00 5a 02 00 00", finish))
        # Keep the object refresh on resume and remove the retired intro's frame trigger.
        header = daycare_header.read_bytes()
        if header != bytes.fromhex("03 01 00 00 00 01 01 00 00 00 00 8e 40 01 00 02 00 00 00 00"):
            raise ValueError(f"{daycare_header}: unexpected Day Care map triggers")
        daycare_header.write_bytes(header[:5] + bytes(len(header) - 5))
        route_data = bytearray(replace_entry(route, 3, "61 02 60 00 84 00 24 29", finish))
        # Kate's victory dialogue is followed by SetVar VAR_8004, ITEM_POWER_HERB.
        reward = struct.pack("<HB3H", 45, 30, 41, 0x8004, 271)
        offset = route_data.index(reward, script_offset(route_data, 5))
        struct.pack_into("<H", route_data, offset + len(reward) - 2, 644)  # ITEM_PIXIE_PLATE
        route.write_bytes(route_data)
        patch_daycare_training(directory / "2_265", Path("build/daycare_egg_pickup.bin").read_bytes())
    else:
        raise ValueError(f"Unknown Route 34 patch mode: {mode}")


if __name__ == "__main__":
    main()
