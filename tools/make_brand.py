# Draws the sign, a horn seen from the side, as an icon and as the pictures of the two installers, for Windows and for the Mac:
#   python3 tools/make_brand.py            (needs numpy; writes Resources/Brand/ and installer/pictures/)
# The sign has the shape and the colours it has in the window: drawSign() and Colours in Source/Plugin/VaskikasLookAndFeel.h.
import struct, zlib
from pathlib import Path
import numpy as np

repo = Path(__file__).resolve().parents[1]
COPPER, SHEET, PRINT = (0x71, 0x3b, 0x23), (0x2d, 0x1f, 0x18), (0xf8, 0xec, 0xdb)
HOT, GOLD, BRASS = (0xff, 0xed, 0xb5), (0xff, 0xbc, 0x42), (0xd7, 0x9a, 0x5a)

# Places along the horn, and how wide it is there to either side.
SHAPE = ((0, .105), (.055, .105), (.13, .052), (.52, .052), (.66, .072), (.77, .108), (.86, .165), (.93, .24), (1, .36))

def sign(x, y, size, least=0.0):
    """The horn as a row of four-cornered pieces. least: how wide the tube is at least."""
    def at(along, side):
        d = side * 2 ** -0.5
        return np.array((x + (0.08 + 0.64 * along + d) * size, y + (0.92 - 0.64 * along + d) * size))
    rows = [(a, max(w, least)) for a, w in SHAPE]
    return [[at(a, -w), at(b, -v), at(b, v), at(a, w)] for (a, w), (b, v) in zip(rows, rows[1:])]

def coverage(shapes, width, height, fine=8):
    """How much of every pixel lies inside one of the convex shapes, 0 to 1."""
    out = np.zeros((height, width), np.float32)
    xs = (np.arange(width * fine, dtype=np.float32) + 0.5) / fine
    for top in range(0, height, 64):                                                                               # (in strips, to stay small)
        rows = min(64, height - top)
        ys = (np.arange(rows * fine, dtype=np.float32)[:, None] + 0.5) / fine + top
        inside = np.zeros((rows * fine, width * fine), bool)
        for shape in shapes:
            one = np.ones_like(inside)
            for (ax, ay), (bx, by) in zip(shape, shape[1:] + shape[:1]): one &= (bx - ax) * (ys - ay) - (by - ay) * (xs - ax) <= 1e-4
            other = np.ones_like(inside)
            for (ax, ay), (bx, by) in zip(shape, shape[1:] + shape[:1]): other &= (bx - ax) * (ys - ay) - (by - ay) * (xs - ax) >= -1e-4
            inside |= one | other
        out[top:top + rows] = inside.reshape(rows, fine, width, fine).mean(axis=(1, 3))
    return out

def rounded(x, y, size, radius, steps=24):
    corners = [(x + size - radius, y + radius, -90), (x + size - radius, y + size - radius, 0), (x + radius, y + size - radius, 90), (x + radius, y + radius, 180)]
    return [np.array((cx + radius * np.cos(np.radians(start + 90 * k / steps)), cy + radius * np.sin(np.radians(start + 90 * k / steps)))) for cx, cy, start in corners for k in range(steps + 1)]

def flat(width, height, colour, alpha=1.0):
    return np.dstack([np.full((height, width), c, np.float32) for c in colour] + [np.full((height, width), alpha, np.float32)])

def hammered(width, height, base, cell, depth=0.17):
    """A plate that was beaten by hand, as in the window (Metal::hammer): bowls that meet in worn edges, light from above."""
    rng = np.random.default_rng(7); columns, rows = int(width / cell) + 4, int(height / cell) + 4
    seeds = rng.uniform(0.1, 0.9, (rows, columns, 2)); blow = rng.uniform(-0.08, 0.08, (rows, columns))
    y, x = np.mgrid[0:height, 0:width].astype(np.float32) / cell; i, j = x.astype(int) + 1, y.astype(int) + 1
    far, bowls = [], []
    for dj in (-1, 0, 1):
        for di in (-1, 0, 1):
            a, b = i + di, j + dj; ex, ey = x + 1 - a - seeds[b, a, 0], y + 1 - b - seeds[b, a, 1]
            far.append(np.hypot(ex, ey)); bowls.append(1.25 * (ex * 0.45 + ey * 0.9) + blow[b, a])
    far, bowls = np.array(far), np.array(bowls); weight = np.clip(1 - (far - far.min(0)) / 0.2, 0, 1) ** 2
    shade = 1 + depth * (weight * bowls).sum(0) / weight.sum(0) + 0.14 * (0.5 - np.arange(height)[:, None] / height)
    return np.dstack([np.clip(c * shade, 0, 255) for c in base] + [np.ones((height, width))]).astype(np.float32)

def cast(height, top, bottom):
    """Brass in the light, bright above and deeper below: one row of colours for every row of the picture."""
    at = np.clip((np.arange(height) - top) / max(1.0, bottom - top), 0, 1)
    return [np.interp(at, (0, 0.5, 1), (HOT[c], 0.5 * (HOT[c] + GOLD[c]), BRASS[c]))[:, None].astype(np.float32) for c in range(3)]

