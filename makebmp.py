#!/usr/bin/env python3
"""Draw the 32x32 16-colour bitmaps that WUMPUS.RC names.

Writes 4-bit BMPs (8.3 names, so DOS and the Borland resource compiler can
read them) and, with --sheet, a 4x enlarged contact sheet for previewing.
"""
import math
import struct
import sys
from pathlib import Path

N = 32

# Standard 16-colour VGA palette, by index.
VGA = [
    (0, 0, 0), (0, 0, 128), (0, 128, 0), (0, 128, 128),
    (128, 0, 0), (128, 0, 128), (128, 128, 0), (192, 192, 192),
    (128, 128, 128), (0, 0, 255), (0, 255, 0), (0, 255, 255),
    (255, 0, 0), (255, 0, 255), (255, 255, 0), (255, 255, 255),
]
BLACK, NAVY, GREEN, TEAL, MAROON, PURPLE, OLIVE, LTGRAY = range(8)
DKGRAY, BLUE, LIME, CYAN, RED, MAGENTA, YELLOW, WHITE = range(8, 16)


def blank(c):
    return [[c] * N for _ in range(N)]


def disc(img, cx, cy, r, c):
    for y in range(N):
        for x in range(N):
            if (x + 0.5 - cx) ** 2 + (y + 0.5 - cy) ** 2 <= r * r:
                img[y][x] = c


def rect(img, x0, y0, x1, y1, c):
    for y in range(max(0, y0), min(N, y1 + 1)):
        for x in range(max(0, x0), min(N, x1 + 1)):
            img[y][x] = c


HALF = 3.5   # half the passage width; passages meet at the middle of each edge
WALL = 2     # wall thickness
DOT = 8.5    # radius of the red and green warning dots


def walls(is_open, wall=BLUE):
    """White open space bounded by blue walls WALL pixels thick."""
    img = blank(WHITE)
    inside = [[is_open(x + 0.5, y + 0.5) for x in range(N)] for y in range(N)]
    for y in range(N):
        for x in range(N):
            if inside[y][x]:
                continue
            near = any(
                inside[y + dy][x + dx]
                for dy in range(-WALL, WALL + 1)
                for dx in range(-WALL, WALL + 1)
                if 0 <= y + dy < N and 0 <= x + dx < N and dx * dx + dy * dy <= WALL * WALL
            )
            if near:
                img[y][x] = wall
    return img


def cave(dot=None):
    """A cave: a circle with a passage out of each side."""
    def is_open(x, y):
        return (
            math.hypot(x - 16, y - 16) <= 12.5
            or abs(x - 16) <= HALF
            or abs(y - 16) <= HALF
        )
    img = walls(is_open)
    if dot is not None:
        disc(img, 16, 16, DOT, dot)
    return img


# Corners in pixel coordinates; a tunnel leg is a quarter ring around one.
CORNER = {"NW": (0, 0), "NE": (N, 0), "SW": (0, N), "SE": (N, N)}


def tunnel(*corners):
    def is_open(x, y):
        return any(
            abs(math.hypot(x - cx, y - cy) - 16) <= HALF
            for cx, cy in (CORNER[c] for c in corners)
        )
    return walls(is_open)


def slimepit():
    img = cave()
    disc(img, 16, 16, 8, BLACK)
    return img


def wumpus():
    img = cave()
    disc(img, 16, 17, 8.5, MAROON)
    disc(img, 10, 10, 2.5, MAROON)   # ears
    disc(img, 22, 10, 2.5, MAROON)
    disc(img, 13, 15, 2.2, WHITE)
    disc(img, 19, 15, 2.2, WHITE)
    disc(img, 13, 15.5, 1, BLACK)
    disc(img, 19, 15.5, 1, BLACK)
    rect(img, 12, 20, 20, 21, WHITE)
    return img


def hero():
    # Drawn with SRCAND, so white is transparent and dark pixels show.
    img = blank(WHITE)
    disc(img, 16, 9, 2.5, BLACK)
    rect(img, 15, 12, 16, 18, BLACK)          # body
    rect(img, 12, 13, 19, 13, BLACK)          # arms
    rect(img, 13, 19, 14, 23, BLACK)          # legs
    rect(img, 17, 19, 18, 23, BLACK)
    return img


def slimed(img):
    """Ring a cave's walls in green: the warning that a slime pit is near."""
    for y in range(N):
        for x in range(N):
            px, py = x + 0.5, y + 0.5
            in_passage = abs(px - 16) <= HALF + WALL or abs(py - 16) <= HALF + WALL
            if 15 <= math.hypot(px - 16, py - 16) <= 17.5 and not in_passage:
                img[y][x] = LIME
    return img


def gray():
    return blank(WHITE)


TILES = {
    "GRAY": gray(),
    "CELL": cave(),
    "RHAND": tunnel("NW", "SE"),
    "LHAND": tunnel("NE", "SW"),
    "NTOE": tunnel("NE"),
    "NTOW": tunnel("NW"),
    "STOE": tunnel("SE"),
    "STOW": tunnel("SW"),
    "HERO": hero(),
    "WUMPUS": wumpus(),
    "BLOOD": cave(RED),
    "SLIMEPIT": slimepit(),
    "GCELL": slimed(cave()),
    "GBLOOD": slimed(cave(RED)),
}


def write_bmp4(path, img):
    rowbytes = ((N * 4 + 31) // 32) * 4
    pal = b"".join(struct.pack("<BBBB", b, g, r, 0) for r, g, b in VGA)
    pixels = bytearray()
    for row in reversed(img):
        packed = bytes((row[x] << 4) | row[x + 1] for x in range(0, N, 2))
        pixels += packed + b"\0" * (rowbytes - len(packed))
    offset = 14 + 40 + len(pal)
    header = struct.pack("<2sIHHI", b"BM", offset + len(pixels), 0, 0, offset)
    info = struct.pack("<IiiHHIIiiII", 40, N, N, 1, 4, 0, len(pixels), 0, 0, 16, 0)
    path.write_bytes(header + info + pal + pixels)


def write_sheet(path, tiles, scale=4, cols=7, gap=8):
    names = list(tiles)
    rows = (len(names) + cols - 1) // cols
    w = cols * (N * scale + gap) + gap
    h = rows * (N * scale + gap) + gap
    canvas = [[(255, 255, 255)] * w for _ in range(h)]
    for i, name in enumerate(names):
        ox = gap + (i % cols) * (N * scale + gap)
        oy = gap + (i // cols) * (N * scale + gap)
        for y in range(N * scale):
            for x in range(N * scale):
                canvas[oy + y][ox + x] = VGA[tiles[name][y // scale][x // scale]]
    rowbytes = (w * 3 + 3) & ~3
    pixels = bytearray()
    for row in reversed(canvas):
        line = b"".join(struct.pack("<BBB", b, g, r) for r, g, b in row)
        pixels += line + b"\0" * (rowbytes - len(line))
    header = struct.pack("<2sIHHI", b"BM", 54 + len(pixels), 0, 0, 54)
    info = struct.pack("<IiiHHIIiiII", 40, w, h, 1, 24, 0, len(pixels), 0, 0, 0, 0)
    path.write_bytes(header + info + pixels)


if __name__ == "__main__":
    out = Path(__file__).resolve().parent
    for name, img in TILES.items():
        write_bmp4(out / f"{name}.BMP", img)
    if "--sheet" in sys.argv:
        write_sheet(Path(sys.argv[sys.argv.index("--sheet") + 1]), TILES)
