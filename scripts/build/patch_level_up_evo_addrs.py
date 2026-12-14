#!/usr/bin/env python3
"""Patch overlay 129 with field-overlay data and service addresses."""

import argparse
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OVERLAY129_LOAD = 0x023D3000
OVERLAY129_FILE_SKIP = 0x60
LEVEL_UP_TABLE_SYMBOL = "sLevelUpEvoTablesData"
LEVEL_UP_ADDR_SYMBOL = "LevelUpEvoTablesFieldAddr"
SYNTHETIC_TABLE_SYMBOL = "sSyntheticEvoEdgesData"
SYNTHETIC_ADDR_SYMBOL = "SyntheticEvoEdgesFieldAddr"
WILD_CAPS_TABLE_SYMBOL = "sWildLevelCaps"
WILD_CAPS_ADDR_SYMBOL = "WildLevelCapsFieldAddr"
WILD_HELD_COMMON_SYMBOL = "sWildSpeciesHeldCommon"
WILD_HELD_COMMON_ADDR_SYMBOL = "WildSpeciesHeldCommonFieldAddr"
WILD_HELD_RARE_SYMBOL = "sWildSpeciesHeldRare"
WILD_HELD_RARE_ADDR_SYMBOL = "WildSpeciesHeldRareFieldAddr"
ECOLOGY_GEN_SYMBOL = "EcologyGenerateWorld"
ECOLOGY_GEN_ADDR_SYMBOL = "EcologyGenerateWorldFieldAddr"
def find_nm_address(elf: Path, symbol: str):
    out = subprocess.check_output(["arm-none-eabi-nm", str(elf)], text=True)
    for line in out.splitlines():
        parts = line.strip().split()
        if len(parts) >= 3 and parts[2] == symbol:
            return int(parts[0], 16)
    return None


def nm_address(elf: Path, symbol: str) -> int:
    address = find_nm_address(elf, symbol)
    if address is None:
        raise SystemExit(f"Symbol {symbol} not found in {elf}")
    return address


def overlay129_bin_offset(vma: int) -> int:
    return vma - OVERLAY129_LOAD - OVERLAY129_FILE_SKIP