def raised(picture, x, y, side, least=0.0, fine=8):
    """The sign in cast brass, with its shadow, on the picture."""
    height, width = picture.shape[:2]; low = 0.018 * side
    lay(picture, 0.45 * coverage(sign(x, y + low, side, least), width, height, fine), (0, 0, 0))
    return lay(picture, coverage(sign(x, y, side, least), width, height, fine), cast(height, y + 0.05 * side, y + 0.95 * side))

def lay(picture, mask, colour):
    """The colour over the picture, where the mask is. Alpha is not premultiplied."""
    below = picture[..., 3]; alpha = mask + below * (1 - mask)
    for c in range(3): picture[..., c] = np.where(alpha > 0, (colour[c] * mask + picture[..., c] * below * (1 - mask)) / np.maximum(alpha, 1e-6), colour[c])
    picture[..., 3] = alpha
    return picture

def png(picture, dots=None):
    """dots: how many of its pixels make a centimetre, where that matters."""
    bytes8 = np.dstack([picture[..., :3], picture[..., 3] * 255]).round().astype(np.uint8)
    if (bytes8[..., 3] == 255).all(): bytes8 = bytes8[..., :3]
    height, width, channels = bytes8.shape
    chunk = lambda kind, data: struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    rows = np.hstack([np.zeros((height, 1), np.uint8), bytes8.reshape(height, -1)])
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6 if channels == 4 else 2, 0, 0, 0)) + (chunk(b"pHYs", struct.pack(">IIB", dots * 100, dots * 100, 1)) if dots else b"") + chunk(b"IDAT", zlib.compress(rows.tobytes(), 9)) + chunk(b"IEND", b"")

def icon(size):
    """The sign in brass on a square of hammered copper. Small ones get a larger and heavier sign, and a plain plate."""
    if size <= 48:
        side = 0.84 * size
        return raised(flat(size, size, COPPER), (size - side) / 2, (size - side) / 2, side, 0.075)
    side = 0.66 * size
    return raised(hammered(size, size, COPPER, size / 9), (size - side) / 2, (size - side) / 2, side, 0.0, 4 if size > 512 else 8)

def ico(sizes):
    pictures = [png(icon(s)) for s in sizes]; at = 6 + 16 * len(sizes); entries = b""
    for s, data in zip(sizes, pictures): entries += struct.pack("<BBBBHHII", s % 256, s % 256, 0, 0, 1, 32, len(data), at); at += len(data)
    return struct.pack("<HHH", 0, 1, len(sizes)) + entries + b"".join(pictures)

brand, pictures = repo / "Resources" / "Brand", repo / "installer" / "pictures"
brand.mkdir(parents=True, exist_ok=True); pictures.mkdir(parents=True, exist_ok=True)
(brand / "icon.png").write_bytes(png(icon(1024)))
(brand / "icon-small.png").write_bytes(png(icon(32)))
# On a Mac an icon is a tile with round corners and air around it.
mac = raised(hammered(1024, 1024, COPPER, 824 / 9), 240, 240, 544, 0.0, 4)
mac[..., 3] = coverage([rounded(100, 100, 824, 185)], 1024, 1024, 4)
(brand / "icon-mac.png").write_bytes(png(mac))
(brand / "Vaskikas.ico").write_bytes(ico([16, 20, 24, 32, 40, 48, 64, 128, 256]))
# The Windows installer: a tall picture for its first and last page, and the sign in the corner of the others. One for every size of the letters.
for name, width, height in (("100", 202, 386), ("125", 269, 515), ("150", 336, 643), ("175", 403, 772), ("200", 430, 824), ("250", 534, 1022)):
    side = 0.60 * width
    (pictures / f"side-{name}.png").write_bytes(png(raised(hammered(width, height, COPPER, width / 7), (width - side) / 2, 0.40 * height - side / 2, side)))
for name, size in (("100", 58), ("125", 77), ("150", 97), ("175", 116), ("200", 124), ("250", 159)):
    side = 0.62 * size
    (pictures / f"corner-{name}.png").write_bytes(png(lay(flat(size, size, PRINT, 0.0), coverage(sign((size - side) / 2, (size - side) / 2, side), size, size), PRINT)))
# The Mac installer: the sign in the lower left corner of its window, under the list of its pages. In copper, and in cream for a dark window. (144 dots
# to the inch, or a Mac draws it twice as large.)
for name, colour in (("light", COPPER), ("dark", PRINT)):
    (pictures / f"mac-{name}.png").write_bytes(png(lay(flat(340, 260, colour, 0.0), coverage(sign(74, 28, 168), 340, 260), colour), 57))
print("\n".join(f"{p.relative_to(repo)}  {p.stat().st_size}" for d in (brand, pictures) for p in sorted(d.iterdir())))
