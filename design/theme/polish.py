"""The Dec 22 redraw of the desk pictures (all but the cartridges).

Run: python3 design/theme/polish.py [names]   (needs Pillow)
Writes design/theme/polish/*.png; copy them to web/desk/ to use them. Every picture is the same size as
the one it replaced and keeps the spots the game draws on (clock hands, name, battery, reels, song label).
Kept from before, so not here: the search button, the mitt, the homework and the Faves and Recents notes.
The monitor's buttons and the notes on other pictures are drawn by the older scripts (crt.py, collection.py).
"""
import math, os, random, sys
from PIL import Image, ImageDraw
import crt, collection
from pixelkit import *

HERE = os.path.dirname(os.path.abspath(__file__))
TO = os.path.join(HERE, "polish")


# =================== things you can touch: dark outline, full colour ===================

@art("crt", 201, 190)
def monitor(a):
    beige = (236, 224, 196)
    a.book(0, 174, 195, 190, BLUE, pages=10); a.book(6, 160, 201, 175, RED, pages=10)
    # the foot
    foot = a.poly([(40, 151), (157, 151), (166, 161), (31, 161)])
    a.shape(foot, dk(beige, .14), OUT, 0, 2); a.paint(a.box(30, 153, 168, 155), dk(beige, .34), inner(foot))
    # the shell
    m = a.box(6, 0, 191, 153, 15)
    b = a.shape(m, beige, OUT, 1, 4, .8)
    a.paint(less(b, shift(b, 0, 2)), lt(beige, .7))
    # the glass, set into the front
    a.paint(a.box(15, 9, 181, 121, 14), dk(beige, .17)); a.paint(less(a.box(15, 9, 181, 121, 14), shift(a.box(15, 9, 181, 121, 14), -1, -1)), lt(beige, .7))
    a.paint(a.box(17, 11, 179, 119, 13), OUT)
    frame = a.paint(a.box(18, 12, 178, 118, 12), (52, 60, 82))
    g = a.paint(a.box(21, 15, 175, 115, 11), (58, 96, 112))
    a.paint(a.box(25, 18, 171, 112, 14), (70, 114, 126), g); a.paint(a.box(33, 24, 163, 104, 18), (82, 130, 138), g)
    for y in range(17, 115, 3): a.tint(both(g, a.box(18, y, 178, y + 1)), (44, 74, 96), .16)
    shine = both(union(a.poly([(140, 15), (160, 15), (112, 115), (92, 115)]), a.poly([(165, 15), (170, 15), (122, 115), (117, 115)])), g)
    a.tint(shine, (214, 240, 236), .13)
    a.paint(a.line([(28, 40), (28, 30), (30, 24), (36, 21), (48, 21)], 2), (168, 210, 208), g)
    # vents, name, buttons, light
    for y in (131, 135, 139):
        a.paint(a.box(22, y, 48, y + 2, 1), dk(beige, .5)); a.paint(a.box(23, y + 2, 48, y + 3), lt(beige, .6))
    name = "RetroNAV"
    a.text(75, 133, name, lt(beige, .8)); a.text(74, 132, name, dk(beige, .45))
    d = ImageDraw.Draw(a.im); sparkle = crt.twinkle; crt.twinkle = lambda *_: None      # the game draws the twinkle
    crt.name_button(d, 142, 135); crt.search_button(d, 166, 135, 0); crt.twinkle = sparkle


COLA = sprite("""
..###........##......
.#####.......##......
##..##.......##......
##......###..##..###.
##.....#####.##.....#
##.....##.##.##..####
##..##.##.##.##.##..#
.#####.#####.##.##..#
..###...###..##..####""")
TAB = """
......#####.
.....#LLLLM#
....#LL##LM#
....#L#..#M#
...#LL#..#M#
...#LLL##MM#
..#LLLMMMM#.
..#LLMMMMD#.
.#LLMMMMD#..
.#LLMMMD#...
#LLMMMD#....
#LMMMD#.....
########...."""


