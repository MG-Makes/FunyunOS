"""The background pictures for polish.py: things at the back of the desk, the wall and the view.
No dark outlines here. Desk things are faded a little toward the wall, as before."""
import math, random
from PIL import Image, ImageDraw
import crt, collection
from pixelkit import *

INK = (92, 74, 96)


@art("bag", 151, 161, True)
def bag(a):
    c = TEAL; a.shadow(12, 150)
    # one padded strap, behind, with its buckle
    st = [(52, 28), (30, 44), (14, 78), (8, 116), (14, 146), (36, 157)]
    s = a.shape(a.line(st, 13), dk(c, .18), None, 1, 2)
    a.paint(a.line(st, 1), dk(c, .4), s)
    a.shape(a.box(0, 114, 17, 127, 2), dk(STEEL, .3), None, 1, 1); a.paint(a.box(4, 118, 13, 123, 1), dk(c, .35))
    # the loop on top
    a.shape(less(a.ell(78, 16, 17, 16), union(a.ell(78, 18, 10.5, 11), a.box(50, 22, 110, 40))), dk(c, .25), None, 1, 2)
    m = a.poly([(62, 15), (98, 15), (117, 25), (127, 46), (132, 90), (135, 136), (131, 156), (120, 161), (36, 161), (26, 156), (24, 136), (27, 90), (33, 46), (43, 25)])
    b = a.shape(m, c, None, 0, 0)
    a.paint(less(b, shift(b, -12, 0)), dk(c, .22), b); a.paint(less(b, shift(b, -6, 0)), dk(c, .32), b)
    a.paint(less(b, shift(b, 2, 2)), lt(c, .3), b); a.paint(both(b, a.line([(40, 50), (45, 33), (62, 22)], 4)), lt(c, .38))
    # main zip: a dark seam, brass teeth, a pull at the left end. It ends above the name (y 70 to 84)
    zip_ = [(40, 54), (44, 42), (56, 32), (78, 28), (100, 32), (112, 42), (116, 54)]
    a.paint(a.line(zip_, 5), dk(c, .3), b); a.paint(a.line(zip_, 2), YELLOW, b)
    a.shape(a.box(37, 51, 43, 57, 1), STEEL, None, 1, 1); a.shape(a.box(38, 57, 42, 66, 2), RED, None, 1, 1)
    # front pocket
    p = a.box(36, 96, 118, 154, 12); a.paint(shift(p, 0, 2), dk(c, .36), b); q = a.shape(p, dk(c, .1), None, 2, 3)
    a.paint(a.box(44, 107, 110, 112, 2), dk(c, .4), q); a.paint(a.box(46, 109, 108, 111), YELLOW, q)
    a.shape(a.box(96, 106, 102, 113, 1), STEEL, None, 1, 1); a.shape(a.box(97, 113, 101, 124, 2), RED, None, 1, 1)
    for x in range(42, 112, 5): a.paint(a.box(x, 150, x + 3, 151), lt(c, .25), q)
    a.paint(a.ell(77, 132, 15.7), lt(c, .1)); d = a.paint(a.ell(77, 132, 14.5), PAPER)
    a.paint(a.star(77, 133, 11.5, .48), RED, d)


