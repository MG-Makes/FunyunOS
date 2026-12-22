"""Shared drawing tools for polish.py, so every desk picture is shaded the same way.

Half-size pixels (one pixel here is 2x2 on the Miyoo). Shapes are worked out 8 times bigger and
then cut to whole pixels, which keeps curves even. Light always comes from the top left: a light
line on the top and left edges, a darker band on the bottom and right. Shades lean toward cream or
plum, never grey. Everything drawn on a shape is clipped to it, so nothing sticks out.
"""
import math
from PIL import Image, ImageChops, ImageDraw
import crt

OUT = tuple(crt.OUT[:3])
S = 8
# one set of colours for the whole desk
WOOD, WOOD2, CARD = (214, 158, 98), (190, 134, 84), (222, 180, 130)
RED, ORANGE, YELLOW, GREEN = (222, 84, 74), (238, 138, 70), (246, 198, 84), (104, 172, 104)
TEAL, BLUE, PURPLE, PINK = (72, 154, 154), (88, 142, 214), (142, 112, 190), (240, 150, 150)
STEEL, DARK, PAPER, WHITE = (176, 180, 202), (58, 48, 72), (255, 250, 232), (250, 248, 240)
PENCIL, RULE, MARGIN, TAPE = (70, 64, 96), (190, 214, 236), (244, 170, 170), (250, 236, 170)


# every picture: name -> (function, width, height, faded like the things at the back)
ALL = {}


def art(name, w, h, prop=False):
    def add(fn): ALL[name] = (fn, w, h, prop); return fn
    return add


def mix(a, b, k): return tuple(round(p + (q - p) * k) for p, q in zip(a, b))
def lt(c, k=.35): return mix(c, (255, 248, 222), k)
def dk(c, k=.22): return mix(c, (58, 30, 78), k)


def union(*ms):
    out = ms[0]
    for m in ms[1:]: out = ImageChops.lighter(out, m)
    return out


def both(*ms):
    out = ms[0]
    for m in ms[1:]: out = ImageChops.darker(out, m)
    return out


def less(a, b): return ImageChops.subtract(a, b)


def shift(m, dx, dy):
    out = Image.new("L", m.size); out.paste(m, (dx, dy)); return out


def inner(m, n=1):
    """The shape without its outermost pixels."""
    for _ in range(n): m = both(m, shift(m, 1, 0), shift(m, -1, 0), shift(m, 0, 1), shift(m, 0, -1))
    return m


def curve(pts, n=14):
    """A smooth line through the points."""
    ends = [pts[0]] + list(pts) + [pts[-1]]
    out = []
    for a, b, c, e in zip(ends, ends[1:], ends[2:], ends[3:]):
        for k in range(n):
            t = k / n
            out.append(tuple(.5 * (2 * q + (r - p) * t + (2 * p - 5 * q + 4 * r - s) * t * t + (3 * q - p - 3 * r + s) * t ** 3)
                             for p, q, r, s in zip(a, b, c, e)))
    return out + [pts[-1]]