def striped_star(a, cx, cy, r, clip, tilt=27):
    """A star cut from the can's four stripes, turned to climb at the same angle as them."""
    far = lambda k: r if k % 2 == 0 else r * .45
    m = Image.new("L", a.im.size)
    ImageDraw.Draw(m).polygon([(cx + far(k) * math.sin(k * math.pi / 5 - math.radians(tilt)),
                                cy - far(k) * math.cos(k * math.pi / 5 - math.radians(tilt))) for k in range(10)], fill=255)
    l, t, e, b = m.getbbox()
    for x in range(l, e):
        for y in range(t, b):
            if m.getpixel((x, y)):
                k = (y - t + (x - (l + e) / 2) * .5) / ((b - t) / 4)
                a.dots([(x, y)], CAN_STRIPES[max(0, min(3, int(k)))], clip)


CAN_STRIPES = (YELLOW, (236, 112, 96), (104, 72, 150), TEAL)


@art("can", 41, 78)
def can(a):
    cream, plum = (246, 240, 224), (104, 72, 150)
    for ch, c in (("#", OUT), ("L", lt(STEEL, .7)), ("M", STEEL), ("D", dk(STEEL, .25))):      # the ring pull, stood up
        a.paint(a.bits(["".join("#" if q == ch else "." for q in row) for row in sprite(TAB)], 15, 1), c)
    whole = a.poly([(5, 13), (36, 13), (36, 15), (41, 21), (41, 72), (36, 78), (5, 78), (0, 72), (0, 21), (5, 15)])
    a.paint(whole, OUT); b = inner(whole)
    a.paint(b, cream)
    side = a.box(0, 21, 41, 72)
    for k, c in enumerate(CAN_STRIPES):      # stripes that climb round the can
        pts = [(0, 54), (9, 54), (41, 38)]
        a.paint(a.poly([(x, y + k * 4) for x, y in pts] + [(x, y + k * 4 + 4) for x, y in pts[::-1]]), c, both(b, side))
    word = a.bits(COLA, 17, 0); m = Image.new("L", a.im.size)
    for x in range(41): m.paste(word.crop((x, 0, x + 1, 12)), (x, 43 - int(max(0, x - 9) * .5)))
    a.paint(m, plum, both(b, side))
    for y0, y1 in ((13, 21), (72, 78)): a.paint(both(b, a.box(0, y0, 41, y1)), STEEL)
    for y in (16, 21, 71): a.paint(both(b, a.box(0, y, 41, y + 1)), dk(STEEL, .45) if y != 16 else dk(STEEL, .25))
    for x0, x1, c, k in ((4, 7, WHITE, .42), (7, 9, WHITE, .18), (30, 35, (90, 60, 110), .13), (35, 41, (90, 60, 110), .26)):
        a.tint(both(b, a.box(x0, 13, x1, 78)), c, k)
    striped_star(a, 9, 43, 8, both(b, side))


def planks(a, m, wood, y0, y1, step, seed):
    """Level boards with a groove between them, a little grain and nails at both ends."""
    a.paint(m, wood); rnd = random.Random(seed)
    for y in range(y0, y1, step):
        a.paint(a.box(0, y, a.w, y + 1), lt(wood, .3), m); a.paint(a.box(0, y + step - 1, a.w, y + step), dk(wood, .34), m)
        for _ in range(3):
            x = rnd.randint(12, a.w - 26); g = y + rnd.randint(3, max(3, step - 4))
            a.paint(a.box(x, g, x + rnd.randint(6, 14), g + 1), dk(wood, .12), m)


def straps(a, y0, y1, iron=(112, 112, 134)):
    for x in (0, a.w - 9):
        a.shape(a.box(x, y0, x + 9, y1), iron, OUT, 1, 1)
        for y in (y0 + 4, y1 - 6):
            a.paint(a.box(x + 3, y, x + 6, y + 2), dk(iron, .5)); a.paint(a.box(x + 3, y, x + 5, y + 1), lt(iron, .6))


