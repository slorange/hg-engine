"""Stage the four Dream Ball assets in the battle graphics archive order."""

import sys
from pathlib import Path

from ndspy import lz10


def main():
    assets, staging = map(Path, sys.argv[1:])
    first_member = 369
    first_name = f"8_{first_member}"
    entries = list(staging.iterdir())
    if len(entries) != first_member or any(entry.name >= first_name for entry in entries):
        raise ValueError("Expected 369 battle sprite members before Dream Ball")

    # Keep these indices in sync with DreamBall_SpriteMembers.
    for index, (extension, magic, compressed) in enumerate((
        ("ncgr", b"RGCN", True),
        ("nclr", b"RLCN", False),
        ("ncer", b"RECN", True),
        ("nanr", b"RNAN", True),
    ), first_member):
        path = assets / f"dream_ball.{extension}"
        data = path.read_bytes()
        is_lz10 = data.startswith(b"\x10")
        decoded = lz10.decompress(data) if is_lz10 else data
        if not decoded.startswith(magic):
            raise ValueError(f"Unexpected graphics format in {path}")
        if compressed != is_lz10:
            data = lz10.compress(decoded) if compressed else decoded
        (staging / f"8_{index}").write_bytes(data)


if __name__ == "__main__":
    main()
