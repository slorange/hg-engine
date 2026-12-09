#!/usr/bin/env python3
"""Convert a Wandering Heart pre-breeding save to the five-egg queue layout."""

import argparse
import binascii
import struct
from pathlib import Path


FLASH_SIZE = 0x80000
BANK_SIZE = FLASH_SIZE // 2
FOOTER = struct.Struct("<IIIHH")
SAVE_MAGIC = 0x20060623
DESMUME_SIGNATURE = b"|-DESMUME SAVE-|"
QUEUE_OFFSET = 0x320C
QUEUE_SIZE = 0x2B0
OLD_BLOCKS = ((0, 0x104F0), (0x10500, 0x2E9FC))
NEW_BLOCKS = ((0, 0x107A0), (0x10800, 0x2ECFC))


def valid_block(data: bytes, bank: int, region: tuple[int, int], number: int) -> bool:
    start, end = (bank + offset for offset in region)
    _, size, magic, slot, checksum = FOOTER.unpack_from(data, end - FOOTER.size)
    return (
        size == end - start
        and magic == SAVE_MAGIC
        and slot == number
        and checksum == binascii.crc_hqx(data[start : end - FOOTER.size], 0xFFFF)
    )


def migrate(data: bytes) -> tuple[bytes, int]:
    if len(data) < FLASH_SIZE or (len(data) > FLASH_SIZE and not data.endswith(DESMUME_SIGNATURE)):
        raise ValueError("Expected a 512 KiB raw save or a DeSmuME battery save.")

    output = bytearray(data)
    migrated_banks = 0
    for bank in (0, BANK_SIZE):
        if all(valid_block(data, bank, span, i) for i, span in enumerate(NEW_BLOCKS)):
            raise ValueError("The save already contains the Daycare egg queue layout.")

        old_valid = [valid_block(data, bank, span, i) for i, span in enumerate(OLD_BLOCKS)]
        if not any(old_valid):
            continue
        if not all(old_valid):
            raise ValueError(f"Save bank {bank // BANK_SIZE + 1} has an incomplete or damaged block.")

        # Rebuild the span containing both blocks, leaving extra saves and any
        # emulator trailer outside this span in place.
        output[bank : bank + NEW_BLOCKS[-1][1]] = bytes(NEW_BLOCKS[-1][1])
        for number, ((old_start, old_end), (new_start, new_end)) in enumerate(zip(OLD_BLOCKS, NEW_BLOCKS)):
            payload = data[bank + old_start : bank + old_end - FOOTER.size]
            if number == 0:
                payload = payload[:QUEUE_OFFSET] + bytes(QUEUE_SIZE) + payload[QUEUE_OFFSET:]
            count, _, _, _, _ = FOOTER.unpack_from(data, bank + old_end - FOOTER.size)
            if len(payload) + FOOTER.size != new_end - new_start:
                raise ValueError("The converted block has an unexpected size.")
            output[bank + new_start : bank + new_end - FOOTER.size] = payload
            FOOTER.pack_into(output, bank + new_end - FOOTER.size,
                count, new_end - new_start, SAVE_MAGIC, number, binascii.crc_hqx(payload, 0xFFFF))
            if not valid_block(output, bank, NEW_BLOCKS[number], number):
                raise ValueError("The converted block failed validation.")
        migrated_banks += 1

    if not migrated_banks:
        raise ValueError("No valid pre-breeding Wandering Heart save banks were found.")
    return bytes(output), migrated_banks


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Old .sav or .dsv file")
    parser.add_argument("destination", type=Path, help="New file, with the same extension as the source")
    args = parser.parse_args()
    try:
        if args.source.suffix.lower() not in {".sav", ".dsv"} or args.source.suffix.lower() != args.destination.suffix.lower():
            raise ValueError("Use matching .sav or .dsv extensions on the source and destination.")
        data, count = migrate(args.source.read_bytes())
        with args.destination.open("xb") as output:
            output.write(data)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")
    print(f"Migrated {count} save bank(s) to {args.destination}")


if __name__ == "__main__":
    main()
