"""The 2026 room: a grown-up set of the desk pictures. Setup's Room row switches to it.

Run: python3 design/theme/room2026.py [names]   (needs Pillow; with names, only those are drawn again)
     python3 design/theme/room2026.py export    writes the game's copies to web/desk2026/, without what the game
     draws itself: the timer's dial, the phone's clock and battery, the date, and the words on the pen holder
Writes design/theme/room2026/*.png (one picture each) and mock_room2026.png (four screens).
Every picture (but mitt.png, the ping-pong things and disc, phone.png, the headphones, cars.png, the coffee set, consoles.png, the pen holder, and player.png, the radio) is the same size as the 90s one it would replace and keeps the spots the game draws on.
"""
import math, multiprocessing, os, random, re, sys
from PIL import Image, ImageDraw
import crt
import polish, polish_props as pp
from cat_phone import coil, GREEN as ON
from bg_common import fade
from pixelkit import *

HERE = os.path.dirname(os.path.abspath(__file__))
TO = os.path.join(HERE, "room2026")
WALL = (246, 234, 218)
WALNUT, WALNUT2 = (158, 100, 68), (124, 76, 56)
RUST, MUSTARD, FOREST, INK = (204, 98, 66), (232, 178, 70), (74, 122, 92), (58, 78, 124)
OAT, BRASS, BLACK = (232, 218, 194), (226, 178, 92), (52, 48, 60)
STICKY = {"yellow": (255, 232, 122), "pink": (255, 172, 178), "blue": (152, 212, 236), "green": (188, 226, 142)}
NEW = {}
BLANK = sys.argv[1:] == ["export"]
slow_box = Art.box


def box(self, x0, y0, x1, y1, r=0):
    """The same as pixelkit's, but a plain box on whole pixels is drawn straight away: much quicker."""
    if r or any(v != int(v) for v in (x0, y0, x1, y1)): return slow_box(self, x0, y0, x1, y1, r)
    m = Image.new("L", (self.w, self.h))
    if x1 > x0 and y1 > y0: ImageDraw.Draw(m).rectangle([x0, y0, x1 - 1, y1 - 1], fill=255)
    return m


Art.box = box
FORK = multiprocessing.get_context("fork")


def art(name, w, h, prop=False):
    def add(fn): NEW[name] = (fn, w, h, prop); return fn
    return add


def up(dx): return round(dx * .0262)


