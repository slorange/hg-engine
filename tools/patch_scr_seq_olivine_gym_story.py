#!/usr/bin/env python3
"""Olivine City outdoors (scr_seq 911): disable gym-area story coord script.

Vanilla coord script 2 @ zone_event 074 (272, 239) runs the Radio Tower / Elm
phone beat when VAR_UNK_4078 is 0. Hiding the rival NPC is not enough.

See documentation/HACK-NOTES.md Â§ Olivine gym story skip.
"""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path

from append_scr_seq_script import script_offset

ROOT = Path(__file__).resolve().parents[1]
ARMIPS = ROOT / "tools/armips"
GATE_NOP_ASM = ROOT / "armips/scr_seq/scr_seq_r32_gate_nop_patch.s"
GATE_NOP_BIN = ROOT / "build/r32_gate_nop_patch.bin"

def main(argv: list[str]) -> int:
    if len(argv) != 2:
        print(f"usage: {argv[0]} <build/a012/2_911>", file=sys.stderr)
        return 1

    target = Path(argv[1])
    if not target.is_file():
        print(f"missing {target}", file=sys.stderr)
        return 1

    GATE_NOP_BIN.parent.mkdir(parents=True, exist_ok=True)
    subprocess.check_call([str(ARMIPS), str(GATE_NOP_ASM)])
    gate_nop = GATE_NOP_BIN.read_bytes()

    data = bytearray(target.read_bytes())
    # The retired Gym coordinate and Rocket frame trigger have separate entries.
    for slot, prefix in [(1, "61 02 60 00 54 00"), (2, "29 00 77 40 02 00")]:
        start = script_offset(data, slot)
        if data.startswith(gate_nop, start):
            continue
        if not data.startswith(bytes.fromhex(prefix), start):
            raise ValueError(f"Unexpected Olivine story script in slot {slot}")
        data[start:start + len(gate_nop)] = gate_nop
    target.write_bytes(data)
    print(f"Disabled Olivine Gym and Rocket triggers in {target}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
