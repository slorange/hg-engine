#!/usr/bin/env python3
"""Append Route 44 rod guru script to scr_seq member 257 (slot 3 / scriptId 4).

See documentation/HACK-NOTES.md § "Fishing Rod guru NPCs".
"""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path

from append_scr_seq_script import append_preserving_layout

ROOT = Path(__file__).resolve().parents[1]
ARMIPS = ROOT / "tools/armips"
MEMBER_INDEX = 257
PATCH_SOURCES = [
    (ROOT / "armips/scr_seq/scr_seq_r44_rod_guru.s", ROOT / "build/r44_rod_guru.bin"),
    (ROOT / "armips/scr_seq/scr_seq_r44_ferry_t30.s", ROOT / "build/r44_ferry_t30.bin"),
]
ROD_GURU_SLOT = 3
FERRY_SLOT = 4
MAX_HEALTHY_SIZE = 8192


def validate_patch_body(body: bytes) -> None:
    sys.path.insert(0, str(ROOT / "scripts" / "build"))
    from rod_guru_patch_checks import ValueExit, validate_rod_guru_body

    try:
        validate_rod_guru_body(body, "rod guru patch")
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

    PATCH_SOURCES[0][1].parent.mkdir(parents=True, exist_ok=True)
    for asm, out in PATCH_SOURCES:
        subprocess.check_call([str(ARMIPS), str(asm)])
        patch = out.read_bytes()
        if not patch:
            raise ValueError(f"empty patch blob {out}")
    validate_patch_body(PATCH_SOURCES[0][1].read_bytes())

    data = append_preserving_layout(target.read_bytes(), PATCH_SOURCES[0][1].read_bytes(), ROD_GURU_SLOT)
    data = append_preserving_layout(data, PATCH_SOURCES[1][1].read_bytes(), FERRY_SLOT)
    if len(data) > MAX_HEALTHY_SIZE:
        raise ValueError(f"patched scr_seq member is unexpectedly large ({len(data)} bytes)")

    target.write_bytes(data)
    print(
        "Route 44 rod guru + ferry scripts patched into "
        f"{target} ({len(data)} bytes, scriptIds {ROD_GURU_SLOT + 1}, {FERRY_SLOT + 1})"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