def star_lock(a, cy):
    iron = (112, 112, 134)
    a.shape(a.box(32, cy - 12, 56, cy + 13, 4), iron, OUT, 1, 2)
    s = a.star(44, cy, 10.8, .5); a.paint(s, OUT); s = inner(s); a.paint(s, YELLOW)
    a.paint(less(s, shift(s, 1, 1)), lt(YELLOW, .6)); a.paint(less(s, shift(s, -1, -1)), dk(YELLOW, .2))
    a.paint(a.bits(sprite("\n.##.\n####\n####\n.##.\n.##.\n.##."), 42, cy - 2), OUT)


def trunk(a, top):
    body = a.box(0, top, 88, a.h); a.paint(body, OUT); b = inner(body)
    planks(a, b, WOOD, top + 1, a.h, 9, 4); a.paint(a.box(0, top + 1, 88, top + 3), dk(WOOD, .3), b)
    a.tint(both(b, a.box(74, top, 80, a.h)), (90, 50, 90), .16)
    straps(a, top, a.h); star_lock(a, top + 19)


@art("chest", 88, 78)
def chest(a):
    trunk(a, 30)
    lid = a.box(0, 2, 88, 31, 1); a.paint(lid, OUT); b = inner(lid); planks(a, b, lt(WOOD, .08), 3, 30, 9, 9)
    a.tint(both(b, a.box(74, 2, 80, 31)), (90, 50, 90), .16)
    straps(a, 2, 31)
    collection.small_note(a.im, 24, 4, 38, 20, "Faves", text_y=6, line_y=14, tape_top=4)


@art("chest_open", 88, 91)
def chest_open(a):
    lid = a.box(0, 0, 88, 44, 1); a.paint(lid, OUT); b = inner(lid); planks(a, b, dk(WOOD, .3), 1, 40, 9, 3)
    straps(a, 0, 42)
    clip = a.box(9, 1, 79, 39)
    for r, c, k in ((34, (255, 214, 120), .35), (29, (255, 226, 140), .75), (22, (255, 238, 172), 1), (13, (255, 250, 220), 1)):
        a.tint(both(a.ell(44, 39, r, r * .96), clip), c, k)
    for x, y, r in ((18, 9, 4), (70, 13, 4), (45, 7, 5)): a.paint(a.star(x + .5, y + .5, r, .22, 4), (255, 252, 226), clip)
    a.paint(a.box(0, 38, 88, 45), OUT); a.paint(a.box(1, 39, 87, 44), (110, 62, 52)); a.paint(a.box(9, 40, 79, 44), (255, 226, 140))
    trunk(a, 43)


def wood_block(a, x0, y0, x1, y1, wood, seed):
    b = a.shape(a.box(x0, y0, x1, y1, 1), wood, OUT, 1, 3); rnd = random.Random(seed)
    for y in range(y0 + 7, y1 - 4, 6):
        x = x0 + rnd.randint(3, 8); a.paint(a.line([(x, y), ((x + x1) / 2, y + 1), (x1 - rnd.randint(6, 12), y)], 1), dk(wood, .16), b)


@art("consoles", 104, 47)
def consoles(a):
    wood_block(a, 0, 6, 45, 47, WOOD, 2); wood_block(a, 45, 0, 104, 47, WOOD2, 5)
    collection.note(a.im, 6, 8)


# ---------- the recent games pile ----------
BAT = sprite("""
#...#.#...#
##..###..##
###########
.#########.
..#.###.#..
.....#.....""")
FOOT = sprite("""
#.#.#...
#.#.#.#.
......#.
.#####..
.######.
.######.
..####..
..####..
..#####.
..#####.
..####..
...##...""")


def wheel(a, cx, cy, r, line=OUT, tyre=DARK, hub=STEEL):
    a.shape(a.ell(cx, cy, r), tyre, line, 1, 0, .5)
    a.shape(a.ell(cx, cy, r * .54), hub, line and dk(tyre, .4), 1, 1); a.paint(a.box(int(cx) - (r < 7) * 0, int(cy), int(cx) + 1, int(cy) + 1), tyre)


