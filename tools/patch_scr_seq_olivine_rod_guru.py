#!/usr/bin/env python3
"""Append Olivine rod guru script to scr_seq member 911 (slot 13 / scriptId 14).

See documentation/HACK-NOTES.md § "Fishing Rod guru NPCs".
"""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path

from append_scr_seq_script import append_preserving_layout

ROOT = Path(__file__).resolve().parents[1]
ARMIPS = ROOT / "tools/armips"
MEMBER_INDEX = 911
PATCH_ASM = ROOT / "armips/scr_seq/scr_seq_olivine_rod_guru.s"
PATCH_BIN = ROOT / "build/olivine_rod_guru.bin"
ROD_GURU_SLOT = 13
MAX_HEALTHY_SIZE = 16384


def validate_patch_body(body: bytes) -> None:
    sys.path.insert(0, str(ROOT / "scripts" / "build"))
    from rod_guru_patch_checks import ValueExit, validate_rod_guru_body

    try:
        validate_rod_guru_body(body, "Olivine rod guru patch")
    except ValueExit as exc:
        raise ValueError(str(exc)) from exc


def main(argv: list[str]) -> int:
    if len(argv) != 2:
        print(f"usage: {argv[0]} <build/a012/2_{MEMBER_INDEX:03d}>", file=sys.stderr)
        return 1

    target = Path(argv[1])
    if not target.is_file():
        print(f"missing {target}", file=sys.stderr)
        return 1

    PATCH_BIN.parent.mkdir(parents=True, exist_ok=True)
    subprocess.check_call([str(ARMIPS), str(PATCH_ASM)])
    patch = PATCH_BIN.read_bytes()
    if not patch:
        raise ValueError(f"empty patch blob {PATCH_BIN}")
    validate_patch_body(patch)

    data = append_preserving_layout(target.read_bytes(), patch, ROD_GURU_SLOT)
    if len(data) > MAX_HEALTHY_SIZE:
        raise ValueError(f"patched scr_seq member is unexpectedly large ({len(data)} bytes)")

    target.write_bytes(data)
    print(
        "Olivine rod guru script patched into "
        f"{target} ({len(data)} bytes, scriptId {ROD_GURU_SLOT + 1})"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