def patch_overlay_bin(bin_path: Path, var_vma: int, table_addr: int):
    offset = overlay129_bin_offset(var_vma)
    data = bytearray(bin_path.read_bytes())
    if offset < 0 or offset + 4 > len(data):
        raise SystemExit(f"Patch offset 0x{offset:X} out of range for {bin_path} ({len(data)} bytes)")
    struct.pack_into("<I", data, offset, table_addr)
    bin_path.write_bytes(data)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--field-elf", type=Path, default=ROOT / "build/field_linked.o")
    parser.add_argument("--overlay-elf", type=Path, default=ROOT / "build/linked.o")
    parser.add_argument("--overlay-bin", type=Path, default=ROOT / "build/output.bin")
    args = parser.parse_args()

    for path in (args.field_elf, args.overlay_elf, args.overlay_bin):
        if not path.is_file():
            print(f"Skip level-up table patch: missing {path}", file=sys.stderr)
            return

    for entry_symbol, slot_symbol, optional in (
        ("ApricornCraft_FieldRun", "ApricornCraftFieldAddr", False),
        ("FieldPickup_FieldRun", "FieldPickupFieldAddr", False),
        ("DaycarePC_FieldDeposit", "DaycarePCDepositFieldAddr", False),
        ("EVCamp_FieldRun", "EVCampFieldAddr", True),
        ("DaycareBreeding_FieldCollectAll", "DaycareEggCollectFieldAddr", True),
    ):
        if optional:
            # Both ends are omitted when ALLOW_SAVE_CHANGES is disabled.
            address = find_nm_address(args.field_elf, entry_symbol)
            slot = find_nm_address(args.overlay_elf, slot_symbol)
            if address is None and slot is None:
                continue
            if address is None or slot is None:
                raise SystemExit(f"Incomplete field service: {entry_symbol}, {slot_symbol}")
        else:
            address = nm_address(args.field_elf, entry_symbol)
            slot = nm_address(args.overlay_elf, slot_symbol)
        if not 0x023C2400 <= (address & ~1) < OVERLAY129_LOAD:
            raise SystemExit(f"{entry_symbol} must stay inside the field overlay")
        patch_overlay_bin(args.overlay_bin, slot, address | 1)
        print(f"Patched {slot_symbol} = 0x{address | 1:08X}")

    level_table_addr = nm_address(args.field_elf, LEVEL_UP_TABLE_SYMBOL)
    level_var_vma = nm_address(args.overlay_elf, LEVEL_UP_ADDR_SYMBOL)
    patch_overlay_bin(args.overlay_bin, level_var_vma, level_table_addr)
    print(
        f"Patched {args.overlay_bin}: {LEVEL_UP_ADDR_SYMBOL} @ 0x{level_var_vma:08X} = 0x{level_table_addr:08X}"
    )

    try:
        synth_table_addr = nm_address(args.field_elf, SYNTHETIC_TABLE_SYMBOL)
        synth_var_vma = nm_address(args.overlay_elf, SYNTHETIC_ADDR_SYMBOL)
    except SystemExit:
        print(f"Skip {SYNTHETIC_ADDR_SYMBOL}: symbol missing", file=sys.stderr)
        return

    patch_overlay_bin(args.overlay_bin, synth_var_vma, synth_table_addr)
    print(
        f"Patched {args.overlay_bin}: {SYNTHETIC_ADDR_SYMBOL} @ 0x{synth_var_vma:08X} = 0x{synth_table_addr:08X}"
    )

    try:
        wild_table_addr = nm_address(args.field_elf, WILD_CAPS_TABLE_SYMBOL)
        wild_var_vma = nm_address(args.overlay_elf, WILD_CAPS_ADDR_SYMBOL)
    except SystemExit:
        print(f"Skip {WILD_CAPS_ADDR_SYMBOL}: symbol missing", file=sys.stderr)
        return

    patch_overlay_bin(args.overlay_bin, wild_var_vma, wild_table_addr)
    print(
        f"Patched {args.overlay_bin}: {WILD_CAPS_ADDR_SYMBOL} @ 0x{wild_var_vma:08X} = 0x{wild_table_addr:08X}"
    )

    for table_sym, addr_sym in (
        (WILD_HELD_COMMON_SYMBOL, WILD_HELD_COMMON_ADDR_SYMBOL),
        (WILD_HELD_RARE_SYMBOL, WILD_HELD_RARE_ADDR_SYMBOL),
    ):
        try:
            table_addr = nm_address(args.field_elf, table_sym)
            var_vma = nm_address(args.overlay_elf, addr_sym)
        except SystemExit:
            print(f"Skip {addr_sym}: symbol missing", file=sys.stderr)
            continue

        patch_overlay_bin(args.overlay_bin, var_vma, table_addr)
        print(f"Patched {args.overlay_bin}: {addr_sym} @ 0x{var_vma:08X} = 0x{table_addr:08X}")

    try:
        gen_addr = nm_address(args.field_elf, ECOLOGY_GEN_SYMBOL)
        gen_slot_vma = nm_address(args.overlay_elf, ECOLOGY_GEN_ADDR_SYMBOL)
    except SystemExit:
        print(f"Skip {ECOLOGY_GEN_ADDR_SYMBOL}: symbol missing", file=sys.stderr)
        return

    patch_overlay_bin(args.overlay_bin, gen_slot_vma, gen_addr)
    print(
        f"Patched {args.overlay_bin}: {ECOLOGY_GEN_ADDR_SYMBOL} @ 0x{gen_slot_vma:08X} = 0x{gen_addr:08X}"
    )

if __name__ == "__main__":
    main()
