"""The Dec 21 asset refresh: redrawn desk pieces, background pieces and console icons.

Run: python3 design/theme/refresh.py   (needs Pillow), after export_game.py.
Writes pictures over the ones in web/desk/, and the console icons (console_icons.py) to src/icons.c.
Half-size pixels, like the other art scripts.
"""
import math, os, random
from PIL import Image, ImageDraw
import export_game as E                       # loads the art scripts, changes folder
import crt, can as C, chest, collection, pile, console_icons
import bg_props as P, bg_wall as Wl, bg_outside as O
from bg_common import (GROUND, ROOT, CREAM, SS, shade, text, fade, canvas, crop, poly, ell, stroke,
                       contact, stepped_text, PROP_FADE)

OUT = crt.OUT
DESK = os.path.join(ROOT, "web", "desk")


def save(im, name):
    b = im.getbbox()
    im = im.crop(b)
    im.resize((im.width * 2, im.height * 2), Image.NEAREST).save(os.path.join(DESK, name + ".png"))
    print("%-14s %3dx%-3d at %d,%d" % (name, im.width * 2, im.height * 2, b[0] * 2, b[1] * 2))


def desk_canvas(w=1000):
    im = Image.new("RGBA", (w, 240))
    return im, ImageDraw.Draw(im)


# ---------- can: a 90s design with stripes ----------
CREAMY, TEAL, PLUM, CORAL, SUN = (244, 240, 228), (44, 150, 156), (104, 72, 150), (236, 112, 96), (250, 200, 84)


def can_layer(paint):
    """A 40 x 64 sheet of art, wrapped round the can by can.py's mask and shading."""
    def mark(im, d, cx, top, ink, body):
        layer = Image.new("RGBA", (42, 65)); paint(ImageDraw.Draw(layer)); im._mark = (layer, (cx - 21, top))
    return mark


COLA = ("..###........##......",
        ".#####.......##......",
        "##..##.......##......",
        "##......###..##..###.",
        "##.....#####.##.....#",
        "##.....##.##.##..####",
        "##..##.##.##.##.##..#",
        ".#####.#####.##.##..#",
        "..###...###..##..####")
STRIPES = (SUN, CORAL, PLUM, TEAL)


def striped_star(d, cx, cy, r, tilt=27):
    """A star cut from the same four stripes, turned to climb at the same angle as them."""
    m = Image.new("L", (42, 65))
    far = lambda k: r if k % 2 == 0 else r * .45
    pts = [(cx + far(k) * math.sin(k * math.pi / 5 - math.radians(tilt)), cy - far(k) * math.cos(k * math.pi / 5 - math.radians(tilt))) for k in range(10)]
    ImageDraw.Draw(m).polygon(pts, fill=255)
    l, t, rr, b = m.getbbox()
    for x in range(l, rr):
        for y in range(t, b):
            if m.getpixel((x, y)):
                k = (y - t + (x - (l + rr) / 2) * .5) / ((b - t) / 4)
                d.point([x, y], fill=STRIPES[max(0, min(3, int(k)))])


def design_stripes(d, slope=.5, bend=8, x0=17, lift=11, star=(9, 25, 8, 27), ink=PLUM):
    """Cream with four stripes that bend up. A striped star and "Cola" climb along the top one."""
    rise = lambda x: int(max(0, x - bend) * slope)
    for k, c in enumerate(STRIPES):
        for x in range(42):
            y = 36 + k * 4 - rise(x)
            d.rectangle([x, y, x, y + 3], fill=c)
    for y, row in enumerate(COLA):
        for x, c in enumerate(row):
            if c == "#": d.point([x0 + x, 36 - lift + y - rise(x0 + x)], fill=ink)
    striped_star(d, *star)


def make_can():
    im, _ = desk_canvas()
    C.can(im, 150, CREAMY, CREAMY, (30, 0), 0, can_layer(design_stripes))
    save(im, "can")


