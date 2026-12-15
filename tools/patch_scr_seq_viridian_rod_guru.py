#!/usr/bin/env python3
"""Append the Viridian rod guru without reordering the city's field scripts."""

import struct
import subprocess
import sys
from pathlib import Path

from append_scr_seq_script import find_scrdef_end, script_offset

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts" / "build"))
from rod_guru_patch_checks import validate_rod_guru_body

GURU_SLOT = 12


def add_guru(data: bytes, patch: bytes) -> bytes:
    table_end, count = find_scrdef_end(data)
    if count == GURU_SLOT + 1:
        start = script_offset(data, GURU_SLOT)
        if start <= max(script_offset(data, i) for i in range(GURU_SLOT)):
            raise ValueError("Expected the rod guru at the end of Viridian's scripts")
        return data[:start] + patch
    if count != GURU_SLOT:
        raise ValueError(f"Expected 12 Viridian scripts, got {count}")

    # Entries 8-11 point backwards into the bank. Move the whole body four
    # bytes as a unit to preserve jumps, movement data and shared routines.
    out = bytearray()
    for slot in range(count):
        out.extend(struct.pack("<i", script_offset(data, slot) - 4 * slot))
    out.extend(struct.pack("<i", len(data) - table_end))
    out.extend(data[table_end:])
    out.extend(patch)
    for slot in range(count):
        if script_offset(out, slot) != script_offset(data, slot) + 4:
            raise ValueError(f"Viridian script {slot + 1} moved unexpectedly")
    return bytes(out)


if __name__ == "__main__":
    target = Path(sys.argv[1])
    subprocess.run([ROOT / "tools/armips", ROOT / "armips/scr_seq/scr_seq_viridian_rod_guru.s"], check=True)
    patch = (ROOT / "build/viridian_rod_guru.bin").read_bytes()
    validate_rod_guru_body(patch, "Viridian rod guru patch")
    target.write_bytes(add_guru(target.read_bytes(), patch))
