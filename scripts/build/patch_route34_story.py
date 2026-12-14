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
        if normal_message == 41:
            data.extend(struct.pack("<HBH", 208, 38, 1))  # Buffer the first deposit in slot 1.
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

    def call(target: int) -> bytes:
        return struct.pack("<Hi", 26, target - len(data) - 6)

    def run_daycare_pc(action: int) -> bytes:
        return struct.pack("<HBH", 208, 37, action)

    def compare(var: int, value: int) -> bytes:
        return struct.pack("<3H", 17, var, value)

    # Open the picker even when the party alone cannot supply a deposit.
    party_guard = bytes.fromhex("64 01 0c 80 11 00 0c 80 01 00 1c 00 01 5a 01 00 00 66 01 0c 80 11 00 0c 80 02 00 1c 00 01 6d 01 00 00")
    if data[0x290:0x2B2] != party_guard:
        raise ValueError(f"{path}: unexpected deposit party checks")
    data[0x290:0x296] = jump(0x290, 0x2B2)

    launch = bytes.fromhex("27 02 0c 80 28 02 00 80 0c 80")
    if data[0x2CB:0x2D5] != launch:
        raise ValueError(f"{path}: unexpected deposit picker commands")
    data[0x2CB:0x2D1] = jump(0x2CB, len(data))
    data.extend(run_daycare_pc(0))
    data.extend(launch[4:])
    data.extend(jump(len(data), 0x2D5))

    if data[0x2F4:0x2FA] != compare(0x8000, 255):
        raise ValueError(f"{path}: unexpected deposit result comparison")
    data[0x2F4:0x2FA] = jump(0x2F4, len(data))
    data.extend(compare(0x8000, 254))
    boxed = len(data)
    data.extend(bytes(7))
    data.extend(compare(0x8000, 255))
    data.extend(jump_if_equal(len(data), 0x3C6))
    # Keep the two original safety checks for a party deposit.
    for command, value, message_handler in ((356, 1, 0x3FB), (358, 2, 0x41F)):
        data.extend(struct.pack("<2H", command, 0x800C))
        data.extend(compare(0x800C, value))
        next_check = len(data) + 7 + 6 + 6
        data.extend(struct.pack("<HBi", 28, 5, next_check - len(data) - 7))
        data.extend(call(0x38B))
        data.extend(jump(len(data), message_handler))
    data.extend(jump(len(data), 0x301))

    # Restore the field before showing the selected Pokémon's confirmation.
    # The existing deposit receipt handles the nickname and perfect-IV notice.
    data[boxed:boxed + 7] = jump_if_equal(boxed, len(data))
    data.extend(call(0x38B))
    data.extend(run_daycare_pc(1))
    data.extend(struct.pack("<HB", 45, 58))
    data.extend(struct.pack("<3H", 746, 748, 0x800C))  # Open the standard touchscreen yes/no prompt.
    data.extend(compare(0x800C, 0))
    select = len(data)
    data.extend(bytes(7))
    data.extend(run_daycare_pc(3))
    data.extend(struct.pack("<H", 747))  # TouchscreenMenuShow
    data.extend(jump(len(data), 0x3CE))
    data[select:select + 7] = jump_if_equal(select, len(data))
    data.extend(run_daycare_pc(2))
    data.extend(compare(0x8001, 0))
    failure = len(data)
    data.extend(bytes(7))
    data.extend(jump(len(data), 0x344))
    data[failure:failure + 7] = jump_if_equal(failure, len(data))
    data.extend(struct.pack("<HHB5H", 747, 45, 59, 50, 53, 114, 97, 2))

    def redirect(source: int, expected: str) -> None:
        if data[source:source + 6] != bytes.fromhex(expected):
            raise ValueError(f"{path}: unexpected Day Care dialogue at {source:#x}")
        data[source:source + 6] = jump(source, len(data))

    def message(index: int) -> bytes:
        return struct.pack("<HB", 45, index)

    def names(slot: int = 0) -> bytes:
        return struct.pack("<HBH", 208, 38, slot)

    # The pair's compatibility line already includes both nicknames.
    redirect(0x160, "2d 00 09 83 01 0c")
    data.extend(struct.pack("<2H", 387, 0x800C))
    data.extend(jump(len(data), 0x167))

    # One deposit gets a three-choice menu, including the Pokémon's nickname.
    redirect(0x455, "2d 00 1e 29 00 00")
    data.extend(names())
    data.extend(message(71))
    data.extend(struct.pack("<HH4BH", 746, 750, 1, 1, 0, 1, 0x800C))
    for choice, label in enumerate((73, 74, 75)):
        data.extend(struct.pack("<4H", 751, label, 255, choice))
    data.extend(struct.pack("<H", 752))
    data.extend(compare(0x800C, 0))
    data.extend(jump_if_equal(len(data), 0x290))
    data.extend(compare(0x800C, 1))
    data.extend(jump_if_equal(len(data), 0x498))
    data.extend(struct.pack("<H", 747))
    data.extend(jump(len(data), 0x3CE))

    # With two deposits, ask whether to open the existing withdrawal picker.
    redirect(0x620, "2d 00 1e 29 00 00")
    data.extend(names())
    data.extend(message(72))
    data.extend(struct.pack("<3H", 746, 748, 0x800C))
    data.extend(compare(0x800C, 0))
    data.extend(jump_if_equal(len(data), 0x498))
    data.extend(struct.pack("<H", 747))
    data.extend(jump(len(data), 0x3CE))

    # The quote already includes IV growth. Skip the duplicate receipt and
    # buffer the remaining Pokémon's nickname before offering to withdraw it.
    redirect(0x59D, "be 00 01 2d 00 23")
    data.extend(jump(len(data), 0x5A3))
    redirect(0x5BE, "2d 00 1c ea 02 ec")
    data.extend(names())
    data.extend(message(28))
    data.extend(struct.pack("<3H", 746, 748, 0x800C))
    data.extend(jump(len(data), 0x5C7))

    redirect(0x3CE, "2d 00 1d 32 00 35")
    data.extend(struct.pack("<2H", 313, 0x800C))
    data.extend(compare(0x800C, 0))
    no_deposits = len(data)
    data.extend(bytes(7))
    data.extend(message(29))
    data.extend(struct.pack("<5H", 50, 53, 114, 97, 2))
    data[no_deposits:no_deposits + 7] = jump_if_equal(no_deposits, len(data))
    data.extend(message(26))
    data.extend(struct.pack("<5H", 50, 53, 114, 97, 2))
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
        camp = directory / "2_183"
        original = camp.read_bytes()
        if original[:10] != bytes.fromhex("06 00 00 00 56 00 00 00 13 fd") or bytes.fromhex("29 00 04 80 e0 00") not in original:
            raise ValueError(f"{camp}: expected the Route 5 Cleanse Tag house")
        # The former Cleanse Tag giver offers resets. The girl runs training.
        reset_script = Path("build/ev_clean_slate.bin").read_bytes()
        training_script = Path("build/ev_camp.bin").read_bytes()
        camp.write_bytes(struct.pack("<IIH", 6, 2 + len(reset_script), 0xFD13) + reset_script + training_script)
    else:
        raise ValueError(f"Unknown Route 34 patch mode: {mode}")


if __name__ == "__main__":
    main()
