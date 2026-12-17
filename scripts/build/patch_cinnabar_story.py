"""Replace Blaine's schedule without disturbing the ferry or Gym puzzle."""
import sys
from pathlib import Path

from scripts.build.patch_blackthorn_story import jump, message, redirect_entry
from scripts.build.patch_route42_story import words
from tools.append_scr_seq_script import script_offset


def patch(directory: Path) -> None:
    path = directory / "2_815"
    island = bytearray(path.read_bytes())
    entry = script_offset(island, 3)
    talk = script_offset(island, 4)
    if script_offset(island, 2) != entry or not island.startswith(words(73, 1500, 96, 104, 147, 30), talk):
        raise ValueError("Unexpected Cinnabar sign or Blaine script")
    photo = island.index(message(15) + words(746), talk)

    # The town sign shares the old initializer. Reuse the other sign's UI.
    sign = island[script_offset(island, 1):entry]
    if len(sign) != 21 or sign[12] != 20:
        raise ValueError("Unexpected Cinnabar relocation notice")
    sign[12] = 21
    redirect_entry(island, 2, len(island))
    island.extend(sign)
    for slot, name in ((3, "entry"), (4, "blaine")):
        redirect_entry(island, slot, len(island))
        island.extend((directory.parent / f"cinnabar_{name}.bin").read_bytes())
    island.extend(jump(len(island), photo))
    path.write_bytes(island)

    path = directory / "2_015"
    gym = bytearray(path.read_bytes())
    if not gym.startswith(words(142, 30), script_offset(gym, 9)):
        raise ValueError("Unexpected Blaine Gym schedule")
    redirect_entry(gym, 9, len(gym))
    gym.extend(words(31, 757, 2))
    path.write_bytes(gym)


if __name__ == "__main__":
    patch(Path(sys.argv[1]))