def truck(a):
    a.shape(a.box(30, 87, 84, 93), DARK, OUT, 0, 0)
    a.shape(a.box(32, 80, 83, 89), dk(RED, .14), OUT, 0, 2)
    for x in range(37, 81, 9): a.paint(a.box(x, 81, x + 3, 84), OUT)
    a.shape(a.box(33, 76, 85, 82), WOOD, OUT, 1, 1)
    for x in (45, 58, 71): a.paint(a.box(x, 78, x + 1, 81), dk(WOOD, .35))
    a.shape(a.box(33, 69, 38, 78), STEEL, OUT, 1, 1)                                       # the headboard
    cab = a.poly([(1, 82), (4, 79), (14, 77.5), (19, 67), (34, 67), (35, 68), (35, 94), (1, 94)])
    b = a.shape(cab, RED, OUT, 1, 2)
    a.shape(a.poly([(17, 79), (21, 70), (32, 70), (32, 79)]), (170, 220, 240), OUT, 0, 0); a.paint(a.line([(22, 76), (25, 72)], 1.6), WHITE)
    a.paint(less(a.box(16, 79, 34, 92), a.box(17, 79, 33, 91)), dk(RED, .3), b); a.paint(a.box(28, 82, 32, 83), lt(STEEL, .4))
    a.shape(a.box(1, 83, 6, 88, 1), YELLOW, OUT, 1, 0); a.shape(a.box(0, 90, 7, 95, 1), STEEL, OUT, 1, 1)
    a.paint(a.box(81, 85, 84, 88), YELLOW)
    for cx in (18, 69): a.paint(both(a.ell(cx, 92, 10), a.box(0, 80, 90, 92)), OUT); wheel(a, cx + .5, 92.5, 8.5)


def cube(a):
    m = a.box(88, 60, 129, 101, 2); hole = a.ell(107.5, 79.5, 11.5)
    b = a.shape(m, WOOD, OUT, 1, 3)
    for y, x0, x1 in ((65, 94, 116), (69, 92, 99), (92, 93, 120), (96, 97, 112)): a.paint(a.box(x0, y, x1, y + 1), dk(WOOD, .15), b)
    a.paint(a.ell(108.5, 80.5, 11.5), lt(WOOD, .5)); a.paint(hole, OUT)
    wall = inner(hole); a.paint(wall, dk(WOOD, .42)); a.paint(both(wall, shift(wall, 3, 3)), dk(WOOD, .42))
    a.paint(less(wall, shift(wall, -3, -3)), dk(WOOD, .1))
    a.im.paste((0, 0, 0, 0), (0, 0), a.ell(107.5, 79.5, 7.6))