# ---------- chest: the note on the lid, a star on the lock ----------
def star_lock(d, cx, cy):
    d.rounded_rectangle([cx - 11, cy - 10, cx + 11, cy + 11], 3, fill=(110, 110, 130), outline=OUT)
    d.line([cx - 9, cy - 9, cx + 9, cy - 9], fill=(150, 150, 170))
    chest.star(d, cx, cy + 1, 9, chest.GOLD)
    d.rectangle([cx - 1, cy, cx, cy + 3], fill=OUT)


def make_chest():
    real_star = chest.star
    for name, is_open in (("chest", False), ("chest_open", True)):
        im, d = desk_canvas()
        chest.star = lambda *a, **k: None                    # the star moves to the lock
        chest.chest_c(im, d, 201, is_open, 1.5)
        chest.star = real_star
        cx, seam = 201 + 43, GROUND - 48
        star_lock(d, cx, seam + 16)
        if not is_open:
            collection.small_note(im, 201 + 24, GROUND - 73, 38, 20, "Faves", text_y=6, line_y=14, tape_top=4)
        save(im, name)


# ---------- the three dark books: new colours, each with its own spine ----------
def book_marks(d, kind, x0, x1, y0, y1, col):
    if kind == "foot":                                        # big footprints
        for fx, fy in ((x0 + 4, y0 + 4), (x1 - 12, y0 + 8)):
            for ty, row in enumerate(("#.#.#.#", "#.#.#.#", ".......", ".#####.", "#######", "#######", ".#####.", "..####.", "..####.", "..####.", "...##..")):
                for tx, ch in enumerate(row):
                    if ch == "#": d.point([fx + tx, fy + ty], fill=col)
    if kind == "teeth":                                       # a shark's bite along both edges
        for x in range(x0 + 3, x1 - 5, 6):
            d.polygon([(x, y0 + 2), (x + 4, y0 + 2), (x + 2, y0 + 5)], fill=col)
            d.polygon([(x, y1 - 3), (x + 4, y1 - 3), (x + 2, y1 - 6)], fill=col)
    if kind == "bat":
        for bx in (x0 + 4, x1 - 13):
            y = y0 + 9
            d.polygon([(bx, y), (bx + 4, y + 2), (bx + 8, y), (bx + 7, y + 5), (bx + 4, y + 3), (bx + 1, y + 5)], fill=col)


