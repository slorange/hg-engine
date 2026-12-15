"""Add both punctuation forms to the Pokégear's roamer sprite bank."""

from pathlib import Path
import struct
import sys

from ndspy.narc import NARC
from ndspy.rom import NintendoDSRom


def marker_tiles(icon: bytes) -> bytes:
    if icon[:4] != b"RGCN" or len(icon) != 0x430:
        raise ValueError("Unexpected Pokémon icon format")
    # Read the idle pose. Center its opaque bounds on a 16x16 marker.
    pixels = []
    for y in range(32):
        row = []
        for x in range(32):
            tile = (y // 8) * 4 + x // 8
            packed = icon[0x30 + tile * 32 + (y % 8) * 4 + (x % 8) // 2]
            row.append((packed >> (4 * (x % 2))) & 15)
        pixels.append(row)
    points = [(x, y) for y, row in enumerate(pixels) for x, pixel in enumerate(row) if pixel]
    xs, ys = zip(*points)
    left, top = min(xs), min(ys)
    width, height = max(xs) - left + 1, max(ys) - top + 1
    marker_height = min(height, 16)
    canvas = [[0] * 16 for _ in range(16)]
    # Match the neutral shades in the map's existing palette 15.
    colors = {0: 0, 1: 14, 2: 15, 3: 15, 14: 13, 15: 12}
    for y in range(marker_height):
        source_y = top + (2 * y + 1) * height // (2 * marker_height)
        for x in range(width):
            canvas[y + (16 - marker_height) // 2][x + (16 - width) // 2] = colors[pixels[source_y][left + x]]
    return bytes(
        canvas[y][x] | canvas[y][x + 1] << 4
        for tile_y in (0, 8)
        for tile_x in (0, 8)
        for y in range(tile_y, tile_y + 8)
        for x in range(tile_x, tile_x + 8, 2)
    )


def resize_block(data: bytearray, amount: int) -> None:
    struct.pack_into("<I", data, 8, len(data))
    size, = struct.unpack_from("<I", data, 0x14)
    struct.pack_into("<I", data, 0x14, size + amount)


def patch_map_icons(rom: NintendoDSRom) -> bytes:
    archive = NARC(rom.getFileByName("a/1/4/4"))
    icons = NARC(rom.getFileByName("a/0/2/0"))
    # Sprite header 1 uses character, cell and animation resource ID 1.
    # The map resource lists in a/1/7/5 map these to members 1, 2 and 3.
    tiles, cells, anim = (bytearray(archive.files[index]) for index in (1, 2, 3))
    if (len(tiles), len(cells), len(anim)) != (0x750, 0x25F, 0x2AF):
        raise ValueError("Unexpected Pokégear roamer graphics layout")
    first_tile = (len(tiles) - 0x30) // 32
    tiles.extend(marker_tiles(icons.files[532]) + marker_tiles(icons.files[533]))
    resize_block(tiles, 0x100)
    struct.pack_into("<I", tiles, 0x28, len(tiles) - 0x30)

    # Append cells 18 and 19. Match the native centered 16x16 OAM and palette.
    new_cells = bytearray()
    new_oam = bytearray()
    for index in range(2):
        cell = bytearray(cells[0x30:0x40])
        struct.pack_into("<I", cell, 4, (18 + index) * 6)
        new_cells.extend(cell)
        new_oam.extend(struct.pack("<3H", 0x00F8, 0x41F8, 0xF000 | (first_tile + index * 4)))
    cells = cells[:0x150] + new_cells + cells[0x150:0x1BC] + new_oam + cells[0x1BC:]
    resize_block(cells, len(new_cells) + len(new_oam))
    struct.pack_into("<H", cells, 0x18, 20)

    # Append two one-frame sequences. Preserve the original frame and data
    # indices, and move the frame/data section bases past the added records.
    sequence_header = bytes(anim[0x70:0x7C])  # Native one-frame sequence 4.
    new_sequences = sequence_header + struct.pack("<I", 184) + sequence_header + struct.pack("<I", 192)
    frames = struct.pack("<IHHIHH", 100, 1, 0xBEEF, 102, 1, 0xBEEF)
    anim = anim[:0xF0] + new_sequences + anim[0xF0:0x1A8] + frames + anim[0x1A8:0x20C] + struct.pack("<HH", 18, 19) + anim[0x20C:]
    resize_block(anim, len(new_sequences) + len(frames) + 4)
    struct.pack_into("<HH", anim, 0x18, 14, 25)
    struct.pack_into("<II", anim, 0x20, 0xF8, 0x1C0)

    archive.files[1:4] = [tiles, cells, anim]
    return archive.save()


if __name__ == "__main__":
    Path(sys.argv[2]).write_bytes(patch_map_icons(NintendoDSRom.fromFile(sys.argv[1])))