def jar(a):
    glass = (212, 232, 238)
    m = a.box(133, 53, 174, 101, 7); a.paint(m, OUT); b = inner(m); a.paint(b, glass)
    inside = both(inner(b), a.box(133, 58, 174, 101)); rnd = random.Random(7)
    cols = (RED, BLUE, YELLOW, GREEN, PURPLE, ORANGE, WHITE)
    balls, level = [], 98
    while level > 66:                                          # tipped in: mixed sizes, overlapping, some behind
        x = 136 + rnd.randint(0, 3)
        while x < 168:
            r = rnd.choice((3, 3, 4, 4, 5))
            balls.append((min(x + r, 171 - r), level - r + rnd.randint(-1, 1), r, rnd.choice(cols), rnd.random() < .45))
            x += 2 * r - rnd.randint(1, 3)
        level -= rnd.randint(5, 7)
    for back in (True, False):
        for x, y, r, c, behind in balls:
            if behind != back: continue
            if back: c = dk(c, .18)
            o = both(a.ell(x + .5, y + .5, r + .5), inside); a.paint(o, dk(c, .4)); i = both(a.ell(x + .5, y + .5, r - .5), inside); a.paint(i, c)
            a.paint(less(i, a.ell(x - .5, y - .5, r)), dk(c, .22))
            if not back: a.dots([(x - r // 2, y - r // 2)], (255, 255, 255), i)
    a.tint(both(b, a.box(169, 53, 174, 101)), (120, 150, 176), .35); a.tint(both(b, a.box(136, 58, 139, 95)), (255, 255, 255), .75)
    a.tint(both(b, a.box(141, 58, 142, 72)), (255, 255, 255), .75)
    a.shape(a.box(137, 48, 170, 55), glass, OUT, 0, 1)
    l = a.shape(a.box(134, 44, 173, 51, 1), STEEL, OUT, 1, 1)
    for x in range(137, 172, 3): a.paint(a.box(x, 46, x + 1, 50), dk(STEEL, .3), l)


def pile_books(a):
    g = a.book(178, 76, 258, 101, (82, 150, 98), bands=False)
    for x in (183, 235): a.paint(a.bits(FOOT, x, 82), lt((82, 150, 98), .45), g)
    a.text(193, 85, "BIGFOOT", (250, 240, 204), clip=g)
    y = a.book(182, 52, 258, 77, YELLOW, bands=False)
    for x in range(187, 244, 6):
        a.paint(a.poly([(x, 54), (x + 5, 54), (x + 2.5, 59)]), WHITE, y); a.paint(a.poly([(x, 75), (x + 5, 75), (x + 2.5, 70)]), WHITE, y)
    a.text(195, 61, "SHARKS!", DARK, clip=y)
    r = a.book(176, 28, 256, 53, (182, 62, 64), bands=False)
    for x in (179, 233): a.paint(a.bits(BAT, x, 37), dk((182, 62, 64), .6), r)
    a.text(191, 37, "DRACULA", (250, 214, 120), clip=r)


def robot(a):
    tin, low, X = (150, 196, 214), (112, 156, 182), 264
    for lx in (X + 7, X + 24):
        a.shape(a.box(lx, 78, lx + 10, 97), low, OUT, 1, 2)
        for y in (83, 88): a.paint(a.box(lx + 1, y, lx + 9, y + 1), dk(low, .4))
        a.shape(a.box(lx - 2, 94, lx + 12, 101, 2), dk(low, .12), OUT, 1, 2)
    for s in (-1, 1):                                          # arms: a round shoulder, a sleeve, an open claw
        ax = X - 5 if s < 0 else X + 40
        claw = less(a.ell(ax + 4, 70.5, 4.6), union(a.ell(ax + 4, 71.5, 1.8), a.box(ax + 3, 71, ax + 5, 77)))
        a.paint(claw, OUT); a.paint(both(inner(a.ell(ax + 4, 70.5, 4.6)), claw), (108, 100, 128))
        a.shape(a.box(ax, 48, ax + 8, 68, 3), low, OUT, 1, 2); a.paint(a.box(ax + 1, 63, ax + 7, 64), dk(low, .4))
    b = a.shape(a.box(X + 2, 46, X + 41, 79, 3), tin, OUT, 1, 3)
    for x in (X + 5, X + 36):
        for y in (50, 74): a.dots([(x, y)], dk(tin, .5)); a.dots([(x - 1, y - 1)], lt(tin, .7))
    a.shape(a.box(X + 18, 48, X + 25, 53), YELLOW, OUT, 1, 0)   # the battery the game fills
    a.paint(a.box(X + 13, 51, X + 30, 76, 1), OUT); a.paint(a.box(X + 14, 52, X + 29, 75), (74, 52, 60)); a.paint(a.box(X + 14, 52, X + 29, 53), (50, 36, 50))
    a.shape(a.box(X + 14, 41, X + 29, 47), low, OUT, 0, 1); a.paint(a.box(X + 15, 44, X + 28, 45), dk(low, .4))
    for x in (X - 3, X + 40): a.shape(a.box(x, 21, x + 6, 30, 1), YELLOW, OUT, 1, 1)
    a.paint(a.line([(X + 38, 13), (X + 44, 5)], 1.4), OUT)
    a.shape(a.box(X + 1, 12, X + 42, 43, 4), tin, OUT, 1, 3)
    for ex in (X + 12.5, X + 30.5):
        a.shape(a.ell(ex, 24.5, 6.4), WHITE, OUT, 0, 1); a.paint(a.bits(sprite("\n.###.\n#####\n#####\n#####\n.###."), int(ex) - 2, 22), OUT); a.dots([(int(ex) - 1, 23)], WHITE)
    a.paint(a.box(X + 10, 33, X + 33, 39, 1), OUT); a.paint(a.box(X + 11, 34, X + 32, 38), (236, 240, 244))
    for x in range(X + 14, X + 30, 4): a.paint(a.box(x, 34, x + 1, 38), OUT)
    a.paint(a.ell(X + 45.5, 3.5, 3.5), OUT); a.paint(a.ell(X + 45.5, 3.5, 2.6), RED); a.dots([(X + 44, 2), (X + 45, 2)], lt(RED, .6))


def abc(a, x, y1, s, col, ink):
    y = y1 - 26
    a.paint(a.poly([(x, y), (x + 6, y - 4), (x + 33, y - 4), (x + 33, y1 - 4), (x + 27, y1 + 1), (x, y1 + 1)]), OUT)
    a.paint(a.poly([(x + 2, y), (x + 7, y - 3), (x + 31, y - 3), (x + 26, y)]), lt(col, .4))
    a.paint(a.poly([(x + 27, y + 1), (x + 32, y - 2.4), (x + 32, y1 - 5), (x + 27, y1 - 1)]), dk(col, .3))
    f = a.shape(a.box(x, y, x + 27, y1 + 1), col, OUT, 1, 0)
    p = a.box(x + 4, y + 4, x + 23, y1 - 3, 1); a.paint(p, dk(col, .28)); i = both(p, shift(p, 1, 1)); a.paint(i, lt(col, .12))
    t = Image.new("RGBA", (6, 8)); crt.text(ImageDraw.Draw(t), 0, 0, s, (255, 255, 255)); t = t.getchannel("A").resize((12, 16), 0)
    m = Image.new("L", a.im.size); m.paste(t, (x + 8, y + 7)); m = union(m, shift(m, 1, 0))
    a.paint(shift(m, 1, 1), dk(col, .45)); a.paint(m, ink)


@art("pile", 369, 101)
def pile(a):
    truck(a); cube(a); jar(a); pile_books(a)
    abc(a, 308, 100, "C", GREEN, PAPER); abc(a, 336, 100, "A", RED, PAPER); abc(a, 322, 73, "B", BLUE, (255, 220, 110))
    robot(a)


# ---------- the cassette player ----------
@art("player", 134, 64)
def player(a):
    col = (78, 134, 206)
    b = a.shape(a.box(0, 0, 134, 64, 4), col, OUT, 1, 3)
    a.paint(a.box(1, 16, 133, 17), dk(col, .3), b); a.paint(a.box(1, 17, 133, 18), lt(col, .25), b)
    a.shape(a.box(5, 4, 129, 15, 1), PAPER, OUT, 0, 1)
    for cx in (19.5, 114.5):
        a.shape(a.ell(cx, 36.5, 15.6), STEEL, OUT, 1, 2); c = a.ell(cx, 36.5, 12.6); a.paint(c, OUT); a.paint(inner(c), (62, 58, 80))
        for y in range(27, 47, 3):
            a.dots([(x + (y % 2), y) for x in range(int(cx) - 11, int(cx) + 12, 3)], (106, 104, 130), inner(c, 2))
        a.paint(a.ell(cx, 36.5, 4.4), (92, 90, 116)); a.paint(a.ell(cx - 1, 35.5, 2), (140, 140, 168))
    a.shape(a.box(36, 18, 98, 53, 2), lt(col, .3), OUT, 1, 2)
    a.paint(a.box(60, 19, 74, 22, 1), dk(col, .4)); a.paint(a.box(60, 22, 74, 23), lt(col, .7))
    w = a.box(40, 24, 94, 48, 2); a.paint(w, OUT); w = a.paint(inner(w), (58, 46, 66))
    t = a.shape(a.box(43, 26, 91, 46, 2), ORANGE, None, 1, 1); a.paint(a.box(47, 29, 87, 42, 2), (58, 46, 66), t)
    a.dots([(45, 44), (88, 44)], dk(ORANGE, .5))
    a.tint(both(a.poly([(44, 25), (52, 25), (42, 41), (41, 41), (41, 30)]), w), (255, 255, 255), .3)
    a.paint(a.box(44, 53, 90, 60, 1), OUT); a.paint(a.box(45, 60, 90, 61), lt(col, .3))


# ---------- the phone on its modem ----------
RED_PHONE = (222, 70, 66)


def phone_frame(level):
    from cat_phone import coil, GREEN as ON, DIM
    a = Art(152, 64); m = 39; beige = (232, 220, 194); red = RED_PHONE
    for x in (10, 130): a.paint(a.box(x, 61, x + 10, 64, 1), DARK)
    b = a.shape(a.box(0, m, 147, 62, 2), beige, OUT, 1, 3)
    a.paint(a.box(1, 57, 146, 58), dk(beige, .25), b)
    for x in range(10, 56, 5): a.paint(a.box(x, 45, x + 3, 53, 1), dk(beige, .5), b)
    a.paint(a.box(70, 44, 125, 57, 1), OUT); a.paint(a.box(71, 45, 124, 56), DARK)
    for k in range(3): a.paint(a.box(75 + k * 6, 51 - k * 2, 79 + k * 6, 54), ON if k < level else DIM)
    a.text(96, 47, "WI-FI", (150, 142, 168) if level == 0 else (244, 236, 214))
    # the base: it fills the space under the grip, in shadow, because the computer hides the other half
    base = a.poly([(0, 24), (112, 24), (118, 28), (118, 37), (116, 39), (0, 39)])
    b = a.shape(base, dk(red, .16), OUT, 1, 2)
    a.paint(a.box(30, 20, 90, 30), dk(red, .5), b); a.paint(a.box(30, 30, 90, 31), lt(red, .2), b)
    # the handset: a cup at each end and a slim grip between them
    hand = a.poly([(0, 10), (6, 5), (22, 2), (48, 1.6), (76, 3), (104, 7), (115, 11), (119, 16), (118, 25), (114, 28), (90, 28),
                   (84, 24), (76, 21.6), (42, 21), (34, 24), (29, 28), (4, 28), (0, 26)])
    h = a.shape(hand, red, OUT, 1, 3)
    a.paint(less(shift(h, 0, 2), shift(h, 0, 4)), lt(red, .55), a.box(24, 0, 80, 14))
    for x0, x1 in ((3, 28), (91, 114)): a.paint(a.box(x0, 24, x1, 25), dk(red, .4), h)
    for y, x in ((18, 125), (31, 122)): a.shape(a.box(116, y - 2, x, y + 3, 1), red, OUT, 1, 1)
    x1 = 118
    coil(a.im, [(x1 + 9, m - 21), (x1 + 17, m - 20), (x1 + 23, m - 14), (x1 + 25, m - 4), (x1 + 25, m + 8), (x1 + 22, m + 16),
                (x1 + 17, m + 18), (x1 + 12, m + 15), (x1 + 10, m + 7), (x1 + 10, m - 1), (x1 + 6, m - 8)], red, (252, 160, 138), (126, 30, 46))
    return a.im


@art("phone", 608, 64)
def phone(a):
    for k in range(4): a.im.paste(phone_frame(k), (k * 152, 0))


import polish_props                                            # the background pictures


def main():
    from bg_common import fade, PROP_FADE
    os.makedirs(TO, exist_ok=True)
    for name in sys.argv[1:] or ALL:
        fn, w, h, prop = ALL[name]
        a = Art(w, h); fn(a)
        im = fade(a.im, PROP_FADE) if prop else a.im
        old = Image.open(os.path.join(HERE, "..", "..", "web", "desk", name + ".png")).size
        assert old == (w * 2, h * 2), (name, old, (w * 2, h * 2))
        im.resize((w * 2, h * 2), Image.NEAREST).save(os.path.join(TO, name + ".png"))
    print("wrote", len(sys.argv[1:] or ALL), "pictures")


if __name__ == "__main__":
    main()