@art("comics", 129, 95, True)
def comics(a):
    a.shadow(2, 128)
    x0, x1, lip = 8, 121, 48
    a.paint(a.box(x0, lip - 8, x1, lip + 4), dk(CARD, .4))
    def book(x, y, w, col, band=None, words="", ink=RED):
        m = a.box(x, y, x + w, lip + 6); a.paint(shift(m, -1, 0), dk(CARD, .5)); a.paint(m, WHITE); i = a.paint(a.box(x + 2, y + 2, x + w - 2, lip + 6), col)
        if band: a.paint(a.box(x + 2, y + 2, x + w - 2, y + 22), band); a.text(x + (w - len(words) * 12) // 2 + 3, y + 6, words, ink, 2, i)
        return i
    for x, y, c in ((18, 18, GREEN), (24, 13, YELLOW), (30, 16, BLUE), (92, 17, RED), (86, 12, TEAL), (79, 16, ORANGE)): book(x, y, 20, c)
    book(41, 0, 62, BLUE, (224, 108, 100))
    f = book(31, 8, 62, PURPLE, YELLOW, "ZOOM!", (184, 60, 74))
    a.paint(a.star(64, 50, 24, .62, 11), PAPER, f)
    r = a.line([(60, 52), (74, 38)], 11, 5); a.paint(r, RED, f); a.paint(less(r, shift(r, -2, -2)), dk(RED, .25), f)   # a rocket on its way up
    a.paint(a.poly([(72, 33), (80, 31), (78, 39)]), WHITE, f); a.paint(a.ell(69, 43, 2.4), BLUE, f)
    b = a.shape(a.box(x0, lip, x1, 95, 1), CARD, None, 2, 4)
    hole = a.box(51, lip + 6, 78, lip + 14, 4); a.paint(shift(hole, 0, 1), lt(CARD, .5)); a.paint(hole, dk(CARD, .5))
    a.paint(a.box(x0, 91, x1, 92), dk(CARD, .12), b)
    collection.small_note(a.im, 43, 69, 43, 19, "Comics", text_y=5, line_y=13, tape_top=4)


@art("dino", 135, 106, True)
def dino(a):
    c = (128, 184, 112); far, belly = dk(c, .24), (238, 224, 160); a.shadow(2, 116)
    # far leg and far arm
    a.shape(a.poly([(80, 62), (96, 56), (97, 74), (91, 82), (91, 97), (102, 99), (108, 106), (82, 106), (80, 84)]), far, None, 0, 2)
    a.shape(a.line([(91, 48), (100, 53), (106, 48)], 6, 4), far, None, 0, 1)
    body = a.poly([(0, 104), (24, 86), (50, 56), (70, 38), (80, 20), (92, 12), (104, 20), (100, 38), (97, 56), (92, 72), (78, 86), (62, 84), (48, 86), (18, 104), (6, 106)], smooth=True)
    b = a.shape(body, c, None, 2, 0)
    a.paint(less(b, shift(b, -3, -4)), dk(c, .14), b)
    a.paint(a.poly([(86, 30), (106, 34), (99, 56), (92, 74), (80, 86), (84, 60)], smooth=True), belly, b)
    for y in range(40, 80, 6): a.paint(a.box(80, y, 110, y + 1), dk(belly, .16), both(b, a.poly([(86, 30), (106, 34), (99, 56), (92, 74), (80, 86), (84, 60)], smooth=True)))
    for x, y, r in ((73, 42, 4.6), (62, 52, 3.6), (50, 64, 4.2), (39, 74, 3.2), (28, 86, 3), (69, 56, 2.6), (54, 76, 2.4)): a.paint(a.ell(x, y, r, r * .8), dk(c, .26), b)
    # near leg: a big thigh, a shin, a flat foot
    leg = union(a.ell(67, 72, 15, 18, 15), a.poly([(56, 78), (74, 82), (68, 90), (69, 98), (80, 100), (84, 106), (57, 106), (58, 96), (54, 86)]))
    a.paint(shift(leg, 1, 0), dk(c, .26), b); a.shape(leg, lt(c, .06), None, 2, 3)
    for x in (72, 77, 82): a.paint(a.box(x, 104, x + 2, 106), PAPER)
    for x in (96, 101, 106): a.paint(a.box(x, 104, x + 2, 106), PAPER)
    # head: brow, long snout, open jaw
    a.shape(a.poly([(88, 34), (112, 33), (124, 37), (121, 42), (100, 43), (88, 40)]), c, None, 0, 2)                   # lower jaw
    mouth = a.poly([(96, 25), (130, 24), (122, 37), (102, 36)]); a.paint(mouth, (150, 56, 72)); a.paint(a.ell(111, 36, 9, 3.4), PINK, mouth)
    skull = a.poly([(80, 24), (82, 7), (92, 1), (110, 3), (120, 8), (132, 11), (135, 18), (134, 24), (126, 26), (104, 26), (94, 32), (84, 36)])
    a.shape(skull, c, None, 2, 2)
    for x in range(103, 127, 6): a.paint(a.poly([(x, 25), (x + 5, 25), (x + 2.5, 31)]), WHITE)
    for x in (107, 113, 119): a.paint(a.poly([(x, 37), (x + 4, 37), (x + 2, 32)]), WHITE)
    a.paint(a.ell(104.5, 12.5, 5.4), PAPER); a.paint(a.box(104, 10, 108, 15, 1), DARK); a.dots([(104, 11)], WHITE)
    a.paint(a.poly([(97, 5), (112, 8), (112, 10), (97, 8)]), dk(c, .34)); a.paint(a.box(127, 13, 130, 15, 1), dk(c, .45))
    # near arm, two claws
    arm = a.line([(84, 48), (93, 57), (103, 54)], 8, 5); a.paint(shift(arm, 0, 1), dk(c, .34)); a.shape(arm, lt(c, .06), None, 1, 2)
    for y in (51, 55): a.paint(a.line([(104, y + .5), (108, y + 1.5)], 2), PAPER)


def car(a, x, body, cabin, col, wheels, extra=None):
    b = a.shape(body, col, None, 1, 3); extra and extra(b)
    a.paint(cabin, (206, 230, 240)); a.paint(less(cabin, shift(cabin, -1, -2)), (170, 202, 222))
    for cx, cy, r in wheels:
        a.paint(both(a.ell(cx, cy - .5, r + 1.6), body), dk(col, .5)); a.shape(a.ell(cx, cy, r), DARK, None, 1, 0, .5)
        a.shape(a.ell(cx, cy, r * .56), (222, 222, 232), None, 0, 1); a.paint(a.box(int(cx), int(cy), int(cx) + 1, int(cy) + 1), DARK)


@art("cars", 165, 36, True)
def cars(a):
    a.shadow(0, 56); a.shadow(60, 113); a.shadow(116, 165)
    # a round little beetle
    body = union(a.poly([(1, 24), (5, 19), (12, 17), (16, 9), (25, 4.5), (33, 6), (41, 16), (49, 18), (53, 22), (54, 26), (52, 30), (4, 30)], True), a.box(4, 24, 53, 31, 2))
    car(a, 0, body, less(a.poly([(17, 17), (20, 11), (26, 8), (32, 9), (37, 17)]), a.box(27, 5, 29, 18)), YELLOW, ((14.5, 29.5, 6.2), (42.5, 29.5, 6.2)),
        lambda b: (a.paint(a.box(20, 20, 24, 21), lt(STEEL, .5)), a.paint(a.box(1, 26, 56, 27), dk(YELLOW, .25), b)))
    a.shape(a.ell(52.5, 22, 2.6), PAPER, None, 0, 1)
    # a racer with a wing and a stripe
    body = a.poly([(60, 21), (78, 20), (85, 12), (98, 12), (105, 20), (113, 23), (114, 31), (60, 31)])
    a.shape(a.box(58, 14, 69, 17, 1), dk(BLUE, .3), None, 1, 0); a.paint(a.box(63, 17, 66, 22), dk(BLUE, .4))
    car(a, 0, body, less(a.poly([(82, 20), (87, 14), (97, 14), (101, 20)]), a.box(91, 12, 93, 21)), BLUE, ((72.5, 29.5, 6.2), (102.5, 29.5, 6.2)),
        lambda b: a.paint(a.box(60, 23, 115, 26), WHITE, b))
    a.dots([(112, 24), (112, 25)], YELLOW)
    # a green estate car with wood on its side
    body = union(a.box(118, 17, 164, 31, 2), a.poly([(119, 18), (121, 6), (124, 5), (146, 5), (152, 17), (152, 20)]))
    win = less(a.poly([(122, 16), (124, 8), (144, 8), (149, 16)]), union(a.box(131, 5, 133, 18), a.box(140, 5, 142, 18)))
    car(a, 0, body, win, GREEN, ((128.5, 29.5, 6.2), (154.5, 29.5, 6.2)),
        lambda b: (a.paint(a.box(121, 20, 152, 25), WOOD, b), a.paint(a.box(121, 22, 152, 23), dk(WOOD, .25), b)))
    a.paint(a.box(124, 3, 146, 4), dk(STEEL, .3)); a.dots([(126, 4), (144, 4)], dk(STEEL, .3)); a.paint(a.box(161, 20, 164, 23, 1), PAPER)


@art("globe", 106, 131, True)
def globe(a):
    sea, land, brass = (112, 172, 222), (140, 190, 104), (222, 168, 84); cx, cy, r = 48, 54, 47.6
    a.shadow(14, 84)
    base = a.poly([(17, 131), (18, 125), (32, 119), (43, 117), (43, 108), (54, 108), (54, 117), (65, 119), (79, 125), (81, 131)])
    b = a.shape(base, (186, 122, 78), None, 1, 3); a.paint(a.box(10, 126, 90, 127), dk((186, 122, 78), .3), b)
    # the brass arm, pole to pole round the right side
    arc = lambda R, w: less(both(a.ell(cx, cy, R), a.poly([(74, -14), (120, -14), (120, 140), (-6, 140), (20, 110)])), a.ell(cx, cy, R - w))
    a.shape(arc(57, 5), brass, None, 1, 2)
    g = a.paint(a.ell(cx, cy, r), sea)
    tilt = math.radians(23)
    def at(lon, lat):
        lo, la = math.radians(lon - LON), math.radians(lat)
        x, y, z = math.cos(la) * math.sin(lo), math.sin(la), math.cos(la) * math.cos(lo)
        y, z = y * math.cos(UP) - z * math.sin(UP), y * math.sin(UP) + z * math.cos(UP)       # seen from a little above
        if z < 0: n = math.hypot(x, y) or 1; x, y = x / n, y / n
        return cx + r * (x * math.cos(tilt) + y * math.sin(tilt)), cy - r * (y * math.cos(tilt) - x * math.sin(tilt))
    LON, UP = -62, math.radians(20)
    for shape in LANDS:
        fine = []
        for (x0, y0), (x1, y1) in zip(shape, shape[1:] + shape[:1]): fine += [(x0 + (x1 - x0) * k / 6, y0 + (y1 - y0) * k / 6) for k in range(6)]
        m = both(a.poly([at(*p) for p in fine]), g); a.paint(both(shift(m, 1, 1), g), dk(sea, .16)); a.paint(m, land)
    ice = both(a.poly([at(l, 77) for l in range(-180, 180, 8)]), g); a.paint(ice, WHITE)
    for lat in (-30, 0, 30, 60):
        pts = [at(l, lat) for l in range(LON - 88, LON + 90, 2)]; m = Image.new("L", a.im.size); ImageDraw.Draw(m).line([(round(x), round(y)) for x, y in pts], fill=255)
        a.tint(both(m, g), WHITE, .32)
    a.tint(less(g, a.ell(cx - 7, cy - 7, r + .5)), (60, 60, 130), .22); a.tint(less(g, a.ell(cx - 3, cy - 3, r + .3)), (60, 60, 130), .16)
    a.paint(both(less(a.ell(cx, cy, 40), a.ell(cx + 1.5, cy + 1.5, 39)), a.poly([(4, 48), (6, 8), (36, 8), (40, 18), (16, 50)])), lt(sea, .8))
    for x, y in ((67, 6), (27, 102)): a.shape(a.ell(x + (3 if y < 9 else -2.5), y - (1 if y < 9 else -3), 4.6), dk(brass, .16), None, 1, 1)


LANDS = [
    [(-165, 66), (-125, 71), (-95, 72), (-80, 64), (-94, 58), (-80, 52), (-65, 60), (-54, 52), (-66, 45), (-75, 38), (-81, 28), (-84, 30), (-97, 27), (-95, 18), (-88, 20), (-84, 10), (-79, 8), (-92, 14), (-106, 22), (-117, 33), (-125, 45), (-140, 60)],
    [(-79, 8), (-70, 12), (-60, 8), (-50, 0), (-35, -6), (-39, -18), (-48, -27), (-57, -37), (-65, -45), (-69, -54), (-74, -48), (-71, -28), (-77, -13), (-81, -4)],
    [(-55, 60), (-43, 60), (-22, 70), (-20, 80), (-55, 80), (-58, 75), (-52, 68)],
    [(-17, 15), (-16, 24), (-6, 35), (10, 37), (30, 31), (40, 12), (30, -10), (16, -30), (12, -8), (8, 4), (-8, 5)],
    [(-9, 37), (-9, 43), (0, 48), (8, 56), (20, 70), (45, 68), (45, 40), (25, 38), (12, 44), (0, 38)],
    [(-6, 50), (1, 52), (-3, 58), (-6, 57)]]


@art("lamp", 98, 108, True)
def lamp(a):
    """A small desk lamp that leans right, short enough to leave the cat clock's face clear."""
    c, k = GREEN, .72; a.shadow(0, 58)
    X = lambda x: x * k
    P = lambda *pts: [(X(x), 108 - (149 - y) * k) for x, y in pts]
    b = a.shape(a.poly(P((4, 149), (4, 143), (12, 135), (24, 130), (48, 130), (60, 135), (69, 143), (69, 149))), c, None, 2, 3)
    a.paint(a.box(0, 105, 98, 106), dk(c, .3), b)
    a.shape(a.ell(*P((52, 137))[0], 3.6, 2.2), YELLOW, None, 0, 1)
    x, y = P((35, 128))[0]; a.shape(a.box(round(x) - 5, round(y) - 3, round(x) + 5, round(y) + 2, 1), STEEL, None, 1, 1)
    neck = P((35, 127), (23, 104), (16, 74), (18, 42), (32, 14), (54, 5), (74, 9))
    n = a.shape(a.line(neck, 6.4), STEEL, None, 0, 0)
    pts = curve(neck, 40); far = 0; last = -9                                # rings along the bendy neck
    for p, q in zip(pts, pts[1:]):
        far += math.dist(p, q)
        if far - last < 4: continue
        last = far; L = math.dist(p, q) or 1; ux, uy = (q[0] - p[0]) / L, (q[1] - p[1]) / L
        a.paint(a.line([(p[0] - uy * 4, p[1] + ux * 4), (p[0] + uy * 4, p[1] - ux * 4)], 1.1), dk(STEEL, .26), n)
    a.paint(less(n, shift(n, 1, 1)), lt(STEEL, .5), n); a.paint(less(n, shift(n, -2, -1)), dk(STEEL, .2), n)
    # the shade: a cap, then a bell that opens down to the right, with the bulb in its mouth
    U = lambda t, s: P((74 + t * .64 - s * .77, 9 + t * .77 + s * .64))[0]
    ring = [U(48 + 5.4 * math.cos(q * math.pi / 20), 31 * math.sin(q * math.pi / 20)) for q in range(40)]
    bell = a.poly([U(0, -9), U(4, -12), U(14, -15), U(28, -25), U(48, -31), U(48, 31), U(28, 25), U(14, 15), U(4, 12), U(0, 9)])
    a.paint(a.poly(ring), dk(c, .34)); a.paint(a.ell(*U(48, 0), 7.6), (255, 232, 140)); a.paint(a.ell(*U(47, -2), 4.6), (255, 248, 214))
    s = a.shape(bell, c, None, 0, 0)
    a.paint(a.poly([U(0, 4), U(48, 14), U(50, 34), U(20, 30), U(0, 14)]), dk(c, .2), s)
    a.paint(a.line([U(12, -9), U(26, -17), U(42, -22)], 3), lt(c, .5), s)
    a.paint(a.poly([U(45, -31.5), U(49.5, -31.5), U(49.5, 31.5), U(45, 31.5)]), dk(c, .3))
    a.shape(a.poly([U(-5, -7), U(2, -9), U(2, 9), U(-5, 7)]), dk(c, .3), None, 1, 1)


# =================== the wall ===================

def window(a, plant):
    frame, low = (255, 251, 240), (238, 214, 190)
    x, y, w, h = 26, 16, 136, 128
    glass = a.box(x, y, x + w, y + h)
    a.paint(a.box(x - 3, y - 4, x + w + 9, y + h + 11), (246, 226, 198))
    a.shape(a.box(x - 7, y - 7, x + w + 7, y + h + 4), frame, None, 0, 1); a.paint(a.box(x - 2, y - 2, x + w + 2, y + h + 2), low); 
    a.im.paste((0, 0, 0, 0), (0, 0), glass)
    a.paint(a.box(x, y, x + w, y + 1), (170, 206, 236)); a.paint(a.box(x, y + 1, x + w, y + 2), (196, 224, 246))
    mid = x + w // 2
    a.paint(a.box(mid - 4, y, mid + 4, y + h), frame); a.paint(a.box(mid, y, mid + 1, y + h), low); a.paint(a.box(mid + 4, y, mid + 5, y + h), low)
    for hx in (mid - 3, mid + 2): a.shape(a.box(hx, y + 62, hx + 2, y + 72, 1), (222, 176, 100), None, 0, 0)
    a.shape(a.box(x - 13, y + h, x + w + 13, y + h + 8, 1), frame, None, 0, 2); a.paint(a.box(x - 10, y + h + 8, x + w + 14, y + h + 10), (244, 220, 192))
    if plant:
        px, base = x + 20, y + h
        for k, (dx, dy, t) in enumerate(((-15, -22, -60), (15, -22, 60), (-11, -31, -32), (12, -32, 34), (1, -37, 2), (-6, -24, -20), (7, -25, 22))):
            col = (120, 176, 116) if k % 2 else (100, 158, 110)
            m = a.ell(px + 8 + dx * .7, base + dy * .95 + 1, 4.6, 11, t); a.paint(m, col); a.paint(less(m, shift(m, -1, -2)), dk(col, .16), m)
            tx, ty = math.sin(math.radians(t)) * 8, -math.cos(math.radians(t)) * 8
            a.paint(a.line([(px + 8 + dx * .7 - tx, base + dy * .95 + 1 - ty), (px + 8 + dx * .7 + tx, base + dy * .95 + 1 + ty)], 1), lt(col, .35), m)
        pot = (218, 134, 100); a.shape(a.poly([(px - 2, base - 14), (px + 18, base - 14), (px + 15, base + 1), (px + 1, base + 1)]), pot, None, 0, 3)
        a.shape(a.box(px - 4, base - 18, px + 20, base - 13, 1), lt(pot, .1), None, 1, 1)
    # curtains on a wooden rod
    cloth, rod = (242, 172, 154), (200, 150, 104)
    a.shape(a.box(4, 3, 185, 6), rod, None, 1, 1)
    for ex in (4, 185): a.shape(a.ell(ex, 4.5, 3.8), rod, None, 1, 1)
    for s in (0, 1):
        F = (lambda p: p) if not s else (lambda p: (189 - p[0], p[1]))
        up = a.poly([F(p) for p in [(9, 5)] + [(49, 5)] + curve([(49, 5), (46, 30), (37, 60), (24, 84)]) + [(9, 84)]])
        dn = a.poly([F(p) for p in [(9, 88)] + curve([(23, 88), (31, 112), (35, 149)]) + [(6, 149)] + curve([(6, 149), (7, 116), (9, 88)])])
        for m, folds in ((up, ((18, 14, 12), (29, 22, 16), (40, 32, 20))), (dn, ((13, 12, 13), (18, 21, 25)))):
            a.paint(m, cloth); y0, y1 = (6, 86) if m is up else (88, 149)
            for p0, p1, p2 in folds:
                mids = [F((p0, y0)), F((p1, (y0 + y1) / 2 + 6)), F((p2, y1))]
                a.paint(a.line(mids, 4), dk(cloth, .1), m); a.paint(a.line([(x_ + 1.5, y_) for x_, y_ in mids], 1.4), dk(cloth, .22), m)
                a.paint(a.line([(x_ - 3, y_) for x_, y_ in mids], 1.4), lt(cloth, .35), m)
        a.paint(both(dn, a.box(0, 144, 189, 146)), lt(cloth, .6))
        x0, x1 = sorted((F((7, 0))[0], F((26, 0))[0])); a.shape(a.box(x0, 83, x1, 91, 2), YELLOW, None, 1, 2)
        for k in range(11, 50, 9): X = F((k, 0))[0]; a.shape(a.box(int(X) - 1, 1, int(X) + 2, 8, 1), (232, 196, 122), None, 0, 1)


@art("window", 189, 155)
def window_plain(a): window(a, False)


@art("window_plant", 189, 155)
def window_plant(a): window(a, True)


@art("poster_space", 72, 92)
def poster(a):
    a.paint(a.box(7, 7, 69, 89), (238, 212, 184)); a.paint(a.box(5, 5, 67, 87), WHITE)
    p = a.paint(a.box(9, 9, 63, 83), (70, 72, 132)); a.paint(a.box(9, 9, 63, 40), (62, 62, 120), p)
    rnd = random.Random(8)
    for _ in range(24): a.dots([(rnd.randint(10, 61), rnd.randint(10, 66))], rnd.choice(((250, 244, 214), (170, 176, 226))), p)
    for r in (27, 41): a.paint(less(a.ell(9, 30, r), a.ell(9, 30, r - 1)), (112, 116, 178), p)
    a.paint(a.ell(9, 30, 18), (250, 168, 80), p); a.paint(a.ell(9, 30, 15.5), YELLOW, p)
    for x, y, r, c in ((32, 17, 4.6, RED), (47, 44, 5.6, (110, 180, 226))): m = a.paint(a.ell(x, y, r), c, p); a.paint(less(m, shift(m, -1, -1)), dk(c, .3), p)
    ring = less(a.ell(50, 20, 11, 3.6, -14), a.ell(50, 20, 8.6, 2, -14)); a.paint(ring, PAPER, p)
    m = a.paint(a.ell(50, 20, 6), (236, 180, 124), p); a.paint(less(m, shift(m, -2, -2)), dk((236, 180, 124), .22), p); a.paint(both(ring, a.poly([(36, 24), (62, 17), (62, 32), (36, 32)])), PAPER, p)
    # a satellite: two blue wings, a gold body, a dish
    for x0, x1 in ((13, 27), (41, 55)):
        w = a.poly([(x0, 60 - (x0 - 34) * .2), (x1, 60 - (x1 - 34) * .2), (x1, 69 - (x1 - 34) * .2), (x0, 69 - (x0 - 34) * .2)]); a.paint(w, WHITE); i = inner(w); a.paint(i, BLUE)
        for x in (x0 + 5, x0 + 9): a.paint(a.box(x, 50, x + 1, 80), WHITE, i)
    a.paint(a.line([(26, 66), (42, 63)], 2), STEEL); a.shape(a.box(30, 57, 39, 71, 1), YELLOW, None, 1, 2); a.paint(a.box(32, 63, 37, 67), DARK)
    a.shape(both(a.ell(34.5, 52, 6), a.box(20, 52, 50, 60)), WHITE, None, 0, 1); a.paint(a.box(34, 49, 35, 53), WHITE); a.dots([(34, 48)], RED)
    a.text(16, 74, "SPACE!?", PAPER)
    for x, y, f in ((0, 0, 1), (60, 0, 0), (0, 80, 0), (60, 80, 1)):               # tape across the corners
        pts = [(0, 9), (9, 0), (12, 3), (3, 12)] if f else [(3, 0), (12, 9), (9, 12), (0, 3)]
        m = a.poly([(x + p, y + q) for p, q in pts]); a.paint(m, TAPE); a.paint(less(m, shift(m, -1, -1)), dk(TAPE, .12))


# =================== the cat clock ===================

def cat_frame(swing):
    a = Art(80, 128); c, pale, edge, cx = (230, 150, 86), (255, 240, 214), (178, 98, 52), 40.5
    pts = [(cx + swing * 11 * i / 14 + 7 * math.sin(i / 14 * 4.4), 78 + 36 * i / 14) for i in range(15)]; x, y = pts[-1]
    pts += [(x + 1, y + 4), (x + 5, y + 6), (x + 9, y + 3)]
    t = a.shape(a.line(pts, 7.4, 6), c, None, 1, 2)
    for i in (4, 7, 10, 13):
        (x0, y0), (x1, y1) = pts[i - 1], pts[i]; n = math.dist(pts[i - 1], pts[i]) or 1; ux, uy = (x1 - x0) / n, (y1 - y0) / n
        a.paint(a.line([(x1 - uy * 5, y1 + ux * 5), (x1 + uy * 5, y1 - ux * 5)], 2.4), dk(c, .28), t)
    body = union(a.ell(cx, 63, 23.4, 25.4), a.ell(cx, 47, 17, 15)); b = a.shape(body, c, None, 1, 3)
    for y in (56, 64, 72):
        for s in (-1, 1): a.paint(a.line([(cx + s * 25, y), (cx + s * 19, y + 1)], 2.6), dk(c, .26), b)
    a.paint(a.ell(cx, 63.5, 17.6), dk(c, .34)); a.paint(a.ell(cx, 63.5, 15.6), pale); a.paint(less(a.ell(cx, 63.5, 15.6), a.ell(cx + .8, 64.5, 15.2)), dk(pale, .14))
    for k in range(12):
        an = k * math.pi / 6; x, y = 40 + 12 * math.sin(an), 63 - 12 * math.cos(an)
        a.paint(a.box(round(x) - (k % 3 == 0), round(y) - (k % 3 == 0), round(x) + 1, round(y) + 1), edge)
    for s in (-1, 1):                                          # feet and paws, toes marked
        for px, py, rx, ry, tw in ((cx + s * 12, 86.5, 8.7, 7.2, 0), (cx + s * 16, 53, 6.4, 6, s * 24)):
            m = a.ell(px, py, rx, ry, tw); a.paint(m, edge); i = a.paint(inner(m), pale); a.paint(less(i, shift(i, -1, -1)), dk(pale, .13), i)
            for u in (-2.5, 2.5): X = int(px + u); a.paint(a.box(X, int(py + ry * .2), X + 1, int(py + ry)), edge, i)
    for s in (-1, 1):
        a.shape(a.poly([(cx + s * 20.5, 0), (cx + s * 22, 22), (cx + s * 5, 11)]), c, None, 1, 1); a.paint(a.poly([(cx + s * 18, 6), (cx + s * 18.5, 17), (cx + s * 9.5, 12)]), PINK)
    h = a.shape(a.ell(cx, 24, 22.4, 16.4), c, None, 1, 2)
    for dx, n in ((-6, 5), (0, 7), (6, 5)): a.paint(a.box(int(cx + dx) - 1, 7, int(cx + dx) + 1, 8 + n), dk(c, .28), h)
    for s in (-1, 1): a.paint(a.line([(cx + s * 23, 23), (cx + s * 18.5, 24)], 2), dk(c, .28), h)
    a.paint(union(a.ell(cx - 5, 31.5, 7, 6), a.ell(cx + 5, 31.5, 7, 6)), pale, h)
    for s in (-1, 1):
        ex = cx + s * 10; e = a.ell(ex, 21, 7.4, 7.6); a.paint(e, edge); e = a.paint(inner(e), WHITE)
        X = int(ex) + round(swing * 3); p = a.box(X - 2, 16, X + 3, 27, 2); a.paint(p, (44, 36, 56), e); a.dots([(X - 1, 18), (X - 1, 19), (X, 18)], (255, 255, 255), e)
        for y0, y1 in ((31, 29), (34, 35)): a.paint(a.line([(cx + s * 13, y0), (cx + s * 25, y1)], 1), dk(pale, .22))
    a.paint(a.bits(sprite("\n#####\n#####\n.###.\n..#.."), 38, 27), (232, 112, 122))
    a.paint(a.bits(sprite("\n....#....\n....#....\n#...#...#\n.###.###."), 36, 31), edge)
    a.shape(a.box(27, 37, 54, 42, 2), TEAL, None, 1, 1); a.shape(a.ell(cx, 42, 3.8), YELLOW, None, 1, 1); a.dots([(40, 42), (40, 43)], edge)
    return a.im


@art("cat", 720, 128, True)
def cat(a):
    for k in range(9): a.im.paste(cat_frame(k / 4 - 1), (k * 80, 0))


# =================== outside ===================
NEAR_TO, FAR_TO = (196, 232, 252), (206, 238, 254)
TRUNK = (150, 112, 96)
GLASS = (148, 188, 224)


def tree(a, cx, top, w, col, seed):
    """A trunk that forks into a crown of leaf clumps: dark underneath, light on the top left."""
    rnd = random.Random(seed); r = w / 2; cy = top + r * .94
    a.shape(a.poly([(cx - w * .055, cy), (cx + w * .055, cy), (cx + w * .085, 202), (cx - w * .085, 202)]), TRUNK, None, 0, 2)
    for s, k in ((-1, .46), (1, .40)): a.paint(a.line([(cx, cy + r * .95), (cx + s * r * k, cy + r * .5)], max(2.2, w * .05), 1.6), TRUNK)
    clumps = [(cx + r * .66 * math.cos(t) * rnd.uniform(.92, 1.06), cy + r * .56 * math.sin(t), r * rnd.uniform(.34, .42)) for t in (k * math.pi * 2 / 9 + .3 for k in range(9))]
    crown = union(a.ell(cx, cy, r * .72, r * .66), *[a.ell(*c) for c in clumps])
    a.paint(crown, dk(col, .2)); a.paint(both(crown, shift(crown, -2, -int(r * .2))), col)
    for x, y, q in sorted(clumps, key=lambda c: c[1]) + [(cx - r * .1, cy - r * .1, r * .36), (cx + r * .28, cy + r * .1, r * .3)]:
        if y > cy + r * .3: continue
        a.paint(less(a.ell(x, y, q), a.ell(x + q * .16, y + q * .24, q)), lt(col, .3), crown)
        a.paint(less(a.ell(x, y, q), a.ell(x - q * .1, y - q * .2, q)), dk(col, .12), crown)


def pine(a, cx, top, w):
    col = (92, 156, 130); a.paint(a.box(cx - 2, top + 66, cx + 3, 202), TRUNK)
    for i in (3, 2, 1, 0):
        half = w * (.2 + i * .1); y0 = top + i * 15; y1 = y0 + 27
        m = a.poly([(cx + .5, y0), (cx + half * .5, y0 + 15), (cx + half + .5, y1), (cx + half * .4, y1 - 2), (cx, y1 + 1), (cx - half * .4, y1 - 2), (cx - half, y1), (cx - half * .5, y0 + 15)])
        a.paint(shift(m, 0, 2), dk(col, .26)); a.paint(m, col); a.paint(both(m, a.box(int(cx) + 2, 0, a.w, 202)), dk(col, .16)); a.paint(less(m, shift(m, 1, 1)), lt(col, .22), m)


def home(a, x, top, w, wall, roof, gable):
    if gable:
        b = a.paint(a.poly([(x, top), (x + w / 2, top - 27), (x + w, top), (x + w, 202), (x, 202)]), wall)
        a.shape(a.box(x + w - 16, top - 24, x + w - 8, top - 4), (186, 112, 100), None, 1, 2)
        a.shape(a.poly([(x - 5, top + 2), (x + w / 2, top - 30), (x + w + 5, top + 2), (x + w + 5, top + 6), (x + w / 2, top - 23), (x - 5, top + 6)]), roof, None, 1, 2)
        a.shape(a.ell(x + w / 2, top - 7, 5), WHITE, None, 0, 1); a.paint(a.ell(x + w / 2, top - 7, 3.6), GLASS)
    else:
        b = a.paint(a.box(x, top, x + w, 202), wall)
        a.shape(a.box(x + w - 20, top - 25, x + w - 10, top - 10), (186, 112, 100), None, 1, 2); a.paint(a.box(x + w - 21, top - 26, x + w - 9, top - 23), dk((186, 112, 100), .2))
        r = a.shape(a.poly([(x + 5, top - 20), (x + w - 5, top - 20), (x + w + 5, top), (x - 5, top)]), roof, None, 1, 2)
        for y in range(top - 15, top - 2, 5):
            a.paint(a.box(x - 6, y, x + w + 6, y + 1), dk(roof, .14), r)
            for k in range(x - 6 + (y % 2) * 3, x + w + 6, 7): a.paint(a.box(k, y - 4, k + 1, y), dk(roof, .1), r)
    a.paint(a.box(x, top + (6 if gable else 0), x + w, top + (8 if gable else 3)), dk(wall, .14), b); a.paint(a.box(x + w - 7, top, x + w, 202), dk(wall, .1), b)
    for wx in ((x + w // 2 - 6,) if gable else (x + 8, x + w - 21)):
        a.paint(a.box(wx - 1, top + 9, wx + 14, top + 26), WHITE); a.paint(a.box(wx, top + 10, wx + 13, top + 25), GLASS)
        a.paint(a.box(wx + 6, top + 10, wx + 7, top + 25), WHITE); a.paint(a.box(wx, top + 17, wx + 13, top + 18), WHITE); a.paint(a.box(wx - 2, top + 26, wx + 15, top + 28), dk(wall, .22))


def near_day():
    a = Art(520, 202); hedge = (164, 206, 176); rnd = random.Random(3); x = -20
    row = [a.box(0, 158, 520, 202), a.ell(488, 160, 22, 26), a.ell(318, 160, 18, 28)]
    while x < 520: r = rnd.randint(15, 27); row.append(a.ell(x + r, 158 + rnd.randint(-4, 5), r, r * .85)); x += rnd.randint(18, 32)
    m = union(*row); a.paint(m, hedge); a.paint(less(m, shift(m, 1, 2)), lt(hedge, .3), a.box(2, 0, 520, 202))
    home(a, 56, 130, 56, (248, 236, 204), (214, 112, 96), False)
    home(a, 262, 138, 46, (246, 198, 190), (214, 112, 96), True)
    home(a, 420, 128, 66, (206, 222, 246), (128, 140, 186), False)
    leaf = ((112, 176, 116), (140, 190, 112), (92, 162, 132))
    for i, (x, top, w, c) in enumerate(((-14, 114, 66, 0), (100, 92, 74, 1), (158, 122, 50, 2), (198, 98, 66, 0), (310, 88, 80, 0), (378, 134, 46, 1), (482, 106, 58, 2))): tree(a, x + w / 2, top, w, leaf[c], i + 4)
    for x, top in ((55, 120), (249, 116), (301, 108)): pine(a, x, top, 32)
    return a.im


def near_view(night):
    from bg_common import fade
    day = fade(near_day(), .24, NEAR_TO)
    if not night: return day
    out = fade(day, .74, (26, 34, 76)); p, q = near_day().load(), out.load()
    for y in range(202):
        for x in range(520):
            if p[x, y][:3] == GLASS: q[x, y] = (255, 212, 118, 255)
    return out


@art("near", 520, 202)
def near(a): a.im = near_view(False)


@art("near_night", 520, 202)
def near_night(a): a.im = near_view(True)


def cloud(a, x, y, w, col, low, hi):
    """Flat bottom, lumps on top, soft shade underneath."""
    h = w * .4; base = y + h
    m = union(*[a.ell(x + w * u, base - w * v, w * r) for u, v, r in ((.15, .10, .125), (.36, .20, .2), (.6, .17, .165), (.82, .09, .115))], a.box(x + w * .1, base - w * .14, x + w * .9, base + 1, 3))
    m = less(m, a.box(0, base + 1, 520, 202)); a.paint(m, col)
    a.paint(less(m, shift(m, 0, -max(3, int(w * .07)))), low, m); a.paint(less(m, shift(m, 1, 2)), hi, m)


def hills(a, cols, light):
    for x, r, k in ((130, 90, 1), (430, 100, 1), (-40, 110, 0), (270, 130, 0)):
        m = a.ell(x + r, 112 + r * .72, r * 1.42, r * .72); a.paint(m, cols[k]); a.paint(less(m, shift(m, 1, 2)), light, a.box(2, 0, 520, 202))
    a.paint(a.box(0, 176, 520, 202), cols[0])


def bands(a, cols):
    for i, c in enumerate(cols):
        a.paint(a.box(0, i * 30, 520, 202 if i == 5 else i * 30 + 30), c)
        if i:                                                  # a checked row softens each step
            for k in (0, 1): a.dots([(x, i * 30 - 1 - k * 2) for x in range(k * 2, 520, 2 + k * 2)], c)


@art("sky", 520, 202)
def sky(a):
    bands(a, ((122, 196, 248), (138, 207, 249), (156, 218, 251), (176, 228, 252), (198, 237, 253), (218, 244, 255)))
    a.tint(a.ell(312, 46, 23), (255, 246, 200), .35); a.paint(a.ell(312, 46, 16.4), (252, 238, 164)); a.paint(a.ell(312, 46, 12.6), (252, 230, 136))
    for x, y, w in ((14, 60, 100), (200, 78, 74), (360, 50, 80)): cloud(a, x, y, w, (246, 251, 255), (216, 235, 250), (255, 255, 255))
    hills(a, ((180, 219, 226), (192, 226, 231)), (206, 235, 238))


@art("sky_night", 520, 202)
def sky_night(a):
    bands(a, ((22, 26, 62), (28, 34, 76), (36, 44, 90), (46, 56, 104), (58, 70, 118), (70, 84, 130)))
    rnd = random.Random(20)
    for _ in range(130): a.dots([(rnd.randint(0, 519), rnd.randint(16, 130))], rnd.choice(((250, 246, 224), (190, 200, 236), (130, 144, 196))))
    for _ in range(12): a.paint(a.star(rnd.randint(4, 515) + .5, rnd.randint(18, 110) + .5, 2.6, .3, 4), (240, 238, 226))
    a.tint(a.ell(154, 54, 23), (150, 160, 210), .16); m = a.paint(a.ell(154, 54, 15.6), (250, 242, 210)); a.paint(less(m, shift(m, -2, -2)), (228, 216, 190), m)
    for x, y, r in ((-6, -4, 3.7), (5, 3, 2.8), (-2, 8, 2), (6, -7, 2)): a.paint(a.ell(154 + x, 54 + y, r), (230, 218, 186), m)
    for x, y, w in ((14, 80, 90), (200, 88, 70), (360, 68, 80)): cloud(a, x, y, w, (74, 84, 134), (62, 72, 122), (92, 102, 152))
    hills(a, ((40, 52, 96), (46, 58, 104)), (58, 70, 118))


@art("kite", 25, 34)
def kite(a):
    p, g, w = (164, 138, 212), (130, 200, 172), (255, 252, 244); top, right, bot, left, mid = (12.5, 0), (25, 14.5), (12.5, 34), (0, 14.5), (12.5, 14.5)
    for t, c in (((top, right, mid), dk(p, .1)), ((right, bot, mid), dk(g, .1)), ((bot, left, mid), p), ((left, top, mid), g)): a.paint(a.poly(t), c)
    whole = a.poly([top, right, bot, left]); a.paint(both(whole, a.box(12, 0, 13, 34)), w); a.paint(both(whole, a.box(0, 14, 25, 15)), w)


@art("plane", 110, 17)
def plane(a):
    white, grey = (250, 251, 254), (190, 206, 232); d = ImageDraw.Draw(a.im)
    for x in range(78):                                        # two vapour trails that fade out behind
        for y0, k in ((6, 3), (9, 5)): y = y0 + round((77 - x) / 77 * k); d.point([x, y], fill=(255, 255, 255, int(235 * (x / 77) ** 1.3)))
    a.paint(a.poly([(77, 7), (82, 7), (79, 0), (75, 0)]), grey)
    a.paint(a.poly([(88, 6), (93, 6), (87, 2), (84, 2)]), dk(grey, .1))
    b = a.paint(a.poly([(75, 6), (101, 5), (107, 7), (110, 9), (105, 11), (80, 11), (75, 8)]), white); a.paint(less(b, shift(b, 0, -1)), grey, b)
    a.paint(a.poly([(87, 9), (96, 9), (85, 17), (81, 17)]), grey); a.paint(a.box(102, 7, 105, 8), (110, 140, 190))
    a.dots([(x, 8) for x in range(82, 101, 2)], (130, 156, 200))