def make_books(im, d, x0):
    """Same sizes and places as before, so the standing spots don't move."""
    rows = [((78, 138, 92), "BIGFOOT", (244, 232, 190), 78, 0, "foot"),
            ((222, 170, 62), "SHARKS!", (70, 58, 92), 74, 4, "teeth"),
            ((178, 66, 58), "DRACULA", (250, 214, 120), 78, -2, "bat")]
    y = GROUND
    for col, title, tcol, ln, dx, kind in rows:
        plain = pile.label
        pile.label = lambda *a, **k: None
        pile.book(im, d, x0 + dx, y, col, "", shade(col, 26), ln, 24)
        pile.label = plain
        r = x0 + dx + ln - 7
        d.rectangle([x0 + dx + 3, y - 21, r - 3, y - 4], fill=col)          # no gold bands
        book_marks(d, kind, x0 + dx, r, y - 24, y, (150, 200, 150) if kind == "foot" else shade(col, -60) if kind != "teeth" else (252, 246, 226))
        w = len(title) * 6 - 1
        pile.label(im, x0 + dx + (ln - 7 - w) // 2 + 1, y - 15, title, tcol)
        y -= 24
    return x0 + 4, x0 + 64, x0 + 80


# ---------- mitt: fat fingers sewn together, a real web, a deep pocket ----------
def mitt():
    im, d = canvas(170, 120)
    b = im.height - 1
    L, D, DD, H = (204, 142, 92), (166, 106, 66), (128, 80, 58), (232, 178, 124)
    thong = (246, 216, 168)
    contact(im, 18, 152)
    # four fingers, fanned to the right and overlapping
    for tx, ty in ((108, b - 84), (128, b - 74), (142, b - 56), (146, b - 35)):
        stroke(d, [(84, b - 24), (tx, ty)], DD, 28)
        stroke(d, [(84, b - 24), (tx, ty)], L, 25)
        ang = math.atan2(ty - (b - 24), tx - 84)
        ox, oy = math.sin(ang) * 7, -math.cos(ang) * 7
        stroke(d, [(tx - 26 * math.cos(ang) + ox, ty - 26 * math.sin(ang) + oy), (tx + ox * .9, ty + oy * .9)], H, 3)
    # lacing across the finger tips
    for x, y in ((117, b - 86), (136, b - 70), (147, b - 50)):
        stroke(d, [(x - 4, y - 1), (x + 3, y + 5)], thong, 2)
        stroke(d, [(x - 8, y + 4), (x - 1, y + 10)], thong, 2)
    # thumb
    stroke(d, [(56, b - 20), (34, b - 42), (28, b - 72)], DD, 31)
    stroke(d, [(56, b - 20), (34, b - 42), (28, b - 72)], L, 28)
    stroke(d, [(20, b - 74), (24, b - 48), (32, b - 34)], H, 3)
    # the web: a bar along the top, two uprights and a cross bar
    poly(d, [(34, b - 84), (100, b - 88), (92, b - 40), (46, b - 40)], DD)
    stroke(d, [(50, b - 82), (56, b - 44)], L, 9)
    stroke(d, [(84, b - 84), (80, b - 44)], L, 9)
    stroke(d, [(42, b - 63), (92, b - 65)], L, 9)
    stroke(d, [(32, b - 84), (64, b - 80), (102, b - 88)], D, 12)
    stroke(d, [(32, b - 86), (64, b - 82), (102, b - 90)], L, 9)
    for x, y in ((40, b - 86), (52, b - 84), (64, b - 82), (76, b - 84), (88, b - 87)):
        d.rectangle([x, y, x + 1, y + 3], fill=thong)
    for x, y in ((50, b - 65), (82, b - 67)):
        d.line([x, y, x + 5, y + 5], fill=thong); d.line([x + 5, y, x, y + 5], fill=thong)
    # the pocket, then the ball sitting in it
    ell(d, 40, b - 60, 114, b - 6, DD)
    ell(d, 46, b - 56, 108, b - 10, D)
    im.alpha_composite(P.ball(), (62, b - 62))
    d = ImageDraw.Draw(im)
    # the heel in front, with a rolled edge and stitches
    heel = [(20, b - 38), (32, b - 44), (46, b - 30), (66, b - 22), (92, b - 22), (114, b - 32), (134, b - 44),
            (150, b - 36), (146, b - 16), (128, b - 4), (104, b), (54, b), (32, b - 8)]
    poly(d, heel, L)
    poly(d, [(54, b), (104, b), (128, b - 4), (146, b - 16), (150, b - 34), (138, b - 18), (108, b - 7), (56, b - 6), (34, b - 14), (32, b - 8)], D)
    stroke(d, [(32, b - 43), (46, b - 30), (66, b - 22), (92, b - 22), (114, b - 32), (134, b - 43)], H, 4)
    for x, y in ((44, b - 22), (54, b - 17), (64, b - 14), (74, b - 13), (84, b - 13), (94, b - 14), (104, b - 17), (114, b - 22), (123, b - 28)):
        d.rectangle([x, y, x + 4, y + 1], fill=thong)
    # wrist strap with a button
    d.rounded_rectangle([14, b - 32, 36, b - 13], 4, fill=DD)
    d.rounded_rectangle([14, b - 33, 35, b - 15], 4, fill=D)
    d.line([17, b - 32, 32, b - 32], fill=L)
    ell(d, 20, b - 28, 28, b - 20, (236, 196, 96)); ell(d, 22, b - 26, 25, b - 23, (255, 236, 176))
    return crop(im)


# ---------- comics, filed in a cardboard box ----------
def cover(title, back, band, ink, art):
    w, h = 62, 86
    im, d = canvas(w, h)
    d.rectangle([0, 0, w - 1, h - 1], fill=P.WHITE)
    d.rectangle([2, 2, w - 3, h - 3], fill=back)
    art(im, d)
    d.rectangle([2, 2, w - 3, 23], fill=band)
    t = Image.new("RGBA", (len(title) * 6, 8)); text(ImageDraw.Draw(t), 0, 0, title, ink)
    t = t.crop(t.getbbox()).resize((t.crop(t.getbbox()).width * 2, t.crop(t.getbbox()).height * 2), Image.NEAREST)
    im.alpha_composite(t, ((w - t.width) // 2, 6))
    return im


def art_rocket(im, d):
    cx, cy = 30, 56
    poly(d, [(cx + (28 if i % 2 == 0 else 18) * math.cos(i * math.pi / 9), cy + (28 if i % 2 == 0 else 18) * math.sin(i * math.pi / 9)) for i in range(18)], (250, 240, 220))
    poly(d, [(cx - 12, cy + 6), (cx + 2, cy - 12), (cx + 17, cy - 18), (cx + 12, cy - 3), (cx - 6, cy + 12)], P.RED)
    ell(d, cx + 1, cy - 10, cx + 8, cy - 3, P.BLUE)
    poly(d, [(cx - 12, cy + 6), (cx - 19, cy + 1), (cx - 6, cy - 2)], SS(P.RED, -40))
    poly(d, [(cx - 6, cy + 12), (cx, cy + 19), (cx + 3, cy + 5)], SS(P.RED, -40))
    poly(d, [(cx - 10, cy + 9), (cx - 22, cy + 22), (cx - 8, cy + 14)], (250, 170, 70))


def art_bolt(im, d):
    for k in range(9):
        a0 = k * 40
        d.pieslice([-24, 0, 86, 110], a0, a0 + 20, fill=(120, 170, 224))
    d.rectangle([0, 0, 1, 85], fill=P.WHITE); d.rectangle([60, 0, 61, 85], fill=P.WHITE)
    d.rectangle([0, 84, 61, 85], fill=P.WHITE)
    poly(d, [(36, 27), (16, 58), (28, 58), (20, 82), (47, 48), (34, 48), (46, 27)], (170, 62, 74))
    poly(d, [(34, 27), (14, 56), (27, 56), (20, 78), (44, 46), (31, 46), (43, 27)], (255, 220, 96))


def comics():
    """A cardboard box of comics: the front cover shows over the edge, the rest are filed behind it."""
    im, d = canvas(150, 130)
    b = im.height - 1
    contact(im, 14, 134)
    card, inside, low = (222, 180, 130), (150, 108, 80), (198, 154, 108)
    x0, x1, lip = 18, 130, b - 46
    d.rectangle([x0, lip - 8, x1, lip + 4], fill=inside)                       # the back wall
    for x, up, c in ((28, 30, P.GREEN), (34, 35, P.WHITE), (39, 32, P.BLUE), (110, 31, P.RED), (105, 36, P.WHITE), (100, 33, (232, 190, 100))):
        d.rectangle([x, lip - up, x + 14, lip + 4], fill=c)                    # the ones behind, at odd heights
        d.line([x, lip - up, x + 14, lip - up], fill=SS(c, 22)); d.line([x, lip - up, x, lip], fill=SS(c, -26))
    im.alpha_composite(cover("BOLT!", P.BLUE, (224, 108, 100), (255, 240, 190), art_bolt), (51, lip - 48))
    im.alpha_composite(cover("ZOOM!", P.PURPLE, P.YELLOW, (170, 62, 74), art_rocket), (41, lip - 40))
    d = ImageDraw.Draw(im)
    d.line([40, lip - 40, 40, lip], fill=(120, 96, 130))
    d.rectangle([x0, lip, x1, b], fill=card)                                   # the front of the box
    d.rectangle([x0, lip, x1, lip + 1], fill=SS(card, 24)); d.rectangle([x1 - 5, lip + 2, x1, b], fill=low); d.line([x0, b, x1, b], fill=low)
    d.rounded_rectangle([62, lip + 7, 86, lip + 13], 3, fill=inside)           # the hand hole
    collection.small_note(im, 53, lip + 21, 43, 19, "Comics", text_y=5, line_y=13, tape_top=4)
    return crop(im)


# ---------- the alarm clock on the book stack; the game draws the hands ----------
def clock_stack():
    real = P.stroke
    def no_hands(d, pts, col, w):
        if pts and pts[0] == (45, 65) and col == P.INK: return
        real(d, pts, col, w)
    P.stroke = no_hands
    ck = P.clock("A")
    P.stroke = real
    im, d = canvas(150, 200)
    b = im.height - 1
    contact(im, 14, 122)
    y = b
    for title, col, x0, x1, th in (("ATLAS", P.BLUE, 14, 122, 22), ("OCEANS", P.YELLOW, 10, 114, 21), ("PIRATES", P.GREEN, 18, 112, 20)):
        P.spine(d, x0, y - th + 1, x1, y, col)
        t = Image.new("RGBA", (len(title) * 6, 8)); text(ImageDraw.Draw(t), 0, 0, title, (110, 78, 92))
        im.alpha_composite(t, ((x0 + x1 - 12 - t.width) // 2, y - th // 2 - 3))
        y -= th
    im.alpha_composite(ck, (30, y - ck.height + 2))
    face = (30 + 45 - (P_CLOCK_LEFT := 45 - ck.width // 2), y - ck.height + 2 + (ck.height - 1 - 34))
    l, t, *_ = im.getbbox()
    print("clock face centre in the picture:", (face[0] - l) * 2, (face[1] - t) * 2)
    return crop(im)


# ---------- windows with curtains, and a bird on one sill ----------
def window(plant):
    im = Image.new("RGBA", (220, 240))
    x, y, w, h = 40, Wl.WIN_TOP, Wl.WIN_W, Wl.WIN_H
    Wl.window(im, x, "C", outside=Image.new("RGBA", (w, h)), plant=plant)
    d = ImageDraw.Draw(im)
    c, fold, hem, rod = (240, 172, 152), (226, 146, 134), (250, 206, 178), (206, 164, 122)
    d.rectangle([x - 22, y - 13, x + w + 21, y - 11], fill=rod)
    for ex in (x - 26, x + w + 20): ell(d, ex, y - 16, ex + 6, y - 8, rod)
    for side in (-1, 1):
        edge = x - 17 if side < 0 else x + w + 16
        Q = lambda dx, yy: (edge - side * dx, yy)
        poly(d, [Q(0, y - 12), Q(40, y - 12), Q(37, y + 14), Q(26, y + 46), Q(13, y + 70), Q(0, y + 70)], c)
        poly(d, [Q(1, y + 76), Q(13, y + 76), Q(22, y + 100), Q(25, y + h + 6), Q(-3, y + h + 6), Q(-2, y + 100)], c)
        for a_, m_, e_ in ((8, 7, 4), (19, 15, 7), (30, 24, 10)):
            stroke(d, [Q(a_, y - 9), Q(m_, y + 40), Q(e_, y + 68)], fold, 3)
        for a_, e_ in ((4, 4), (9, 14)):
            stroke(d, [Q(a_, y + 80), Q(e_, y + h + 4)], fold, 3)
        stroke(d, [Q(-2, y + h + 4), Q(24, y + h + 4)], hem, 3)
        poly(d, [Q(-2, y + 68), Q(15, y + 68), Q(15, y + 77), Q(-2, y + 77)], (250, 206, 110))
        for k in range(0, 41, 10):
            q = Q(k, y - 14); d.rectangle([q[0] - 1, q[1], q[0] + 1, q[1] + 4], fill=(236, 206, 150))
    l, t, *_ = im.getbbox()
    print("glass inside the window picture:", (x - l) * 2, (y - t) * 2, "picture top", t * 2)
    return im


# ---------- trees with leaf clumps and branches ----------
def tree(d, x, top, w, col, base):
    rnd = random.Random(int(x * 7 + w))
    cx, cy, r = x + w / 2, top + w * .48, w * .5
    dark, mid, hi = SS(col, -26), col, SS(col, 24)
    clumps = []
    for i in range(11):                                       # an uneven ring, then the middle
        an = i * 2 * math.pi / 11 + rnd.uniform(-.15, .15)
        rr = r * rnd.uniform(.60, .72)
        clumps.append((cx + rr * math.cos(an), cy + rr * .86 * math.sin(an), r * rnd.uniform(.30, .40)))
    ell(d, cx - r * .72, cy - r * .62, cx + r * .72, cy + r * .62, dark)
    for px, py, pr in clumps: ell(d, px - pr, py - pr, px + pr, py + pr, dark)
    # trunk, forking up into gaps in the leaves
    fork = cy + r * .30
    poly(d, [(cx - 3, fork), (cx + 3, fork), (cx + 5, base), (cx - 5, base)], O.TRUNK)
    d.line([cx + 2, fork + 4, cx + 3, base], fill=SS(O.TRUNK, -22))
    for k, up in ((-.42, .05), (.40, -.05), (.05, -.3)):
        stroke(d, [(cx, fork + 3), (cx + k * r, cy + up * r)], O.TRUNK, 3)
    inner = [(cx + rnd.uniform(-.42, .42) * r, cy + rnd.uniform(-.5, .1) * r, r * .27) for _ in range(5)]
    for px, py, pr in sorted(clumps + inner, key=lambda c: -c[1]):
        ell(d, px - pr, py - pr - 2, px + pr * .9, py + pr * .72 - 2, mid)
    for px, py, pr in sorted(clumps + inner, key=lambda c: c[1])[:9]:
        ell(d, px - pr * .7, py - pr * .85 - 1, px + pr * .15, py - pr * .15 - 1, hi)
    # a gap low in the leaves, with the branches forking inside it
    ell(d, cx - r * .30, cy - r * .10, cx + r * .30, cy + r * .72, dark)
    d.rectangle([cx - 2, cy + r * .40, cx + 2, cy + r * .95], fill=O.TRUNK)
    for k in (-.24, .24):
        stroke(d, [(cx, cy + r * .45), (cx + k * r, cy + r * .02)], O.TRUNK, 3)
    for _ in range(int(w / 4)):                               # loose leaves
        an, rr = rnd.uniform(0, 6.28), r * rnd.uniform(.1, .92)
        lx, ly = round(cx + rr * math.cos(an)), round(cy + rr * .85 * math.sin(an))
        d.rectangle([lx, ly, lx + 2, ly + 1], fill=rnd.choice((dark, hi)))


def rain(im):
    """The same view on a wet day."""
    g = fade(im, .42, (126, 146, 172))
    d = ImageDraw.Draw(g)
    rnd = random.Random(9)
    for _ in range(420):
        x, y, n = rnd.randint(0, g.width), rnd.randint(0, g.height), rnd.randint(4, 8)
        d.line([x, y, x - n // 3, y + n], fill=(214, 228, 244))
    return g


# ---------- the cassette player in the foreground: the game draws the song's name, the reels,
# the lights and the buttons on top (desk.c) ----------
def player():
    im, d = desk_canvas()
    x0, y0, w, b = 200, GROUND - 63, 134, GROUND
    col, dark, rim = (78, 134, 206), (50, 86, 150), (126, 176, 232)
    d.rounded_rectangle([x0, y0, x0 + w - 1, b], 3, fill=col, outline=OUT)
    d.line([x0 + 3, y0 + 1, x0 + w - 4, y0 + 1], fill=shade(col, 50)); d.rectangle([x0 + 3, b - 3, x0 + w - 4, b - 1], fill=dark)
    d.rectangle([x0 + 5, y0 + 4, x0 + w - 6, y0 + 14], fill=(253, 246, 229), outline=OUT)         # the paper label
    for cx in (x0 + 19, x0 + w - 20):                                                            # speakers
        cy = y0 + 36
        d.ellipse([cx - 15, cy - 15, cx + 15, cy + 15], fill=(150, 156, 184), outline=OUT)
        d.ellipse([cx - 12, cy - 12, cx + 12, cy + 12], fill=(44, 42, 58), outline=OUT)
        for yy in range(-9, 10, 3):
            for xx in range(-9, 10, 3):
                if xx * xx + yy * yy < 100: d.point([cx + xx, cy + yy], fill=(124, 124, 150))
        d.arc([cx - 14, cy - 14, cx + 14, cy + 14], 200, 290, fill=(206, 212, 232))
    # the cassette door: a frame with a gap round it, a grip on top and two hinges below
    l, t, r, bb = x0 + 37, y0 + 18, x0 + w - 38, y0 + 50
    d.rectangle([l - 1, t - 1, r + 1, bb + 1], fill=dark)
    d.rounded_rectangle([l, t, r, bb], 2, fill=rim, outline=OUT)
    d.line([l + 2, t + 1, r - 2, t + 1], fill=(178, 212, 246)); d.line([l + 2, bb - 1, r - 2, bb - 1], fill=col)
    d.rectangle([x0 + 60, t + 1, x0 + w - 61, t + 3], fill=dark)                                  # the grip
    d.line([x0 + 60, t + 3, x0 + w - 61, t + 3], fill=(206, 226, 248))
    for hx in (l + 6, r - 13): d.rectangle([hx, bb - 1, hx + 7, bb + 2], fill=(190, 194, 212), outline=OUT)
    d.rectangle([l + 4, t + 6, r - 4, bb - 4], fill=(58, 46, 66), outline=OUT)                    # its window
    d.rectangle([l + 7, t + 8, r - 7, bb - 6], fill=(236, 130, 70)); d.line([l + 7, t + 8, r - 7, t + 8], fill=(250, 170, 110))   # the tape
    d.rectangle([l + 11, t + 11, r - 11, bb - 8], fill=(58, 46, 66))
    d.line([l + 6, t + 12, l + 10, t + 8], fill=(255, 220, 190))                                  # a glint on the glass
    d.rectangle([x0 + 45, y0 + 54, x0 + w - 46, y0 + 58], fill=(30, 26, 38))                      # behind the lights
    return im


# ---------- outside the windows ----------
def big_save(im, name):
    im.resize((im.width * 2, im.height * 2), Image.NEAREST).save(os.path.join(DESK, name + ".png"))


def flyers():
    """The plane and the kite on their own: the game moves them. The kite's string and tail
    are drawn by the game (draw_kite in desk.c)."""
    im = Image.new("RGBA", (140, 40)); O.plane(ImageDraw.Draw(im), 90, 12, "B")
    big_save(fade(im.crop(im.getbbox()), O.FAR_FADE, O.FAR_TO), "plane")
    im = Image.new("RGBA", (40, 50)); d = ImageDraw.Draw(im)
    a, b_ = (150, 120, 200), (110, 188, 150)
    top, right, bot, left, mid = (15, 5), (27, 19), (15, 38), (3, 19), (15, 19)
    for p, c in (((top, right, mid), a), ((right, bot, mid), b_), ((bot, left, mid), a), ((left, top, mid), b_)): poly(d, p, c)
    d.line([top, bot], fill=(255, 250, 240)); d.line([left, right], fill=(255, 250, 240))
    big_save(fade(im.crop(im.getbbox()), O.FAR_FADE, O.FAR_TO), "kite")


def sky_day():
    """The sky without the plane and the kite."""
    kite, plane = O.kite, O.plane
    O.kite = O.plane = lambda *a, **k: None
    im = O.far("B")
    O.kite, O.plane = kite, plane
    return im


def sky_night():
    im = Image.new("RGBA", (O.STRIP_W, GROUND)); d = ImageDraw.Draw(im)
    for i, col in enumerate(((22, 26, 62), (28, 34, 76), (36, 44, 90), (46, 56, 104), (58, 70, 118), (70, 84, 130))):
        d.rectangle([0, i * 30, O.STRIP_W, GROUND if i == 5 else i * 30 + 30], fill=col)
    rnd = random.Random(20)
    for _ in range(150):
        x, y = rnd.randint(0, O.STRIP_W - 1), rnd.randint(18, 150)
        d.point([x, y], fill=rnd.choice(((250, 246, 224), (190, 200, 236), (150, 162, 210))))
    for _ in range(14):                                       # a few bigger ones
        x, y = rnd.randint(4, O.STRIP_W - 5), rnd.randint(22, 120)
        d.line([x - 1, y, x + 1, y], fill=(214, 220, 244)); d.line([x, y - 1, x, y + 1], fill=(214, 220, 244)); d.point([x, y], fill=(255, 252, 236))
    for cx, cy in ((154, 54),):                               # the moon, in the first window
        ell(d, cx - 20, cy - 20, cx + 20, cy + 20, (36, 44, 92)); ell(d, cx - 15, cy - 15, cx + 15, cy + 15, (250, 242, 210))
        for x, y, r in ((-6, -4, 4), (5, 3, 3), (-2, 8, 2), (6, -7, 2)): ell(d, cx + x - r, cy + y - r, cx + x + r, cy + y + r, (228, 216, 184))
    for x, y, w in ((14, 84, 90), (200, 94, 70), (360, 72, 80)):
        c = Image.new("RGBA", im.size); O.cloud(ImageDraw.Draw(c), x, y, w)
        im.alpha_composite(fade(c, .78, (44, 54, 102)))
    d = ImageDraw.Draw(im)
    for x, r in ((-40, 110), (130, 90), (270, 130), (430, 100)): d.pieslice([x, 112, x + r * 2, 112 + r * 2], 180, 360, fill=(44, 56, 100))
    return im


def near_night(day):
    """The street at night, with the lights on in the houses."""
    glass = tuple(round(c + (t - c) * O.NEAR_FADE) for c, t in zip((148, 188, 224), O.NEAR_TO))
    out = fade(day, .74, (26, 34, 76))
    a, b = day.load(), out.load()
    for y in range(day.height):
        for x in range(day.width):
            if a[x, y][3] and max(abs(p - q) for p, q in zip(a[x, y], glass)) <= 2: b[x, y] = (255, 212, 118, 255)
    return out


def main():
    make_can(); make_chest()
    im, d = desk_canvas()
    M = E.M
    # the pile, as export_game.py draws it, with the new books
    old = M.PILE["books"]
    M.PILE["books"] = make_books
    real_save, wanted = E.save, {}
    E.save = lambda im_, name, shift=0: wanted.__setitem__(name, im_)
    keep = {n: open(os.path.join(DESK, n), "rb").read() for n in os.listdir(DESK)}
    E.main()
    for n, data in keep.items(): open(os.path.join(DESK, n), "wb").write(data)
    E.save, M.PILE["books"] = real_save, old
    save(wanted["pile"], "pile")
    for n in ("crt", "consoles", "recents", "search"): save(wanted[n], n)
    save(fade(mitt(), PROP_FADE), "mitt")
    save(fade(comics(), PROP_FADE), "comics")
    save(window(True), "window_plant"); save(window(False), "window")
    O.round_tree = tree
    near, sky = O.near("B"), sky_day()
    for im_, n in ((near, "near"), (sky, "sky")):
        im_.resize((im_.width * 2, im_.height * 2), Image.NEAREST).save(os.path.join(DESK, n + ".png"))
    big_save(near_night(near), "near_night"); big_save(sky_night(), "sky_night")
    flyers()
    os.makedirs(os.path.join(ROOT, "build", "rain"), exist_ok=True)
    for im_, n in ((rain(near) , "near"), (rain(sky), "sky")):
        im_.putalpha(near.getchannel("A") if n == "near" else 255)
        im_.resize((im_.width * 2, im_.height * 2), Image.NEAREST).save(os.path.join(ROOT, "build", "rain", n + ".png"))
    save(player(), "player")
    console_icons.write_icons()


if __name__ == "__main__":
    main()