class Art:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.im = Image.new("RGBA", (w, h))

    # ---- shapes ----
    def _cut(self, fn):
        big = Image.new("L", (self.w * S, self.h * S)); fn(ImageDraw.Draw(big))
        return big.reduce(S).point(lambda v: 255 if v >= 128 else 0)

    def poly(self, pts, smooth=False):
        if smooth:
            n = len(pts); loop = [pts[(i - 1) % n] for i in range(n + 3)]
            pts = curve(loop)[14:-15]
        return self._cut(lambda d: d.polygon([(x * S, y * S) for x, y in pts], fill=255))

    def ell(self, cx, cy, rx, ry=None, turn=0):
        ry = rx if ry is None else ry; a = math.radians(turn)
        return self.poly([(cx + rx * math.cos(t) * math.cos(a) - ry * math.sin(t) * math.sin(a),
                           cy + rx * math.cos(t) * math.sin(a) + ry * math.sin(t) * math.cos(a))
                          for t in (k * math.pi / 40 for k in range(80))])

    def box(self, x0, y0, x1, y1, r=0):
        """x1 and y1 are just past the last pixel."""
        return self._cut(lambda d: d.rounded_rectangle([x0 * S, y0 * S, x1 * S - 1, y1 * S - 1], r * S, fill=255))

    def line(self, pts, w, w2=None, smooth=True):
        """A thick line. w2: the width at its far end."""
        pts = curve(pts) if smooth and len(pts) > 2 else pts
        w2 = w if w2 is None else w2
        def go(d):
            fine = []
            for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
                n = max(1, int(math.dist((x0, y0), (x1, y1)) * 3))
                fine += [(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n) for i in range(n)]
            fine.append(pts[-1])
            for i, (x, y) in enumerate(fine):
                r = (w + (w2 - w) * i / max(1, len(fine) - 1)) / 2
                d.ellipse([(x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S], fill=255)
        return self._cut(go)

    def star(self, cx, cy, r, deep=.45, points=5, turn=0):
        return self.poly([(cx + (r if k % 2 == 0 else r * deep) * math.sin(k * math.pi / points + math.radians(turn)),
                           cy - (r if k % 2 == 0 else r * deep) * math.cos(k * math.pi / points + math.radians(turn))) for k in range(points * 2)])

    def bits(self, rows, x, y, k=1):
        m = Image.new("L", (self.w, self.h)); d = ImageDraw.Draw(m)
        for j, row in enumerate(rows):
            for i, c in enumerate(row):
                if c not in " .": d.rectangle([x + i * k, y + j * k, x + i * k + k - 1, y + j * k + k - 1], fill=255)
        return m

    # ---- paint ----
    def paint(self, m, col, clip=None):
        if clip is not None: m = both(m, clip)
        self.im.paste(tuple(col) + (255,) if len(col) == 3 else col, (0, 0), m)
        return m

    def tint(self, m, col, k):
        """Mix what's already drawn toward a colour."""
        r, g, b, a = self.im.split(); flat = Image.merge("RGB", (r, g, b))
        new = Image.blend(flat, Image.new("RGB", self.im.size, col), k); new.putalpha(a)
        self.im.paste(new, (0, 0), m)

    def shape(self, m, col, line=None, hi=1, lo=2, k=1.0):
        """A shaded shape: light on its top left edge, dark on its bottom right. line: outline colour."""
        body = inner(m) if line else m
        if line: self.paint(m, line)
        self.paint(body, col)
        if lo: self.paint(less(body, shift(body, -lo, -lo)), dk(col, .2 * k))
        if hi: self.paint(less(body, shift(body, hi, hi)), lt(col, .38 * k))
        return body

    def text(self, x, y, s, col, k=1, clip=None):
        t = Image.new("RGBA", (len(s) * 6 + 2, 9)); end = crt.text(ImageDraw.Draw(t), 0, 0, s, (255, 255, 255))
        t = t.resize((t.width * k, t.height * k), 0)
        m = Image.new("L", self.im.size); m.paste(t.getchannel("A"), (x, y)); self.paint(m, col, clip)

    def dots(self, pts, col, clip=None):
        m = Image.new("L", self.im.size); d = ImageDraw.Draw(m); d.point([(round(x), round(y)) for x, y in pts], fill=255)
        self.paint(m, col, clip)

    def shadow(self, x0, x1, h=3):
        """A soft shadow on the desk, in the last rows. Draw it first."""
        d = ImageDraw.Draw(self.im)
        for i in range(h):
            inset = (h - 1 - i) * 3
            d.line([x0 + inset, self.h - h + i, x1 - inset, self.h - h + i], fill=(120, 74, 70, 34 + i * 18))

    # ---- things several pictures share ----
    def book(self, x0, y0, x1, y1, col, line=OUT, pages=9, bands=True):
        """A hardcover lying flat, spine toward you. The boards reach past the pages at the right end.
        Returns the spine, to clip a title to."""
        t = 3
        px = x1 - pages
        whole = union(self.box(x0, y0, px + 3, y1, 2), self.box(px, y0, x1, y0 + t + 1), self.box(px, y1 - t - 1, x1, y1), self.box(px, y0, x1 - 2, y1))
        if line: self.paint(whole, line)
        page = self.box(px + 1, y0 + t, x1 - 2 - bool(line), y1 - t)
        self.paint(page, (250, 238, 210))
        for y in range(y0 + t + 2, y1 - t, 2): self.paint(self.box(px + 1, y, x1 - 2, y + 1), (226, 206, 176), page)
        self.paint(self.box(px + 1, y0 + t, x1, y0 + t + 1), (206, 182, 156), page)
        b = 1 if line else 0
        for a, e in ((y0 + b, y0 + t), (y1 - t, y1 - b)): self.paint(self.box(px, a, x1 - b, e), dk(col, .2))
        if line:
            for y in (y0 + t, y1 - t - 1): self.paint(self.box(px + 1, y, x1, y + 1), line)
        s = self.box(x0, y0, px + 1, y1, 2)
        body = self.shape(s, col, line, 1, 2)
        self.paint(self.box(px - 3, y0 + 1, px - 2, y1 - 1), dk(col, .16), body)   # the hinge groove
        if bands:
            for bx in (x0 + 6, x0 + 9, px - 9, px - 6): self.paint(self.box(bx, y0 + 1, bx + 1, y1 - 1), lt(col, .5), body)
        return body


def sprite(rows): return [r for r in rows.strip("\n").split("\n")]
