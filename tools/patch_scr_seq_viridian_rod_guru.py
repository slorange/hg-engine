#!/usr/bin/env python3
"""Append the Viridian rod guru without reordering the city's field scripts."""

import subprocess
import sys
from pathlib import Path

from append_scr_seq_script import append_preserving_layout

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts" / "build"))
from rod_guru_patch_checks import validate_rod_guru_body

GURU_SLOT = 12


if __name__ == "__main__":
    target = Path(sys.argv[1])
    subprocess.run([ROOT / "tools/armips", ROOT / "armips/scr_seq/scr_seq_viridian_rod_guru.s"], check=True)
    patch = (ROOT / "build/viridian_rod_guru.bin").read_bytes()
    validate_rod_guru_body(patch, "Viridian rod guru patch")
    target.write_bytes(append_preserving_layout(target.read_bytes(), patch, GURU_SLOT))