def sticky(a, x0, y0, w, h, col, line=OUT):
    """A sticky note: leans 1.5 degrees, darker where the glue is, one corner lifting."""
    d = ImageDraw.Draw(a.im); c = STICKY[col]
    for x in range(x0, x0 + w + 1):
        t = y0 - up(x - x0); b = t + h; k = x - (x0 + w - 6)          # the lifted corner
        if k > 0: b -= k
        edge = x in (x0, x0 + w)
        d.line([(x, t), (x, b)], fill=line if edge else c)
        if edge: continue
        d.line([(x, t + 1), (x, t + 4)], fill=dk(c, .1)); d.point((x, b - 1), fill=dk(c, .14))
        if k > 0: d.line([(x, b - 4 + min(3, k // 2)), (x, b - 1)], fill=lt(c, .75))
        d.point([(x, t), (x, b)], fill=line)


# =================== things you can touch ===================

def big_keyboard(a):
    """In front of the monitor, where the books were. Its back edge is the ledge, 30 up from the desk."""
    teal, cream = (96, 168, 164), (246, 238, 222)
    case = a.poly([(8, 160), (193, 160), (200, 184), (200, 190), (0, 190), (0, 184)]); a.shape(case, INK, OUT, 1, 2)
    a.paint(a.box(1, 185, 199, 186), lt(INK, .35))
    rows = ([1] * 13 + [2], [1.5] + [1] * 12 + [1.5], [1.8] + [1] * 11 + [2.2], [1.5, 1.5, 7, 1.5, 1.5, 2])
    for q, row in enumerate(rows):
        y = 163 + q * 5 + q // 2; x = 12 - q * 1.8; w = (201 - 2 * x) / 15
        for k, n in enumerate(row):
            last = k == len(row) - 1; x1 = x + n * w
            c = MUSTARD if n == 7 else RUST if last and q == 2 else teal if last or k == 0 or q == 3 else cream
            X0, X1 = round(x), round(x1) - 1
            a.paint(a.box(X0, y, X1, y + 5), dk(c, .42)); a.paint(a.box(X0, y, X1, y + 4), c); a.paint(a.box(X0, y, X1, y + 1), lt(c, .55)); x = x1


@art("crt", 201, 190)
def monitor(a):
    shell = (238, 234, 228)
    a.shape(a.box(76, 150, 121, 180), dk(shell, .16), OUT, 1, 3); a.paint(a.box(77, 154, 120, 157), dk(shell, .4))
    a.shape(a.box(6, 0, 191, 124, 5), shell, OUT, 1, 2)
    a.paint(a.box(10, 4, 187, 119, 3), OUT); g = a.paint(a.box(11, 5, 186, 118, 2), (44, 50, 86))
    for y, c in ((34, (74, 66, 110)), (52, (128, 82, 116)), (66, (190, 104, 104)), (77, (232, 146, 96))): a.paint(a.box(11, y, 186, 118), c, g)
    a.paint(a.ell(110, 74, 15), (255, 216, 140), g)
    a.paint(a.poly([(11, 80), (50, 68), (96, 84), (140, 72), (186, 86), (186, 118), (11, 118)], True), (92, 62, 98), both(g, a.box(11, 60, 186, 118)))
    a.paint(a.poly([(0, 98), (40, 84), (90, 86), (150, 92), (200, 82), (200, 130), (0, 130)], True), (40, 42, 74), g)
    a.tint(both(a.poly([(150, 5), (176, 5), (120, 118), (94, 118)]), g), (255, 255, 255), .07)
    cloth = (112, 118, 132); s = a.shape(a.box(6, 119, 191, 154, 5), cloth, OUT, 0, 2)
    a.paint(a.box(7, 120, 190, 122), shell); a.paint(a.box(7, 122, 190, 123), dk(cloth, .4), s)
    a.dots([(x, y) for y in range(124, 152, 2) for x in range(9 + (y // 2 % 2) * 2, 189, 4)], dk(cloth, .3), s)
    a.paint(a.box(70, 130, 127, 142, 2), dk(cloth, .3)); a.text(75, 132, "RetroNAV", (236, 230, 216))
    d = ImageDraw.Draw(a.im); tw = crt.twinkle; crt.twinkle = lambda *_: None
    crt.name_button(d, 142, 136); crt.search_button(d, 166, 136, 0); crt.twinkle = tw
    big_keyboard(a)


def router(level):
    a = Art(152, 64); m = 39
    for x in (10, 128): a.paint(a.box(x, 61, x + 10, 64, 1), DARK)
    a.shape(a.box(0, m, 147, 62, 5), (236, 232, 226), OUT, 1, 3)
    a.paint(a.box(70, 44, 125, 57, 2), OUT); a.paint(a.box(71, 45, 124, 56, 1), DARK)
    for k in range(3): a.paint(a.box(75 + k * 6, 51 - k * 2, 79 + k * 6, 54), ON if k < level else (92, 84, 108))
    a.text(96, 47, "WI-FI", (150, 142, 168) if level == 0 else (244, 236, 214))
    return a.im


# One dark outline goes round the whole pair and the lines inside are dark red, so they read as one object.
PHONES, PADS = (222, 66, 60), (62, 54, 74)
def grow(m): return union(m, shift(m, 1, 0), shift(m, -1, 0), shift(m, 0, 1), shift(m, 0, -1))


def headphones(level):
    """Lying on the router with the pads together and the band going away behind, big enough to belong beside the
    can: 88 wide and 46 high. You stand on the cups. The picture is 8 taller than the red phone's."""
    a = Art(152, 72); red, cx = PHONES, 104
    cable = [(66, 43), (60, 40), (54, 34), (46, 26)]                                          # from behind the left cup, up behind the computer
    a.paint(a.line(cable, 4), OUT); a.paint(a.line(cable, 2), red)
    # the band: thick, dropping from the hinges and lying on the router behind the cups
    ring = less(a.box(cx - 45, 16, cx + 45, 47, 11), a.box(cx - 35, 10, cx + 35, 37, 6)); m = both(ring, a.box(0, 25, 152, 47))
    a.paint(grow(m), OUT); a.paint(m, red); a.paint(less(m, shift(m, 0, -3)), dk(red, .28)); a.paint(less(m, shift(m, 0, 1)), lt(red, .4))
    for sg in (-1, 1):                                                                         # the two cups, mirrored, leaning together a little at the bottom
        X = lambda x: cx + sg * x
        E = lambda x, y, rx, ry: a.ell(X(x), y, rx, ry, -sg * 4)
        pad = union(E(7, 24, 7, 21), E(9.5, 24, 7, 22))
        body = union(E(14, 24, 7, 22.5), E(23, 24.5, 6, 19.5), a.poly([(X(13), 1.6), (X(22), 4.6), (X(24), 44), (X(15), 46.4)]))
        arm = both(less(E(24, 24.5, 14, 21), E(23, 24.5, 9.5, 16.5)), a.poly([(X(22), 0), (X(60), 0), (X(60), 60), (X(24), 60)]))   # the arm that holds the cup, a loop on its outside
        a.paint(grow(union(pad, body)), OUT)
        a.paint(pad, PADS); a.paint(both(pad, E(7.5, 13, 5, 9)), lt(PADS, .22)); a.paint(both(pad, E(7.5, 16, 5, 9)), PADS)
        for y in (14, 20, 26, 32, 38): a.paint(a.line([(X(2), y), (X(8), y + 1)], 1, smooth=False), dk(PADS, .4), pad)
        a.paint(body, red)
        a.paint(both(body, a.box(0, 34, 152, 60)), dk(red, .16)); a.paint(both(body, a.box(0, 40, 152, 60)), dk(red, .32))
        a.paint(both(body, a.box(0, 5, 152, 9)), lt(red, .3)); a.paint(both(body, a.box(0, 9, 152, 11)), lt(red, .12))
        rim = E(14, 24, 7, 22.5); a.paint(both(less(rim, shift(rim, sg * 2, 0)), body), dk(red, .42))                               # where the pad meets the cup
        a.paint(E(24, 24.5, 5, 18.5), dk(red, .42)); a.paint(E(25, 24.5, 4.4, 17), lt(red, .16)); a.paint(E(26, 24.5, 2.6, 11), dk(red, .2))   # the outside of the cup
        a.paint(less(grow(arm), less(body, E(24, 24.5, 6, 20))), OUT); a.paint(arm, red); a.paint(less(arm, shift(arm, 1, 1)), lt(red, .4)); a.paint(less(arm, shift(arm, -1, -1)), dk(red, .28))
        hinge = a.box(min(X(35), X(41)), 19, max(X(35), X(41)), 33, 2); a.paint(grow(hinge), OUT); a.paint(hinge, dk(red, .12)); a.paint(less(hinge, shift(hinge, 1, 1)), lt(red, .3))
    both_ = Image.new("RGBA", a.im.size); both_.paste(router(level), (0, 8)); both_.alpha_composite(a.im); return both_


@art("phone", 608, 72)
def phone(a):
    for k in range(4): a.im.paste(headphones(k), (k * 152, 0))


@art("can", 41, 78)
def can(a):
    for ch, c in (("#", OUT), ("L", lt(STEEL, .7)), ("M", STEEL), ("D", dk(STEEL, .25))):
        a.paint(a.bits(["".join("#" if q == ch else "." for q in r) for r in polish.sprite(polish.TAB)], 15, 1), c)
    whole = a.poly([(7, 13), (34, 13), (34, 15), (38, 20), (38, 73), (34, 78), (7, 78), (3, 73), (3, 20), (7, 15)])
    a.paint(whole, OUT); b = inner(whole); a.paint(b, (176, 218, 196)); side = both(b, a.box(0, 21, 41, 72))
    a.paint(a.box(0, 60, 41, 72), FOREST, side)
    f = a.ell(21, 36, 11.5); a.paint(f, (240, 176, 48), side); a.paint(a.ell(21, 36, 9.6), (255, 246, 206), side); a.paint(a.ell(21, 36, 8.4), (252, 208, 78), side)
    for k in range(4):
        t = math.radians(k * 45 + 12); a.paint(a.line([(21 - 9 * math.cos(t), 36 - 9 * math.sin(t)), (21 + 9 * math.cos(t), 36 + 9 * math.sin(t))], 1.1), (255, 246, 206), both(side, a.ell(21, 36, 9)))
    a.paint(a.ell(32, 25, 5.4, 2.6, -28), FOREST, side)
    a.text(10, 51, "YUZU", dk(FOREST, .55), clip=side); a.text(10, 62, "SODA", (240, 244, 220), clip=side)
    for y0, y1 in ((13, 21), (72, 78)): a.paint(both(b, a.box(0, y0, 41, y1)), STEEL)
    for y in (16, 20, 72): a.paint(both(b, a.box(0, y, 41, y + 1)), dk(STEEL, .42) if y != 16 else dk(STEEL, .2))
    for x0, x1, c, k in ((6, 8, WHITE, .5), (30, 34, (60, 60, 110), .12), (34, 41, (60, 60, 110), .26)): a.tint(both(b, a.box(x0, 13, x1, 78)), c, k)


def grain(a, m, col, x0, y0, x1, y1, seed):
    rnd = random.Random(seed)
    for y in range(y0 + 4, y1 - 2, 4):
        x = x0 + rnd.randint(2, 18)
        while x < x1 - 8:
            w = rnd.randint(10, 26); a.paint(a.line([(x, y), (x + w / 2, y + rnd.choice((-1, 0, 1))), (x + w, y)], 1), dk(col, .16), m); x += w + rnd.randint(6, 18)


def corners(a, y0, y1):
    for x, s in ((0, 1), (88, -1)):
        for y, t in ((y0, 1), (y1, -1)):
            p = a.poly([(x, y), (x + s * 12, y), (x + s * 12, y + t * 4), (x + s * 4, y + t * 12), (x, y + t * 12)])
            a.shape(p, BRASS, OUT, 1, 1); a.dots([(x + s * 4 - (s < 0), y + t * 4 - (t < 0))], dk(BRASS, .5))


def base(a, top):
    b = a.shape(a.box(0, top, 88, a.h, 1), WALNUT, OUT, 1, 3); grain(a, b, WALNUT, 2, top, 86, a.h, 3); corners(a, top, a.h)
    a.shape(a.box(34, top - 3, 54, top + 7, 2), BRASS, OUT, 1, 1)
    s = a.star(44, top + 19, 11, .5); a.paint(s, OUT); s = inner(s); a.paint(s, MUSTARD); a.paint(less(s, shift(s, 1, 1)), lt(MUSTARD, .6)); a.paint(less(s, shift(s, -1, -1)), dk(MUSTARD, .22))


@art("chest", 88, 78)
def chest(a):
    l = a.shape(a.box(0, 2, 88, 31, 2), lt(WALNUT, .08), OUT, 1, 2); grain(a, l, WALNUT, 2, 3, 86, 30, 8); corners(a, 2, 31)
    base(a, 30); sticky(a, 26, 3, 36, 23, "pink"); a.text(31, 9, "Faves", PENCIL)


@art("chest_open", 88, 91)
def chest_open(a):
    l = a.shape(a.box(0, 0, 88, 44, 2), dk(WALNUT, .15), OUT, 1, 2); clip = a.box(6, 4, 82, 39, 1); a.paint(clip, dk(FOREST, .2))
    for r, c, k in ((34, (255, 214, 120), .35), (29, (255, 226, 140), .75), (22, (255, 238, 172), 1), (13, (255, 250, 220), 1)): a.tint(both(a.ell(44, 39, r, r * .96), clip), c, k)
    a.paint(a.box(0, 38, 88, 45), OUT); a.paint(a.box(4, 40, 84, 44), (255, 226, 140)); base(a, 43)


# ---------- the recent games row ----------
@art("pad", 84, 29)
def pad(a):
    """A pad of stickies from the side, as high as the note stuck right of its middle: loose sheets, the top ones curling up at the right corner. Its own picture, because it starts 9 right of the pile's. You stand on
    it: 19 up from the desk, its middle 40 from the picture's left edge."""
    c = STICKY["yellow"]; x0, x1, y0 = 5, 81, 10; rnd = random.Random(9)
    a.paint(a.box(x0, y0, x1, 29), OUT)
    for y in range(y0 + 1, 27, 2):                                                            # each sheet: a light edge and a line under it
        e = x1 - 1 + rnd.choice((0, 1, -1)); a.paint(a.box(e, y, e + 1, y + 2), OUT)
        a.paint(a.box(x0 + 1, y, e, y + 1), lt(c, .35)); a.paint(a.box(x0 + 1, y + 1, e, y + 2), dk(c, .3)); a.paint(a.box(x0 + 1, y, x0 + 6, y + 2), dk(c, .16))
    tip = [(54, y0 + .5), (63, y0 - .5), (70, y0 - 2.5), (76, y0 - 5.5), (80, y0 - 9)]           # the top sheets curl up together
    m = a.poly(curve(tip) + [(82, y0 - 7), (81, y0 - 2), (80, y0 + 2), (54, y0 + 2)])
    grown = union(m, shift(m, 1, 0), shift(m, -1, 0), shift(m, 0, -1)); a.paint(both(grown, a.box(0, 0, 84, y0 + 1)), OUT)
    a.paint(m, dk(c, .3)); a.paint(less(m, shift(m, 0, 2)), lt(c, .5)); a.paint(both(less(shift(m, 0, 3), shift(m, 0, 4)), m), lt(c, .1))
    sticky(a, 28, 11, 45, 17, "blue"); a.text(31, 15, "Recents", PENCIL)


def timer(a):
    """A round kitchen timer: jump on its button and it counts down a minute. The red part is what's
    left. You stand on its button."""
    cx, cy = 108.5, 82
    for x in (94, 117): a.shape(a.box(x, 95, x + 7, 101, 2), DARK, OUT, 0, 0)
    a.shape(a.box(96, 60, 121, 67, 2), MUSTARD, OUT, 1, 1)
    a.shape(a.ell(cx, cy, 19), (110, 178, 172), OUT, 1, 3)
    a.paint(a.ell(cx, cy, 15), OUT); f = a.paint(a.ell(cx, cy, 14), (255, 252, 242))
    if not BLANK: a.paint(a.poly([(cx, cy)] + [(cx + 11 * math.sin(t), cy - 11 * math.cos(t)) for t in (k * math.radians(150) / 40 for k in range(41))]), (222, 76, 64), f)
    for k in range(12):
        t = k * math.pi / 6; x, y = cx + 12.4 * math.sin(t), cy - 12.4 * math.cos(t); a.dots([(x - .5, y - .5)], DARK, f)
    a.paint(a.ell(cx, cy, 2.6), DARK)


BEAR = polish.sprite("""
#...#
#####
#####
.###.
#####
#####
.###.
##.##""")


def jar(a):
    glass = (214, 232, 234); m = a.box(133, 53, 174, 101, 7); a.paint(m, OUT); b = inner(m); a.paint(b, glass); ins = both(inner(b), a.box(133, 58, 174, 101))
    rnd = random.Random(11); cols = ((236, 84, 78), (250, 156, 62), (252, 208, 74), (110, 190, 98), (240, 128, 160))
    for y in range(92, 58, -5):
        for x in range(133 + rnd.randint(0, 3), 172, 6):
            c = rnd.choice(cols); X, Y = x, y + rnd.randint(-1, 2); s = a.bits(BEAR if rnd.random() < .6 else BEAR[::-1], X, Y)
            a.paint(union(shift(s, 1, 1), shift(s, 0, 1), shift(s, 1, 0)), dk(c, .4), ins); a.paint(s, c, ins); a.dots([(X + 1, Y + 1), (X + 1, Y + 2)], lt(c, .7), ins)
    a.tint(both(b, a.box(169, 53, 174, 101)), (120, 150, 176), .35); a.tint(both(b, a.box(136, 58, 138, 95)), (255, 255, 255), .75)
    # the label: small, so the gummies show round it
    l = a.shape(a.box(137, 71, 170, 92, 2), (252, 246, 232), OUT, 0, 0); top = a.paint(a.box(138, 72, 169, 81), (74, 142, 140), l)
    a.text(153 - wide("One a") // 2, 73, "One a", (255, 248, 230), clip=top); a.text(153 - wide("day") // 2, 82, "day", RUST, clip=l)
    a.shape(a.box(137, 48, 170, 55), glass, OUT, 0, 1); l = a.shape(a.box(134, 44, 173, 51, 1), (214, 166, 112), OUT, 1, 1); a.paint(a.box(139, 47, 160, 48), dk((214, 166, 112), .2), l)


def wide(t): return sum(len((crt.GLYPHS.get(c) or ["..."])[0]) + 1 for c in t) - 1


LOAF = polish.sprite("""
...#######...
.####.##.###.
###.##.##.###
#############
#############
.###########.""")
TREE = polish.sprite("""
...####....
.########..
####.######
.##..#####.
...##......
....##.....
...##......
#########..
.#######...""")
WRENCH = polish.sprite("""
.#...#.
##...##
##...##
#######
.#####.
..###..
..###..
..###..
..###..
.#####.
.##.##.
.#####.""")


def books(a):
    bread, green, orange = (240, 214, 160), (60, 104, 84), (226, 120, 62)
    b = a.book(178, 76, 258, 101, orange, bands=False); a.paint(a.bits(WRENCH, 183, 82), PAPER, b)
    a.text(205, 80, "DIY", PAPER, clip=b); a.text(194, 89, "REPAIRS", PAPER, clip=b)
    b = a.book(182, 52, 258, 77, green, bands=False); a.paint(a.bits(TREE, 187, 60), (170, 214, 140), b)
    a.text(209, 56, "Art of", (214, 226, 196), clip=b); a.text(204, 65, "BONSAI", (250, 214, 120), clip=b)
    b = a.book(176, 28, 256, 53, bread, bands=False); a.paint(a.bits(LOAF, 205, 32), (190, 116, 62), b)
    a.text(211 - wide("SOURDOUGH") // 2, 41, "SOURDOUGH", (142, 76, 46), clip=b)


def charger(a, percent=80):
    """A phone held up by a magnetic charger, to scale (7.3 x 14.6 cm). You stand on its top edge, 88 up from the
    desk. The game would write the time and fill the battery, with a bolt while the Miyoo charges."""
    x0, x1, y0, y1, mid = 267, 303, 13, 85, 285; silver = (214, 212, 222)
    a.shape(a.box(mid - 21, 95, mid + 21, 101, 3), silver, OUT, 1, 2)                          # the foot
    a.shape(a.box(mid - 5, 78, mid + 5, 97), silver, OUT, 1, 3); a.paint(a.box(mid - 4, 86, mid + 4, 88), dk(silver, .4))
    a.shape(a.box(x0, y0, x1, y1, 6), (72, 66, 86), OUT, 1, 1)
    g = a.box(x0 + 3, y0 + 3, x1 - 3, y1 - 3, 4); a.paint(g, (46, 60, 104))                     # the screen
    for y, c in ((34, (74, 84, 136)), (50, (128, 104, 150)), (62, (206, 130, 134)), (71, (246, 176, 124))): a.paint(a.box(x0, y, x1, y1), c, g)
    a.paint(a.poly([(x0, 76), (276, 69), (287, 75), (296, 70), (x1, 74), (x1, y1), (x0, y1)]), (62, 58, 100), g)
    a.paint(a.box(mid - 4, y0 + 5, mid + 4, y0 + 7, 1), OUT)                                   # the camera
    t = "" if BLANK else "10:10"; a.text(mid - wide(t) // 2, 23, t, (255, 250, 236))
    # the battery: five cells, upright, as on the old robot
    a.paint(a.box(mid - 3, 34, mid + 3, 37), (255, 250, 236)); b = a.box(mid - 8, 36, mid + 8, 65, 2); a.paint(b, (255, 250, 236)); a.paint(inner(b), (40, 40, 72))
    for k in range(5):
        if percent > k * 20 and not BLANK: a.paint(a.box(mid - 6, 59 - k * 5, mid + 6, 63 - k * 5), (225, 70, 60) if percent <= 20 else (104, 210, 98))


def calendar(a, month="DEC", day="23", week="WED"):
    """A tear-off calendar: one page a day. The game would write today's date."""
    x0, x1, y0 = 312, 366, 47
    a.shape(a.box(x0, 95, x1 + 3, 101, 1), WALNUT, OUT, 1, 1)
    for k in (3, 2, 1): a.paint(a.box(x0 + 2 + k, y0 + 4, x1 - 3 + k, 96), OUT if k == 3 else (222, 210, 188) if k == 2 else (250, 244, 228))
    a.shape(a.box(x0 + 2, y0 + 4, x1 - 3, 96), (254, 250, 238), OUT, 0, 0)
    if BLANK: month = day = week = ""
    t = lambda s: sum(len(crt.GLYPHS[c][0]) + 1 for c in s) - 1; mid = (x0 + x1) // 2
    a.text(mid - t(week) // 2, 86, week, PENCIL); a.text(mid - t(day), 65, day, RUST, 2); a.paint(a.box(x0 + 7, 83, x1 - 8, 84), (222, 210, 188))
    a.shape(a.box(x0, y0, x1, y0 + 14, 1), RUST, OUT, 1, 1); a.text(mid - t(month) // 2, y0 + 4, month, PAPER)
    rag = ImageDraw.Draw(a.im); rnd = random.Random(2)                                         # what's left of yesterday
    for x in range(x0 + 3, x1 - 4): rag.line([(x, y0 + 14), (x, y0 + 14 + rnd.randint(0, 2))], fill=(236, 226, 204))
    curl = a.poly([(x1 - 3, 86), (x1 - 3, 96), (x1 - 13, 96)]); a.paint(curl, (226, 214, 192)); a.paint(a.line([(x1 - 4, 86), (x1 - 13, 95)], 1.2, smooth=False), OUT)


@art("pile", 369, 101)
def pile(a): timer(a); jar(a); books(a); calendar(a); charger(a)


# =================== the back of the desk (no dark outlines) ===================

@art("bag", 151, 161, True)
def tote(a):
    """A floppy canvas tote with long thin straps, full of shopping. The name goes at y 68 to 86."""
    c, navy = (226, 202, 160), (72, 90, 134); a.shadow(6, 148)
    for pts, w in (([(38, 52), (33, 20), (24, 6)], 9), ([(41, 52), (42, 22), (48, 5)], 9), ([(36, 52), (28, 28), (14, 18)], 8)): a.shape(a.line(pts, 5, w), (112, 168, 96), None, 1, 2)     # greens
    for x in (36, 40): a.paint(a.line([(x, 52), (x - 1, 30)], 2), (214, 230, 178))
    m = a.poly([(13, 45), (30, 42), (52, 46), (76, 48), (100, 45), (124, 42), (138, 46), (139, 90), (144, 140), (139, 158), (128, 161), (20, 161), (9, 157), (6, 138), (11, 90)])
    b = a.shape(m, c, None, 2, 4)
    a.paint(less(both(b, shift(b, 0, 7)), shift(b, 0, 8)), dk(c, .2), b)                                              # the hem
    for p, w in (([(12, 128), (30, 138), (40, 156)], 3), ([(140, 122), (122, 134), (112, 157)], 3), ([(14, 100), (24, 108), (27, 118)], 2), ([(138, 94), (130, 104), (128, 114)], 2), ([(58, 158), (76, 150), (96, 156)], 2.4)): a.paint(a.line(p, w), dk(c, .13), b)
    s = [(27, 48), (25, 82), (34, 108), (56, 120), (76, 122), (96, 120), (117, 108), (125, 82), (123, 48)]            # the front strap, flopped down round the name
    a.paint(shift(a.line(s, 5), 1, 2), dk(c, .22), b); a.shape(a.line(s, 5), navy, None, 1, 1)
    for x in (27, 123): a.shape(a.box(x - 4, 48, x + 4, 58), navy, None, 1, 1); a.paint(a.line([(x - 2, 50), (x + 2, 56)], 1), lt(navy, .5)); a.paint(a.line([(x + 2, 50), (x - 2, 56)], 1), lt(navy, .5))
    a.shape(a.ell(44, 139, 8), MUSTARD, None, 1, 1); a.dots([(41, 137), (47, 137), (41, 141), (42, 142), (43, 142), (44, 142), (45, 142), (46, 142), (47, 141)], DARK)
    a.shape(a.star(66, 142, 9, .5), RUST, None, 1, 1)


@art("mitt", 176, 126, True)
def games(a):
    """A disc, a table tennis bat and three balls, to scale: the disc is 27.3 cm (Discraft's Ultra-Star), the bat
    15 cm wide and a ball 4 cm. 4.5 half-size pixels to a centimetre. Bigger than the mitt it replaces."""
    a.shadow(4, 174); c = (104, 186, 190); x, y = 112, 63.5
    d = a.shape(a.ell(x, y, 61.5), c, None, 2, 5)
    for q in (56, 52, 48, 44): a.paint(less(a.ell(x, y, q), a.ell(x, y, q - 1.2)), dk(c, .16), d)
    a.paint(a.ell(x, y, 34), (255, 244, 220), d); a.paint(a.star(x, y, 29, .56, 12), MUSTARD, d); a.paint(a.ell(x, y, 14), RUST, d); a.paint(a.ell(x, y, 9), (255, 244, 220), d)
    t = math.radians(-10); wood = (222, 176, 120); P = lambda u, v: (38 + u * math.cos(t) - v * math.sin(t), 90 + u * math.sin(t) + v * math.cos(t))
    a.paint(shift(a.ell(38, 90, 34), 3, 0), dk(c, .24), d)
    a.shape(a.poly([P(-7, -28), P(7, -28), P(8, -78), P(-8, -78)]), wood, None, 1, 2); a.paint(a.poly([P(-1, -34), P(1, -34), P(1, -77), P(-1, -77)]), dk(wood, .2))
    a.shape(a.ell(38, 90, 34), wood, None, 1, 2)
    f = a.shape(a.ell(38, 90, 32), (214, 74, 66), None, 1, 3); a.paint(a.poly([P(-36, -21), P(36, -21), P(12, -40), P(-12, -40)]), wood, a.ell(38, 90, 32.5))
    for bx, col in ((82, WHITE), (102, (250, 170, 80)), (150, WHITE)): b = a.shape(a.ell(bx, 116.5, 9), col, None, 1, 3); a.paint(a.ell(bx - 3, 113, 2), WHITE, b)


@art("homework", 173, 24, True)
def mail(a):
    a.shadow(4, 170)
    for pts, c in (([(2, 21), (22, 9), (104, 9), (92, 21)], (236, 216, 184)), ([(40, 18), (60, 5), (142, 5), (130, 18)], (252, 248, 238))):
        m = a.poly(pts); a.paint(shift(m, 0, 2), dk(c, .28)); a.paint(m, c); a.paint(less(m, shift(m, 1, 1)), WHITE, m)
    a.paint(a.poly([(72, 12), (77, 9), (106, 9), (102, 12)]), (184, 210, 226)); a.paint(a.box(120, 7, 130, 10), RUST)
    a.paint(a.line([(14, 18), (62, 14)], 3), INK); a.paint(a.box(48, 13, 56, 16), BRASS)
    for x in (134, 155): m = less(a.ell(x, 14, 9.5, 7.5), a.ell(x, 14, 7.5, 5.6)); a.tint(a.ell(x, 14, 8, 6), (220, 236, 240), .6); a.paint(m, (120, 74, 60))
    a.paint(a.box(143, 11, 147, 13), (120, 74, 60)); a.paint(a.line([(126, 11), (112, 17)], 2), (120, 74, 60))


def mushroom(lit):
    a = Art(98, 108); c = (228, 120, 74); a.shadow(20, 84)
    if lit:
        for r, k in ((48, .2), (40, .24)): a.paint(both(a.ell(50, 66, r, r * .8), a.box(0, 58, 98, 105)), (255, 224, 140, int(255 * k)))
    a.shape(a.poly([(41, 56), (59, 56), (62, 88), (72, 104), (72, 107), (28, 107), (28, 104), (38, 88)]), (255, 238, 190) if lit else OAT, None, 1, 3)
    a.paint(a.ell(50, 58, 38, 7), (255, 236, 160) if lit else dk(c, .4))
    d = both(a.ell(50, 57, 44, 40), a.box(0, 0, 98, 58)); d = a.shape(d, lt(c, .2) if lit else c, None, 1, 4)
    a.paint(a.box(0, 55, 98, 58), dk(c, .16), d); a.paint(a.line([(16, 44), (22, 32), (34, 23)], 4), lt(c, .6), d)
    return a.im


@art("lamp", 98, 108, True)
def lamp(a): a.im = mushroom(False)
@art("lamp_night", 98, 108, True)
def lamp_night(a): a.im = mushroom(True)


def cat_frame(swing):
    """A real cat on a shelf. Its tail swings beside the clock. The clock's middle is where the game draws hands."""
    a = Art(80, 128); c, edge = (230, 150, 86), (178, 98, 52)
    pts = [(62, 27), (67, 28)] + [(71.5 + swing * 4.5 * (i / 8) ** 1.4, 33 + i * 4) for i in range(9)]; x, y = pts[-1]; t = a.shape(a.line(pts + [(x + swing * 1.5, y + 4)], 6, 5), c, None, 1, 2)
    for i in (4, 6, 8, 10): (x, y) = pts[i]; a.paint(a.line([(x - 5, y), (x + 5, y + swing)], 2), dk(c, .28), t)
    b = a.shape(union(a.ell(43, 23, 24, 13), a.box(22, 22, 66, 35, 5)), c, None, 1, 3)
    for x in (42, 50, 58): a.paint(a.line([(x, 8), (x + 3, 18)], 2.4), dk(c, .26), b)
    for s in (-1, 1): a.shape(a.poly([(22 + s * 14, 2), (22 + s * 15, 16), (22 + s * 4, 9)]), c, None, 1, 1); a.paint(a.poly([(22 + s * 12, 6), (22 + s * 12.4, 13), (22 + s * 7, 10)]), PINK)
    h = a.shape(a.ell(22, 19, 16, 12.6), c, None, 1, 2)
    for x in (18, 22, 26): a.paint(a.box(x, 7, x + 1, 12), dk(c, .28), h)
    a.paint(union(a.ell(18.5, 24, 5, 4.2), a.ell(25.5, 24, 5, 4.2)), (255, 240, 214), h)
    for ex in (15, 29): a.paint(a.box(ex - 3, 18, ex + 3, 19), edge); a.dots([(ex - 3, 17), (ex + 2, 17)], edge)                   # nearly asleep
    a.paint(a.box(20, 21, 24, 23), (232, 112, 122)); a.dots([(22, 23), (20, 25), (21, 25), (23, 25), (24, 25)], edge)
    for x in (16, 28): a.shape(a.box(x - 4, 30, x + 5, 35, 2), (255, 240, 214), None, 0, 1)
    a.shape(a.box(0, 35, 67, 39, 1), WALNUT, None, 1, 1)      # it ends before the tail, which hangs past it
    a.paint(a.ell(40.5, 63.5, 19), BLACK); f = a.paint(a.ell(40.5, 63.5, 16.8), (255, 252, 244)); a.paint(less(f, shift(f, 1, 1)), (226, 216, 204), f)
    for k in range(12):
        an = k * math.pi / 6; x, y = 40 + 13.6 * math.sin(an), 63 - 13.6 * math.cos(an)
        a.paint(a.box(round(x), round(y), round(x) + 1 + (k % 3 == 0), round(y) + 1 + (k % 3 == 0)), BLACK)
    return a.im


@art("cat", 720, 128, True)
def cat(a):
    for k in range(9): a.im.paste(cat_frame(k / 4 - 1), (k * 80, 0))


def window(a, plant):
    x, y, w, h = 26, 16, 136, 128; f = (70, 66, 76)
    a.paint(a.box(x - 6, y - 6, x + w + 9, y + h + 11), dk(WALL, .1)); a.shape(a.box(x - 5, y - 5, x + w + 5, y + h + 3), f, None, 1, 1)
    a.im.paste((0, 0, 0, 0), (0, 0), a.box(x, y, x + w, y + h))
    for gx in (x + w // 3 - 1, x + 2 * w // 3): a.paint(a.box(gx, y, gx + 3, y + h), f); a.paint(a.box(gx, y, gx + 1, y + h), lt(f, .3))
    a.paint(a.box(x, y + 36, x + w, y + 39), f); a.paint(a.box(x, y + 36, x + w, y + 37), lt(f, .3))
    a.shape(a.box(x - 11, y + h, x + w + 11, y + h + 7, 1), (208, 158, 110), None, 1, 2)
    if plant:
        px, base_ = 60, y + h; rnd = random.Random(4)
        for k, (ex, ey) in enumerate(((44, 120), (52, 108), (66, 104), (76, 114), (84, 126), (48, 134), (80, 138), (60, 112))):
            c = (92, 158, 106) if k % 2 else (124, 182, 112); a.paint(a.line([(px + 3, base_ - 12), ((px + ex) / 2, ey - 2), (ex, ey)], 1.4), dk(c, .2))
            l = a.ell(ex, ey, 6.2, 4.6, rnd.randint(-40, 40)); a.shape(l, c, None, 1, 1)
        for vx, n in ((50, 3), (76, 2)):
            for k in range(n): a.shape(a.ell(vx + (k % 2) * 4, base_ - 8 + k * 7, 4, 3.2, 30 - 60 * (k % 2)), (92, 158, 106), None, 1, 1)
        a.shape(a.box(px - 9, base_ - 16, px + 13, base_, 3), (250, 244, 232), None, 0, 3); a.paint(a.box(px - 9, base_ - 8, px + 13, base_ - 6), INK)
    cloth = (206, 214, 196)
    a.paint(a.box(2, 3, 187, 5), f)
    for ex in (2, 187): a.paint(a.ell(ex, 4, 2.6), f)
    for s in (0, 1):
        F = (lambda q: q) if not s else (lambda q: 189 - q)
        m = a.poly([(F(8), 6), (F(41), 6), (F(37), 80), (F(39), 152), (F(5), 152)]); a.shape(m, cloth, None, 0, 1)
        for q in (13, 21, 29, 36):
            a.paint(a.line([(F(q), 6), (F(q - 1), 80), (F(q - 2), 152)], 2.6), dk(cloth, .12), m); a.paint(a.line([(F(q - 3), 6), (F(q - 4), 80), (F(q - 5), 152)], 1.3), lt(cloth, .55), m)
        for q in range(10, 42, 7): a.paint(a.box(F(q) - 1, 2, F(q) + 1, 8), f)


@art("window", 189, 155)
def window_plain(a): window(a, False)
@art("window_plant", 189, 155)
def window_plant(a): window(a, True)


@art("comics", 129, 95, True)
def records(a):
    """A wooden crate of records."""
    a.shadow(2, 128); wood = (206, 152, 104); x0, x1, lip = 6, 123, 50
    a.paint(a.box(x0 + 2, lip - 8, x1 - 2, lip + 4), dk(wood, .45))
    def sleeve(x, y, w, col): m = a.box(x, y, x + w, lip + 6); a.paint(shift(m, -1, 0), dk(wood, .5)); return a.shape(m, col, None, 1, 1)
    for x, y, c in ((12, 16, FOREST), (18, 12, MUSTARD), (24, 15, INK), (99, 15, RUST), (93, 11, (96, 168, 164)), (87, 14, OAT)): sleeve(x, y, 20, c)
    disc = a.ell(74, 34, 29); a.shape(disc, (56, 50, 66), None, 1, 0)                          # one record half out of its sleeve
    for q in (25, 21, 17): a.paint(less(a.ell(74, 34, q), a.ell(74, 34, q - 1)), (86, 80, 98), disc)
    f = sleeve(31, 9, 60, (250, 236, 208))
    for q, c in ((25, RUST), (20, (236, 142, 84)), (15, MUSTARD), (10, (250, 226, 150))): a.paint(a.ell(61, 47, q), c, f)
    a.text(36, 14, "SUNDAYS", (120, 74, 66), clip=f)
    for y in (lip, lip + 16, lip + 32): b = a.shape(a.box(x0, y, x1, y + 13, 1), wood, None, 1, 2); a.paint(a.box(x0 + 14, y + 5, x0 + 50, y + 6), dk(wood, .14), b); a.paint(a.box(x0 + 70, y + 8, x0 + 98, y + 9), dk(wood, .14), b)
    for y in (lip + 13, lip + 29): a.paint(a.box(x0 + 2, y, x1 - 2, y + 3), dk(wood, .5))
    for x in (x0, x1 - 9):
        a.shape(a.box(x, lip, x + 9, 95, 1), lt(wood, .12), None, 1, 2)
        for y in (lip + 6, lip + 22, lip + 38): a.paint(a.box(x + 4, y, x + 6, y + 2), dk(wood, .5))
    sticky(a, 45, 64, 40, 20, "green", dk(FOREST, .1)); a.text(50, 70, "Vinyl", PENCIL)


@art("dino", 135, 106, True)
def planter(a):
    """The T. rex as a glazed pot, with a fern growing out of its back."""
    d = Art(135, 106); pp.dino(d); q = d.im.load(); lo, mid, hi = (54, 104, 126), (92, 160, 176), (206, 236, 232)
    for y in range(106):
        for x in range(135):
            *c, al = q[x, y]
            if al < 255: continue
            v = (c[0] * .3 + c[1] * .59 + c[2] * .11) / 255
            q[x, y] = (mix(lo, mid, max(0, min(1, (v - .3) / .33))) if v < .63 else mix(mid, hi, min(1, (v - .63) / .3))) + (255,)
    for ex, ey, k in ((6, 40, 0), (16, 20, 1), (34, 5, 0), (56, 4, 1), (70, 16, 0), (24, 52, 1)):  # fronds
        c = ((104, 168, 104), (134, 190, 112))[k]; mx, my = (52 + ex) / 2, min(ey, 50) - 2; spine = curve([(52, 58), (mx, my + 8), (ex, ey)], 8)
        for n, (x, y) in enumerate(spine[2:-1]):
            L = 7.5 * math.sin(math.pi * (n + 2.5) / (len(spine) + 1))
            for sgn in (-1, 1): a.paint(a.line([(x, y), (x + sgn * L * .7, y + L * .75)], 2.2, 1.2), c if n % 2 else dk(c, .12))
        a.paint(a.line(spine, 1.4, smooth=False), lt(c, .4))
    a.im.alpha_composite(d.im)
    a.paint(a.ell(52, 60, 13, 4.6, -40), lt(mid, .4)); a.paint(a.ell(52.5, 60, 10.5, 3, -40), (96, 70, 62))      # the opening
    for x, y, t in ((46, 57, -30), (55, 50, 20)): a.shape(a.ell(x, y, 3.4, 7, t), (104, 168, 104), None, 1, 1)


@art("cars", 165, 62, True)
def coffee(a):
    """A kettle with a long thin spout, a dripper on its jug, and a mug."""
    a.shadow(4, 66); a.shadow(74, 116); a.shadow(122, 163); k = (84, 78, 96)
    a.paint(a.line([(46, 48), (58, 46), (62, 32), (68, 20), (76, 18)], 5, 3), dk(k, .1))
    a.paint(less(a.ell(12, 36, 12, 15), a.ell(13, 36, 7.5, 10)), WALNUT)
    b = a.shape(a.poly([(18, 22), (44, 22), (54, 60), (8, 60)]), k, None, 2, 4); a.paint(a.box(6, 56, 58, 58), dk(k, .3), b)
    a.shape(a.poly([(17, 22), (21, 17), (41, 17), (45, 22)]), k, None, 1, 1); a.shape(a.ell(31, 14, 4), WALNUT, None, 1, 1)
    glass = (206, 226, 228); g = a.shape(a.poly([(84, 32), (106, 32), (108, 38), (116, 54), (113, 60), (77, 60), (74, 54), (82, 38)]), glass, None, 1, 2)
    a.paint(a.box(70, 47, 120, 60), (120, 74, 54), inner(g, 2)); a.paint(a.box(70, 47, 120, 48), (176, 120, 82), inner(g, 2)); a.paint(a.line([(82, 44), (79, 53)], 2), WHITE)
    a.shape(a.poly([(76, 12), (114, 12), (101, 30), (89, 30)]), (250, 244, 232), None, 1, 3); a.shape(a.box(83, 29, 107, 33, 1), (250, 244, 232), None, 1, 1)
    a.paint(a.poly([(79, 12), (82, 7), (108, 7), (111, 12)]), (222, 190, 146))
    a.paint(less(a.ell(155, 45, 9, 9), a.ell(154, 45, 5, 5)), dk(RUST, .1)); m = a.shape(a.box(124, 32, 153, 60, 4), RUST, None, 1, 3); a.paint(a.box(120, 49, 156, 60), (250, 236, 208), m); a.paint(a.box(124, 48, 153, 49), dk(RUST, .3), m)
    for x in (133, 142): a.paint(a.line([(x, 27), (x - 2, 22), (x + 2, 16), (x, 10)], 1.6), (228, 222, 220))


CREAM = (246, 238, 220)
DIAL = (101, 43)


@art("player", 134, 76)
def radio(a):
    """A modern table radio: a plain walnut frame, a cream face, a round speaker and one big dial. The game writes the
    song along the top, lights the ring of dots for the volume, turns the dial and blinks the green light."""
    for x in (18, 104): a.shape(a.box(x, 71, x + 12, 76), DARK, OUT, 0, 0)
    a.shape(a.box(0, 0, 134, 74, 2), WALNUT, OUT, 1, 2)
    for x, y, w in ((12, 2, 26), (60, 3, 34), (104, 2, 14), (30, 70, 40), (88, 70, 24)): a.paint(a.box(x, y, x + w, y + 1), dk(WALNUT, .16))
    a.paint(a.box(4, 4, 130, 70, 1), OUT); a.paint(a.box(5, 5, 129, 69), CREAM); a.paint(a.box(5, 5, 129, 6), dk(CREAM, .16))
    g = a.paint(a.ell(32, 43, 23), dk(CREAM, .42)); g = a.paint(a.ell(32, 43, 22), (190, 180, 150))
    a.dots([(x, y) for y in range(21, 66, 2) for x in range(8 + (y // 2 % 2), 56, 2)], (128, 116, 100), inner(g))
    cx, cy = DIAL; a.paint(a.ell(cx, cy, 19.5), (150, 150, 164)); a.paint(a.ell(cx, cy, 18.5), (208, 212, 220)); a.paint(both(a.ell(cx, cy, 18.5), a.ell(cx - 2, cy - 3, 17)), (232, 234, 240))
    a.shape(a.ell(cx, cy, 12.5), (92, 74, 78), OUT, 1, 2)
    for y in (32, 54): k = a.shape(a.ell(66, y, 5.5), (92, 74, 78), OUT, 1, 1); a.paint(a.line([(66, y), (69, y - 3)], 1), CREAM, k)
    a.paint(a.box(65, 42, 67, 44), dk(CREAM, .35))


@art("consoles", 104, 78)
def collection(a):
    """A wide pen holder with the note on it. 46 high like the taller wooden block; what's in it is behind you when you stand on the rim."""
    def stick(x, y, lean, w, c): m = a.line([(x, y), (x + lean, 40)], w, smooth=False); return a.shape(m, c, OUT, 1, 1)
    r_ = stick(14, 4, 3, 11, (232, 196, 124))                                                  # a wooden ruler
    for k in range(7): a.paint(a.box(9, 8 + k * 4, 13 if k % 2 else 15, 9 + k * 4), dk((232, 196, 124), .45), inner(r_))
    m = stick(29, 9, -3, 6, MUSTARD); a.paint(a.box(20, 0, 40, 13), (240, 150, 150), inner(m)); a.paint(a.box(20, 13, 40, 16), (206, 206, 216), inner(m))   # a pencil, rubber up
    m = stick(39, 14, 1, 6, INK); a.paint(a.box(30, 0, 50, 19), dk(INK, .3), inner(m)); a.paint(a.box(41, 18, 42, 29), (214, 212, 222), m)                 # a pen with a clip
    a.shape(a.poly([(50, 14), (54, 4), (58, 14)]), (240, 212, 170), OUT, 0, 0); a.paint(a.box(53, 6, 55, 9), RUST); stick(54, 14, 0, 8, RUST)              # a sharp coloured pencil
    for cx in (68, 80): a.paint(less(a.ell(cx, 20, 7.5, 9.5), a.ell(cx, 20, 2.6, 4.6)), OUT); a.paint(less(a.ell(cx, 20, 6.5, 8.5), a.ell(cx, 20, 3.6, 5.6)), (236, 142, 84))   # scissors
    a.shape(a.poly([(69, 27), (79, 27), (77, 40), (71, 40)]), (236, 142, 84), OUT, 1, 1)
    m = stick(94, 8, -3, 8, (96, 168, 164)); a.paint(a.box(80, 0, 104, 18), (60, 116, 120), inner(m))                                                      # a marker
    c = (92, 142, 112); b = a.shape(a.box(0, 32, 104, 78, 3), c, OUT, 1, 3); a.paint(a.box(1, 36, 103, 37), dk(c, .22), b); a.paint(a.box(1, 73, 103, 77), (206, 152, 104), inner(b)); a.paint(a.box(1, 72, 103, 73), OUT)
    if BLANK: return
    sticky(a, 1, 40, 101, 27, "pink"); a.text(16, 42, "The Collection", PENCIL); a.text(5, 52, "Please don't touch", (196, 44, 60))


def bed(a, x=0, y=0):
    """The sign for My Room, 24 x 17: a low bed with a padded headboard."""
    B = lambda x0, y0, w, h, c: a.paint(a.box(x + x0, y + y0, x + x0 + w, y + y0 + h), c)
    B(0, 1, 5, 14, OUT); B(1, 2, 3, 12, RUST); B(1, 2, 3, 1, lt(RUST, .5)); B(1, 6, 3, 1, dk(RUST, .25)); B(1, 10, 3, 1, dk(RUST, .25))
    B(4, 7, 20, 8, OUT); B(5, 12, 18, 2, (214, 166, 112)); B(6, 15, 2, 2, OUT); B(20, 15, 2, 2, OUT)
    B(5, 9, 18, 3, (255, 250, 238)); B(4, 4, 8, 5, OUT); B(5, 5, 6, 4, (255, 250, 238)); B(5, 8, 6, 1, (222, 212, 214))
    B(11, 5, 13, 7, OUT); B(12, 6, 11, 6, (150, 186, 156)); B(12, 6, 11, 1, lt((150, 186, 156), .5)); B(12, 6, 2, 6, (226, 238, 222)); B(18, 6, 3, 6, MUSTARD)


# ---- things the code draws: the cartridge holders, the radio's moving parts and the update note
CARTS = [((134, 170, 112), "t", 1, 0), ((168, 168, 184), "s", 0, 1), ((66, 66, 92), "q", 1, 0), ((210, 98, 76), "t", 0, 1), ((234, 216, 174), "s", 1, 0), ((88, 128, 186), "", 0, 1)]
MINE = (("GB", "GB", 26), ("GBA", "GBA", 36), ("SFC", "SFC", 30), ("MD", "MD", 30), ("PSX", "PS", 38), ("ARCADE", "ARC", 28))


def holder(a, x, first=0, lit=-1):
    """A walnut holder of six, as draw_holder and draw_cart in src/desk.c do it, starting at x. Returns its right end."""
    import console_icons as ci
    back, col, floor = dk(WALNUT, .35), WALNUT, 194; walls, spots = [x - 14], []
    for _, _, w in MINE: spots.append((x, w)); x += w + 28; walls.append(x - 14)
    hgt = max(w for _, w in spots) * 3 * 6 // 10; top = floor - hgt; x0, x1 = walls[0] - 4, walls[-1] + 4
    a.shape(a.box(x0, top, x1 + 1, floor + 1), back, OUT, 1, 0)
    for y in range(floor - 12, top, -14): a.paint(a.box(x0 + 1, y, x1, y + 1), dk(back, .2))
    for k, ((cid, label, _), (cx, w)) in enumerate(zip(MINE, spots)):
        c, cut_, right, grab = CARTS[(k + first) % 6]; bot = floor; t = bot - w * 3; n = 7 if cut_ else 0; X0, X1 = cx, cx + w + 1
        if k == lit: a.paint(a.box(X0 - 7, t - 19, X1 + 7, bot, 5), (255, 236, 170)); a.paint(a.box(X0 - 4, t - 16, X1 + 4, bot, 5), (255, 222, 130))
        m = a.box(X0, t, X1, bot); e = X1 if right else X0; sg = -1 if right else 1
        if cut_ == "t": m = less(m, a.poly([(e, t), (e + sg * 8, t), (e, t + 8)]))
        if cut_ == "s": m = less(m, a.box(min(e, e + sg * 7), t, max(e, e + sg * 7), t + 7))
        if cut_ == "q": m = less(m, less(a.box(min(e, e + sg * 7), t, max(e, e + sg * 7), t + 7), a.ell(e + sg * 7, t + 7, 7)))
        b = a.shape(m, c, OUT, 1, 1); ic = ci.ICONS[cid]().rotate(90, expand=True); nm = wide(label); iy1 = bot - 6 - nm - 6; iy0 = iy1 - ic.height
        for y in range(t + 10, iy0 - 4, 4 if grab else 3):
            if grab: [a.paint(a.box(q, y, q + 2, y + 2), dk(c, .25), b) for q in range(X0 + 4 + (y // 4 % 2) * 2, X1 - 5, 4)]
            else: a.paint(a.box(X0 + 4, y, X1 - 4, y + 1), dk(c, .25), b)
        tmp = Image.new("RGBA", a.im.size); tmp.paste(ic, (X0 + (w + 1 - ic.width) // 2, iy0)); a.im.alpha_composite(tmp)
        t9 = Art(nm + 4, 9); t9.text(0, 0, label, OUT if sum(c) > 400 else (255, 250, 232)); up_ = t9.im.rotate(90, expand=True)
        tmp = Image.new("RGBA", a.im.size); tmp.paste(up_, (X0 + w // 2 - 3, bot - 6 - up_.height)); a.im.alpha_composite(tmp)
    a.shape(a.box(x0, floor, x1 + 1, 202), col, OUT, 1, 1)
    for g in walls: a.shape(a.box(g - 3, top, g + 4, floor + 1), col, OUT, 1, 1)
    return x1


def radio_live(a, x, song="Napping on a Cloud", volume=5):
    """What the game adds to the radio: its four buttons, the song, the volume and the dial. x: its left edge."""
    y0 = 127
    for k in range(4):
        bx = x + 3 + k * 32 + 1; a.shape(a.box(bx, y0 - 10, bx + 30, y0 + 1, 2), CREAM, OUT, 1, 1); m = bx + 15
        if k < 2: q = 1 if k else -1; a.paint(a.poly([(m - 4 * q, y0 - 8), (m + 3 * q, y0 - 4.5), (m - 4 * q, y0 - 1)]), DARK); a.paint(a.box(m + 3 * q, y0 - 8, m + 3 * q + 2, y0 - 1), DARK)
        else: a.paint(a.box(m - 3, y0 - 5, m + 4, y0 - 3), DARK); (a.paint(a.box(m - 1, y0 - 8, m + 2, y0 - 1), DARK) if k == 3 else None)
    a.im.alpha_composite(P["player"], (x, y0)); a.text(x + 67 - wide(song) // 2, y0 + 7, song, PENCIL)
    cx, cy = x + DIAL[0], y0 + DIAL[1]; at = lambda k, d: (cx + d * math.sin(math.radians(k * 30 - 135)), cy - d * math.cos(math.radians(k * 30 - 135)))
    for k in range(10): X, Y = at(k, 22.8); X, Y = round(X - 1), round(Y - 1); a.paint(a.box(X, Y, X + 2, Y + 2), (222, 96, 60) if k < volume else dk(CREAM, .25))
    a.paint(a.line([at(volume - 1, 13.5), at(volume - 1, 18.5)], 1.6), DARK)
    a.paint(a.box(x + 65, y0 + 42, x + 67, y0 + 44), (76, 190, 104))


def update_note(a):
    for y, t, c in ((88, "UPDATE", (200, 244, 220)), (98, "AVAILABLE", (200, 244, 220)), (112, "V0.5.0", (255, 229, 138))): a.text(8, y, t, c)
    a.paint(a.box(43, 112, 47, 119), (255, 229, 138)); red = (196, 44, 60)
    sticky(a, 64, 94, 66, 26, "green"); a.text(70, 97, "New version", PENCIL); a.text(84, 108, "in Setup", red)
    a.paint(a.box(75, 107, 76, 115), red); a.paint(a.poly([(72, 112), (79, 112), (75.5, 116)]), red)


# =================== outside ===================

def block(a, x, top, w, wall, brick=False, gap=13):
    b = a.shape(a.box(x, top, x + w, 202), wall, None, 1, 4); a.paint(a.box(x - 2, top - 3, x + w + 2, top + 2), dk(wall, .25))
    if brick:
        for y in range(top + 5, 202, 4): a.dots([(q, y) for q in range(x + 2 + (y // 4 % 2) * 3, x + w - 4, 6)], dk(wall, .16), b)
    n = (w - 6) // gap; off = (w - n * gap + gap - 8) // 2
    for y in range(top + 9, 196, 19):
        for k in range(n): X = x + off + k * gap; a.paint(a.box(X - 1, y - 1, X + 9, y + 12), lt(wall, .5)); a.paint(a.box(X, y, X + 8, y + 11), pp.GLASS); a.paint(a.box(X, y + 5, X + 8, y + 6), lt(wall, .5))


def tower(a, x, top):
    for q in (x + 2, x + 9, x + 16): a.paint(a.box(q, top + 24, q + 2, top + 42), (112, 86, 84))
    a.paint(a.line([(x + 3, top + 40), (x + 17, top + 26)], 1), (112, 86, 84))
    b = a.shape(a.box(x, top + 8, x + 20, top + 27), (176, 122, 92), None, 1, 3)
    for q in range(x + 4, x + 20, 4): a.paint(a.box(q, top + 8, q + 1, top + 27), dk((176, 122, 92), .2), b)
    a.shape(a.poly([(x - 2, top + 9), (x + 10, top), (x + 22, top + 9)]), (120, 104, 116), None, 1, 1)


def city():
    a = Art(520, 202)
    for t in ((184, 62), (402, 58)): tower(a, *t)
    for v in ((-6, 92, 60, (226, 196, 160)), (56, 120, 44, (190, 112, 92), 1), (102, 84, 56, (168, 182, 200)), (160, 104, 64, (204, 124, 98), 1), (226, 128, 40, (236, 214, 176)),
              (268, 98, 52, (150, 168, 164)), (322, 116, 56, (190, 112, 92), 1), (380, 100, 58, (226, 196, 160)), (440, 122, 40, (168, 182, 200)), (482, 90, 46, (204, 124, 98), 1)): block(a, *v)
    for q in (232, 252): a.shape(a.box(q, 118, q + 8, 126), (150, 146, 156), None, 1, 1)
    a.paint(a.box(296, 76, 297, 96), (120, 110, 120)); a.paint(a.box(292, 81, 301, 82), (120, 110, 120))
    for i, (x, top, w) in enumerate(((20, 142, 46), (92, 150, 44), (206, 146, 48), (300, 146, 44), (356, 150, 48), (462, 146, 46))): pp.tree(a, x + w / 2, top, w, ((112, 176, 116), (140, 190, 112))[i % 2], i + 4)
    return a.im


def view(night):
    day = fade(city(), .24, pp.NEAR_TO)
    if not night: return day
    out = fade(day, .74, (26, 34, 76)); p, q = city().load(), out.load(); rnd = random.Random(6); on = {}
    for y in range(202):
        for x in range(520):
            if p[x, y][:3] == pp.GLASS:
                k = (x // 13, y // 19); on.setdefault(k, rnd.random() < .5)
                q[x, y] = (255, 212, 118, 255) if on[k] else (44, 54, 98, 255)
    return out


@art("near", 520, 202)
def near(a): a.im = view(False)
@art("near_night", 520, 202)
def near_night(a): a.im = view(True)


def skyline(a, night):
    rnd = random.Random(14)
    for c, lo, hi in (((186, 218, 238), 74, 112), ((168, 206, 228), 92, 128)) if not night else (((44, 54, 100), 74, 112), ((38, 46, 88), 92, 128)):
        x = -4
        while x < 520:
            w, t = rnd.randint(14, 34), rnd.randint(lo, hi); a.paint(a.box(x, t, x + w, 202), c)
            if rnd.random() < .3: a.paint(a.box(x + w // 2, t - 12, x + w // 2 + 1, t), c)
            if night: a.dots([(rnd.randint(x + 2, x + w - 2), rnd.randint(t + 3, 170)) for _ in range(6)], (226, 190, 120))
            x += w + rnd.randint(-2, 3)


def sky(a, night):
    hills = pp.hills; pp.hills = lambda *_: None
    (pp.sky_night if night else pp.sky)(a); pp.hills = hills; skyline(a, night)


@art("sky", 520, 202)
def sky_day(a): sky(a, False)
@art("sky_night", 520, 202)
def sky_dark(a): sky(a, True)


SWAYS = 5


def branch_frame(swing):
    """A small bird on a branch that comes in from the left of the window. swing -1 to 1: the tip moves about 2 up
    and down, the bird less, and the leaves a little more."""
    a = Art(84, 48); bark = (134, 104, 96); dy = lambda x: swing * 2.4 * (x / 80) ** 1.7
    at = lambda x, y: (x, y + dy(x)); main = [at(0, 38), at(18, 35), at(38, 31), at(58, 30), at(78, 24)]
    a.paint(a.line([at(30, 32), at(42, 38), at(52, 41)], 2.4, 1.4), dk(bark, .1)); a.paint(a.line([at(27, 33), at(34, 24), at(36, 16)], 2, 1.2), dk(bark, .1))
    b = a.paint(a.line(main, 4.6, 1.8), bark); a.paint(less(b, shift(b, 0, 1)), lt(bark, .35))
    for k, (x, y, t) in enumerate(((22, 40, 35), (33, 27, -40), (53, 44, 20), (46, 37, -20), (38, 13, -20), (30, 21, -60), (71, 31, 30), (80, 22, -30), (76, 18, -65))):
        c = ((120, 178, 118), (146, 196, 116))[k % 2]; X, Y = at(x, y); a.shape(a.ell(X, Y + swing * .5, 4.8, 2.5, t + swing * 7), c, None, 1, 1)
    X, Y = 62, round(28 + dy(62)); blue, chest = (74, 98, 156), (240, 154, 108)                # the bird, 17 long, a quarter of the cat
    a.paint(a.poly([(X - 5, Y - 5), (X - 12, Y - 1), (X - 11, Y + 1), (X - 3, Y - 2)]), dk(blue, .2))
    body = union(a.ell(X, Y - 5, 5.6, 4.8, -20), a.ell(X + 3.5, Y - 10, 3.8, 3.6)); m = a.shape(body, blue, None, 1, 0)
    a.paint(a.ell(X + 3.5, Y - 4.5, 3.6, 4), chest, m); a.paint(a.ell(X - 2, Y - 5, 3.6, 2.6, 25), dk(blue, .25), m)
    a.dots([(X + 5, Y - 11)], DARK); a.paint(a.box(X + 7, Y - 10, X + 9, Y - 9), MUSTARD); a.dots([(X, Y), (X + 2, Y)], dk(bark, .4))
    return a.im


@art("branch", 84 * SWAYS, 48)
def branch(a):
    for k in range(SWAYS): a.im.paste(branch_frame(k / 2 - 1), (k * 84, 0))


# =================== the mock-up ===================
P = {}


def draw(name):
    fn, w, h, prop = NEW[name]; a = Art(w, h); fn(a)
    return fade(a.im, .26, WALL) if prop else a.im


def build(pool):
    os.makedirs(TO, exist_ok=True)
    todo = [n for n in NEW if not sys.argv[1:] or n in sys.argv[1:] or not os.path.exists(os.path.join(TO, n + ".png"))]
    for name in NEW:
        if name not in todo: im = Image.open(os.path.join(TO, name + ".png")).convert("RGBA"); P[name] = im.resize((im.width // 2, im.height // 2), 0)
    for name, im in zip(todo, pool.map(draw, todo, chunksize=1)):
        _, w, h, _ = NEW[name]; P[name] = im
        P[name].resize((w * 2, h * 2), 0).save(os.path.join(TO, name + ".png"))
        old = os.path.join(HERE, "..", "..", "web", "desk", name + ".png")
        if os.path.exists(old) and name not in ("mitt", "phone", "cars", "consoles", "player"): assert Image.open(old).size == (w * 2, h * 2), (name, Image.open(old).size)
    P["poster"] = Image.open(os.path.join(HERE, "..", "..", "web", "desk", "poster_space.png")).convert("RGBA").resize((72, 92), 0)
    P["plane"] = Image.open(os.path.join(HERE, "..", "..", "web", "desk", "plane.png")).convert("RGBA").resize((110, 17), 0)


def todo_note(a, x0, y0):
    sticky(a, x0, y0, 116, 57, "yellow"); d = ImageDraw.Draw(a.im); red = (208, 54, 60)
    e = crt.text(d, x0 + 7, y0 + 7, "SAM'S ", PENCIL); b = e; e = crt.text(d, b, y0 + 7, "TO DOs", PENCIL)
    d.line([(b - 1, y0 + 10), (e, y0 + 10)], fill=red); d.line([(b - 1, y0 + 11), (e, y0 + 11)], fill=red)
    g = crt.text(d, e + 5, y0 + 5, "GAMES", red); d.line([(e + 5, y0 + 13), (g - 2, y0 + 13)], fill=red)
    for n, s, x, y in (("game", "860", 8, 24), ("console", "12", 70, 24), ("pad", "143 (17%)", 8, 36), ("clock", "209h", 70, 36), ("cup", "Frozen Squad ..", 8, 49)):
        i = ICON[n]; a.im.alpha_composite(i, (x0 + x, y0 + y - i.height // 2)); crt.text(d, x0 + x + i.width + 3, y0 + y - 3, s, PENCIL)


ICON = {}
def icons():
    """The stat icons and the bars, cut from a picture of the real game."""
    src = Image.open(os.path.join(HERE, "mock_update_picked.png")).convert("RGBA").resize((320, 240), 0)
    paper = {(255, 250, 232), (190, 214, 236)}
    for n, bx in dict(game=(66, 36, 75, 48), console=(128, 34, 138, 46), pad=(65, 49, 78, 59), clock=(127, 46, 139, 58), cup=(64, 61, 76, 73)).items():
        i = src.crop(bx); q = i.load()
        for y in range(i.height):
            for x in range(i.width):
                if q[x, y][:3] in paper: q[x, y] = (0, 0, 0, 0)
        ICON[n] = i.crop(i.getbbox())
    ICON["top"] = src.crop((215, 3, 320, 21)); ICON["bar"] = src.crop((0, 225, 320, 240)); ICON["die"] = src.crop((229, 69, 251, 91))


def game_card(a, cx, bottom, art_col, col2, name):
    w, h = 38, 54; x, y = cx - w // 2, bottom - h
    m = a.poly([(x, y), (x + w - 10, y), (x + w, y + 10), (x + w, y + h), (x, y + h)]); a.shape(m, (56, 72, 132), OUT, 1, 1)
    for k in range(3): a.paint(a.box(x + 6 + k * 5, y + 3, x + 9 + k * 5, y + 7), (250, 210, 110))
    i = a.box(x + 3, y + 10, x + w - 3, y + h - 3); a.paint(i, art_col); a.paint(a.ell(cx, y + 32, 10), col2, i); a.paint(a.box(x + 3, y + 42, x + w - 3, y + h - 3), dk(art_col, .4), i)
    n = sum(len((crt.GLYPHS.get(c) or ["..."])[0]) + 1 for c in name)
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1): a.text(cx - n // 2 + dx, y - 12 + dy, name, OUT)
    a.text(cx - n // 2, y - 12, name, (255, 250, 232))


def write_name(a, name, cx, cy):
    """The game's block letters, as draw_name_tag in src/desk.c does it."""
    # read from the file: importing name_letters.py draws all its pictures again
    B = dict(re.findall(r"^'(\w)': '([^']+)'", open(os.path.join(HERE, "name_letters.py")).read(), re.M))
    g = [B[c].split() for c in name]; x = cx - (sum(len(q[0]) for q in g) + 2 * (len(g) - 1)) // 2
    for q in g:
        y = cy - 10
        for row, h in zip(q, (1, 1, 3, 3, 1, 1, 3, 3, 1, 1)):
            for i, c in enumerate(row):
                if c == "#": a.paint(a.box(x + i, y, x + i + 1, y + h), (80, 92, 132))
            y += h
        x += len(q[0]) + 2


def screen(cam, hero, night=False, extra="", lit=-1, sway=2):
    c = cam / 2; a = Art(320, 240)
    def put(n, x, y, im=None):
        im = im or P[n]; t = Image.new("RGBA", (320, 240)); t.paste(im, (round(x), round(y))); a.im.alpha_composite(t)
    s = "_night" if night else ""
    put("sky" + s, -c * .01, 0); put("plane", 176, 34) if not night else None; put("near" + s, -c * .03, 0)
    off = -c * .116; wall = Art(320, 240); wall.paint(wall.box(0, 0, 320, 240), WALL)
    wins = [off + 145 + 13, off + 409 + 13]
    for x in wins: wall.im.paste((0, 0, 0, 0), (round(x), 24, round(x) + 136, 152))
    put(0, wins[0] - 2, 26, P["branch"].crop((sway * 84, 0, sway * 84 + 84, 48))) if not night else None      # moves with the window, so it always comes from its left
    a.im.alpha_composite(wall.im); put("window_plant", wins[0] - 26, 8); put("window", wins[1] - 26, 8); put("poster", off + 323, 44)
    put(0, off + 42, 9, P["cat"].crop((160 * 1, 0, 240, 128)))
    d = ImageDraw.Draw(a.im); hx, hy = round(off + 42) + 40, 72; d.line([(hx, hy), (hx - 6, hy - 4)], fill=BLACK, width=2); d.line([(hx, hy), (hx + 8, hy - 7)], fill=BLACK); d.rectangle([hx - 1, hy - 1, hx + 1, hy + 1], fill=RUST)
    at = -c * .13; put("lamp" + s, at + 14, 203 - 108); bx = round(at + 100); put("bag", bx, 203 - 161)
    write_name(a, "SAM", bx + 75, 203 - 161 + 77)
    put("mitt", at + 220, 203 - 126) ; put("homework", at + 250, 203 - 24)
    if night: a.tint(a.box(0, 0, 320, 202), (40, 40, 96), .09); put("lamp_night", at + 14, 203 - 108)
    # the desk
    a.paint(a.box(0, 202, 320, 240), (134, 84, 60)); a.paint(a.box(0, 202, 320, 212), (190, 130, 90)); a.paint(a.box(0, 202, 320, 203), OUT); a.paint(a.box(0, 212, 320, 213), (96, 58, 48))
    put(0, 71 - c, 203 - 72, P["phone"].crop((456, 0, 608, 72))); put("crt", -67 - c, 12)
    n = Art(330, 240); todo_note(n, 51, 24); put(0, -c, 0, n.im)
    put("can", 220 - c, 125); put(0, 229 - c, 69, ICON["die"]); put("chest", 322 - 44 - c, 203 - 78); put("pile", 406 - c, 102); put("pad", 415 - c, 174)
    for (x, y), ac, cc, nm in zip(((49, 36), (107, 80), (153, 112), (212, 144), (285, 176)), (RUST, INK, (70, 60, 90), FOREST, (92, 150, 170)), (MUSTARD, (130, 190, 220), PINK, (250, 230, 160), PAPER), ("Lost Comet", "Puzzle", "Bot Run", "Turbo Jungle", "Jolly Circuit")):
        X = 406 + x - c
        if -20 < X < 340: game_card(a, round(X), 202 - y // 2 - 18, ac, cc, nm)
    if extra == "update": n = Art(330, 240); update_note(n); put(0, -c, 0, n.im)
    if cam > 900: n = Art(660, 240); radio_live(n, 0); n.im.alpha_composite(P["consoles"], (148, 125)); holder(n, 300, 0, lit); put(0, 786 - c, 0, n.im)
    put(0, hero[0] - c - HERO.width // 2, hero[1] + 1 - HERO.height, HERO)
    a.im.alpha_composite(ICON["bar"], (0, 225)); a.im.alpha_composite(ICON["top"], (215, 3))
    return a.im.convert("RGB").resize((640, 480), 0)


def export():
    to = os.path.join(HERE, "..", "..", "web", "desk2026"); os.makedirs(to, exist_ok=True)
    with FORK.Pool(4) as pool:
        for name, im in zip(NEW, pool.map(draw, NEW)): im.resize((im.width * 2, im.height * 2), 0).save(os.path.join(to, name + ".png"), optimize=True)
    print("web/desk2026:", len(NEW), "pictures")


def main():
    global HERO
    with FORK.Pool(4) as pool: build(pool)
    icons(); here = os.getcwd(); os.chdir(os.path.join(HERE, "..", "character")); sys.path.insert(0, os.getcwd())
    import anim; HERO = anim.standing("happy"); HERO = HERO.crop(HERO.getbbox()); os.chdir(here)
    with FORK.Pool(4) as pool:                                  # forked, so each one has the pictures already
        shots = pool.starmap(screen, [(0, (240, 138)), (400, (455, 183)), (920, (406 + 212, 130)), (400, (455, 183), True),
                                       (0, (240, 138), False, "update"), (520, (455, 183)), (1560, (900, 202)), (2100, (1196, 202), False, "", 2)]
                              + [(300, (330, 128), False, "", -1, k) for k in range(SWAYS)])
    order = (2, 3, 3, 4, 4, 4, 3, 3, 2, 1, 1, 0, 0, 0, 1, 1)                                  # slower at each end, like a breeze
    clip = [shots[8 + k].crop((60, 0, 540, 260)).resize((960, 520), 0) for k in order]
    clip[0].save(os.path.join(HERE, "room2026_branch.gif"), save_all=True, append_images=clip[1:], duration=170, loop=0)
    for name, four in (("mock_room2026", shots[:4]), ("mock_room2026_2", shots[4:8])):
        out = Image.new("RGB", (1290, 970), (255, 255, 255))
        for k, s in enumerate(four): out.paste(s, (k % 2 * 650, k // 2 * 490))
        out.save(os.path.join(HERE, name + ".png"))
    # what only shows behind a long desk, the bed, and the storage boxes and radio up close
    a = Art(600, 260); a.paint(a.box(0, 0, 600, 260), WALL)
    for y in (134, 248): a.paint(a.box(0, y, 600, y + 12), (190, 130, 90)); a.paint(a.box(0, y - 1, 600, y), OUT)
    P["globe"] = Image.open(os.path.join(HERE, "..", "..", "web", "desk", "globe.png")).convert("RGBA").resize((106, 131), 0)
    x = 8
    for n in ("comics", "dino", "cars", "globe"): a.im.alpha_composite(P[n], (x, 135 - P[n].height)); x += P[n].width + 18
    n = Art(660, 240); radio_live(n, 0); a.im.alpha_composite(n.im.crop((0, 112, 140, 203)), (8, 158)); a.im.alpha_composite(P["consoles"], (160, 171)); a.im.alpha_composite(P["pad"], (284, 220))
    b = Art(26, 20); bed(b, 1, 1); a.im.alpha_composite(b.im.resize((104, 80), 0), (410, 172)); a.im.alpha_composite(b.im, (540, 230))
    a.im.convert("RGB").resize((1800, 780), 0).save(os.path.join(HERE, "room2026_closeup.png")); print("ok")


if __name__ == "__main__": export() if BLANK else main()
