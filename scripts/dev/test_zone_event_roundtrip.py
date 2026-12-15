#!/usr/bin/env python3
"""Smoke-test zone event encoding for R29R0101."""

import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[2]
json_path = root / "data" / "zone_event" / "130_R29R0101.json"
output_dir = root / "build" / "a032_test"

subprocess.check_call(
    [sys.executable, str(root / "tools" / "zone_event_enc.py"), str(json_path), str(output_dir)]
)

encoded = (output_dir / "2_130").read_bytes()
vanilla = (root / "build" / "a032_vanilla" / "2_130").read_bytes()
if encoded != vanilla:
    raise SystemExit("Route 29/46 gatehouse must match vanilla, with no badge trigger")

print("ZONE_EVENT_ENCODE_OK")
