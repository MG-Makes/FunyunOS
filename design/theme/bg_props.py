"""Desk props behind the player (layer 2, scroll 0.13): the desk of a 9-year-old, early 90s.

Run: python3 design/theme/bg_props.py   (needs Pillow). Writes bg_props_options.png.
Each function returns one object with its bottom row on the desk. REF says what makes each
one recognisable.
"""
import math
from PIL import Image, ImageDraw
from bg_common import (GROUND, CREAM, INK, SS, shade, text, fade, canvas, crop, poly, ell, stroke,
                       contact, drop, stepped_text, label, put_hero, put_crt, bare_desk,
                       place, stack_rows, PROP_FADE)

REF = {
    "lamp": "A heavy round base, a bent neck and a cone shade aimed down with a warm bulb in it.",
    "globe": "A ball on a tilted axis, held by a half-ring from pole to pole, on a stem and disc.",
    "books": "Flat spines of different widths with cream page edges, one more leaning on the pile.",
    "clock": "Two bells with a hammer between them, a round white face and two splayed feet.",
    "comics": "Thin, floppy, big jagged title across the top, a few fanned flat underneath.",
    "dino": "Huge head with teeth, tiny two-finger arms, thick back legs, long tail as a prop.",
    "cars": "Low rounded body, window band, two big wheels, and they never park straight.",
    "bag": "Rounded top with a loop, a zipped front pocket, padded straps flopping onto the desk.",
    "mitt": "Fat laced fingers, a criss-cross web by the thumb, a dark pocket, a stitched ball.",
    "homework": "Loose ruled sheets with sums and a red star, a pencil across them.",
    "cassette": "A window showing two reels, piano keys along the top edge, orange foam headphones.",
}

WHITE = (253, 250, 240)
YELLOW = (250, 208, 96)
RED = (224, 108, 100)
BLUE = (112, 156, 214)
GREEN = (128, 184, 120)
TEAL = (96, 164, 164)
PURPLE = (156, 132, 196)
METAL = (178, 182, 204)
DARK = (104, 92, 116)


# ================= lamp =================
def lamp(kind="A"):
    im, d = canvas(170, 180)
    b = im.height - 1
    if kind == "A":                                   # gooseneck
        col = GREEN
        contact(im, 14, 78)
        d.pieslice([14, b - 22, 78, b + 20], 180, 360, fill=col)
        d.rectangle([14, b - 3, 78, b - 1], fill=SS(col, -40))
        d.arc([20, b - 18, 60, b + 6], 190, 260, fill=SS(col, 45))
        ell(d, 58, b - 16, 66, b - 11, YELLOW)
        def curve(p0, p1, p2, p3, n=200):             # one smooth bend
            return [tuple((1 - t) ** 3 * p0[k] + 3 * (1 - t) ** 2 * t * p1[k]
                          + 3 * (1 - t) * t * t * p2[k] + t ** 3 * p3[k] for k in (0, 1))
                    for t in (i / n for i in range(n + 1))]
        neck = curve((44, b - 20), (8, b - 80), (26, b - 170), (90, b - 137))
        tube, td = canvas(*im.size)
        stroke(td, neck, METAL, 7)
        ribs, rd = canvas(*im.size)
        run = 0
        for (x0, y0), (x1, y1) in zip(neck, neck[1:]):       # evenly spaced, kept inside the tube
            run += math.hypot(x1 - x0, y1 - y0)
            if run >= 7:
                run = 0
                an = math.atan2(y1 - y0, x1 - x0) + math.pi / 2
                rd.line([x1 - 6 * math.cos(an), y1 - 6 * math.sin(an),
                         x1 + 6 * math.cos(an), y1 + 6 * math.sin(an)], fill=SS(METAL, -26))
        ribs.putalpha(Image.composite(ribs.getchannel("A"), Image.new("L", im.size), tube.getchannel("A")))
        tube.alpha_composite(ribs)
        im.alpha_composite(tube)
        d = ImageDraw.Draw(im)
        # the shade: a bell pointing down and to the right
        ell(d, 92, b - 118, 140, b - 94, (255, 236, 160))          # glow and bulb, behind the shade
        ell(d, 108, b - 108, 128, b - 93, (255, 246, 190))
        poly(d, [(80, b - 144), (96, b - 148), (118, b - 140), (134, b - 124), (142, b - 108),
                 (92, b - 96), (80, b - 120)], col)
        stroke(d, [(92, b - 97), (141, b - 108)], SS(col, -30), 4)
        stroke(d, [(86, b - 140), (94, b - 143), (110, b - 137)], SS(col, 45), 3)
        ell(d, 80, b - 146, 92, b - 134, SS(col, -30))
    elif kind == "B":                                 # jointed arm with springs
        col = RED
        contact(im, 20, 84)
        d.rounded_rectangle([20, b - 10, 84, b], 4, fill=col)
        d.line([23, b - 9, 80, b - 9], fill=SS(col, 40))
        d.rectangle([46, b - 18, 58, b - 10], fill=SS(col, -30))
        for off in (0, 7):
            stroke(d, [(48 + off, b - 16), (20 + off, b - 84)], METAL, 3)
            stroke(d, [(22 + off, b - 86), (84 + off, b - 134)], METAL, 3)
        for i in range(9):                            # a spring beside the lower arm
            x, y = 50 - i * 2.4, b - 30 - i * 5.6
            d.line([x + 7, y, x + 13, y - 2], fill=SS(METAL, -40))
        for x, y in ((24, b - 86), (52, b - 16), (90, b - 135)):
            ell(d, x - 5, y - 5, x + 5, y + 5, DARK)
            ell(d, x - 2, y - 2, x + 1, y + 1, METAL)
        ell(d, 92, b - 128, 138, b - 104, (255, 236, 160))
        poly(d, [(86, b - 144), (100, b - 148), (134, b - 130), (140, b - 116), (90, b - 108)], col)
        stroke(d, [(90, b - 109), (139, b - 117)], SS(col, -30), 4)
        ell(d, 108, b - 119, 128, b - 105, (255, 246, 190))
        stroke(d, [(92, b - 141), (101, b - 143), (124, b - 131)], SS(col, 45), 3)
    else:                                             # round dome lamp
        col = YELLOW
        contact(im, 24, 76)
        d.pieslice([26, b - 16, 74, b + 14], 180, 360, fill=BLUE)
        d.rectangle([26, b - 3, 74, b - 1], fill=SS(BLUE, -40))
        stroke(d, [(50, b - 14), (50, b - 92)], METAL, 7)
        d.line([51, b - 88, 51, b - 18], fill=SS(METAL, -40))
        ell(d, 34, b - 98, 66, b - 76, (255, 246, 190))
        d.pieslice([2, b - 138, 98, b - 50], 180, 360, fill=col)
        d.rectangle([2, b - 96, 98, b - 90], fill=SS(col, -34))
        d.arc([10, b - 132, 84, b - 62], 190, 250, fill=SS(col, 45), width=4)
        ell(d, 44, b - 146, 56, b - 135, SS(col, -34))
        stroke(d, [(76, b - 90), (77, b - 66)], DARK, 1)
        ell(d, 74, b - 67, 80, b - 61, RED)
    return crop(im)


# ================= globe =================
def globe(kind="A"):
    im, d = canvas(150, 170)
    b = im.height - 1
    cx, cy, r = 68, b - 76, 48
    t = math.radians(23)
    R = r + 7
    wood = (190, 142, 100) if kind == "A" else (130, 118, 146)
    contact(im, cx - 30, cx + 30)
    d.pieslice([cx - 32, b - 14, cx + 32, b + 12], 180, 360, fill=wood)
    d.rectangle([cx - 32, b - 2, cx + 32, b - 1], fill=SS(wood, -40))
    d.arc([cx - 24, b - 11, cx + 8, b + 4], 190, 260, fill=SS(wood, 40))
    d.rectangle([cx - 4, cy + R - 2, cx + 3, b - 12], fill=wood)
    d.rectangle([cx + 1, cy + R - 2, cx + 3, b - 12], fill=SS(wood, -35))

    sea = (132, 184, 228)
    ball, bd = canvas(150, 170)
    ell(bd, cx - r, cy - r, cx + r, cy + r, sea)
    land = (156, 196, 130)
    for pts in ([(-42, -18), (-30, -34), (-12, -38), (-4, -28), (-16, -20), (-14, -10), (-26, -6),
                 (-24, 4), (-36, -4)],                                    # north
                [(-18, 6), (-4, 8), (2, 18), (-6, 30), (-10, 42), (-16, 30), (-22, 16)],   # south
                [(8, -36), (26, -40), (44, -26), (38, -14), (28, -18), (22, -10), (10, -16),
                 (14, -26)],
                [(12, -4), (28, -6), (34, 6), (26, 14), (24, 28), (16, 22), (16, 10), (8, 4)],
                [(36, 18), (48, 14), (46, 28), (36, 28)]):
        poly(bd, [(cx + x, cy + y) for x, y in pts], land)
    for k in (-24, 0, 24):                            # latitude lines, faint
        half = math.sqrt(r * r - k * k)
        bd.arc([cx - half, cy + k - 8, cx + half, cy + k + 8], 10, 170, fill=SS(sea, 34))
    disc = Image.new("L", ball.size, 0)
    ImageDraw.Draw(disc).ellipse([cx - r, cy - r, cx + r, cy + r], fill=255)
    ball.putalpha(disc)
    lit = Image.new("L", ball.size, 0)
    ImageDraw.Draw(lit).ellipse([cx - r - 18, cy - r - 18, cx + r - 9, cy + r - 9], fill=255)
    night = Image.new("RGBA", ball.size, (60, 46, 96, 64))
    night.putalpha(Image.composite(Image.new("L", ball.size, 0), disc.point(lambda v: 64 if v else 0), lit))
    ball.alpha_composite(night)
    ImageDraw.Draw(ball).arc([cx - r + 7, cy - r + 7, cx + r - 7, cy + r - 7], 195, 245,
                             fill=(214, 238, 250), width=4)
    im.alpha_composite(ball)
    d = ImageDraw.Draw(im)
    brass = (214, 172, 92) if kind == "A" else METAL
    d.arc([cx - R - 2, cy - R - 2, cx + R + 2, cy + R + 2], -67, 113, fill=brass, width=5)
    for ang in (-67, 113):
        a_ = math.radians(ang)
        x, y = cx + (R - 1) * math.cos(a_), cy + (R - 1) * math.sin(a_)
        ix, iy = cx + (r - 1) * math.cos(a_), cy + (r - 1) * math.sin(a_)
        stroke(d, [(ix, iy), (x, y)], brass, 4)
        ell(d, x - 4, y - 4, x + 3, y + 3, SS(brass, -36))
    return crop(im)


# ================= books =================
def flat_book(im, x0, y1, ln, th, col, title):
    """A hardcover lying flat, spine toward us: two boards reaching past a block of cream pages."""
    d = ImageDraw.Draw(im)
    y0, x1 = y1 - th, x0 + ln
    d.rectangle([x1 - 14, y0 + 3, x1 - 3, y1 - 3], fill=(250, 242, 220))
    for y in range(y0 + 5, y1 - 3, 3):
        d.line([x1 - 11, y, x1 - 4, y], fill=(216, 198, 166))
    for ya in (y0, y1 - 2):                                            # the boards
        d.rectangle([x1 - 14, ya, x1, ya + 2], fill=SS(col, -46))
    d.rounded_rectangle([x0, y0, x1 - 13, y1], 4, fill=col)            # the rounded spine
    d.line([x0 + 3, y0 + 1, x1 - 16, y0 + 1], fill=SS(col, 34))
    d.rectangle([x0 + 2, y1 - 2, x1 - 14, y1], fill=SS(col, -34))
    for x in (x0 + 7, x0 + 11, x1 - 24, x1 - 20):                      # raised bands
        d.rectangle([x, y0 + 1, x + 1, y1 - 1], fill=(252, 232, 170))
    tw = len(title) * 6 - 1
    text(d, x0 + (ln - 13 - tw) // 2, y0 + (th - 6) // 2, title, (84, 62, 84))


def leaning_book(im, corners, h, w, col):
    """Stands on its bottom edge and rests its left side on whichever book sticks out furthest."""
    b = im.height - 1
    t = math.radians(17)
    sn, cs = math.sin(t), math.cos(t)
    foot = max(x + up * sn / cs for x, up in corners) - 2              # pressed against them
    def P(u, v):                                                       # u across the spine, v up it
        return (foot + u * cs - v * sn, b - u * sn - v * cs)
    base = w * sn                                                      # keep the low corner on the desk
    def Q(u, v):
        x, y = P(u, v)
        return (x, y + (base if u > 0 else 0) * (1 - v / h))
    d = ImageDraw.Draw(im)
    poly(d, [Q(0, 0), Q(w, 0), Q(w, h), Q(0, h)], col)
    poly(d, [Q(w - 4, 0), Q(w, 0), Q(w, h), Q(w - 4, h)], SS(col, -34))
    stroke(d, [P(1, h - 1), P(w - 3, h - 1)], SS(col, 34), 2)                          # lit top edge
    for v in (14, 20, h - 18, h - 12):
        stroke(d, [Q(2, v), Q(w - 4, v)], (252, 232, 170), 2)
    stroke(d, [Q(w / 2 - 2, 32), Q(w / 2 - 2, h - 30)], SS(col, 52), 5)



def spine(d, x0, y0, x1, y1, col, pages_right=True, mark=True):
    d.rounded_rectangle([x0, y0, x1, y1], 2, fill=col)
    d.line([x0 + 1, y0, x1 - 1, y0], fill=SS(col, 32))
    d.rectangle([x0, y1 - 2, x1, y1], fill=SS(col, -34))
    for x in (x0 + 9, x0 + 13, x1 - 20):
        d.rectangle([x, y0 + 2, x + 1, y1 - 3], fill=SS(col, -24))
    if mark:
        mid = (y0 + y1) // 2
        d.rectangle([x0 + 24, mid - 2, x1 - 32, mid + 1], fill=SS(col, 52))
    if pages_right:
        d.rectangle([x1 - 8, y0 + 3, x1 - 1, y1 - 4], fill=(248, 238, 214))
        for y in range(y0 + 5, y1 - 4, 3):
            d.line([x1 - 7, y, x1 - 2, y], fill=(222, 206, 176))


def books(kind="A"):
    im, d = canvas(220, 140)
    b = im.height - 1
    if kind == "A":                                   # flat stack of hardcovers, one leaning on it
        contact(im, 10, 166)
        y, corners = b, []
        for x0, ln, th, col, title in ((12, 112, 22, BLUE, "ATLAS"), (20, 100, 18, RED, "PIRATES"),
                                       (10, 108, 21, (232, 190, 100), "OCEANS"), (24, 90, 15, GREEN, "BUGS")):
            flat_book(im, x0, y, ln, th, col, title)
            corners.append((x0 + ln, th + b - y))     # right end and height of its top
            y -= th + 1
        leaning_book(im, corners, 92, 17, PURPLE)
    else:                                             # a short row, the last ones slumping
        contact(im, 12, 128)
        x = 14
        for w, h, col in ((15, 92, BLUE), (19, 82, RED), (13, 96, GREEN), (17, 76, (232, 190, 100))):
            d.rounded_rectangle([x, b - h, x + w, b], 2, fill=col)
            d.line([x + 1, b - h, x + w - 1, b - h], fill=SS(col, 34))
            d.rectangle([x + w - 3, b - h + 2, x + w, b], fill=SS(col, -30))
            for y in (b - h + 10, b - 16):
                d.rectangle([x + 2, y, x + w - 4, y + 2], fill=SS(col, 52))
            x += w + 1
        for col, x0 in ((PURPLE, x + 14), (TEAL, x + 34)):      # leaning left onto the row
            poly(d, [(x0, b), (x0 + 15, b - 3), (x0 - 7, b - 78), (x0 - 22, b - 73)], col)
            poly(d, [(x0 + 11, b - 2), (x0 + 15, b - 3), (x0 - 7, b - 78), (x0 - 11, b - 77)], SS(col, -34))
            stroke(d, [(x0 - 15, b - 62), (x0 - 12, b - 52)], SS(col, 52), 5)
    return crop(im)


# ================= alarm clock =================
def clock(kind="A"):
    im, d = canvas(90, 100)
    b = im.height - 1
    col = RED if kind == "A" else TEAL
    cx, cy, r = 45, b - 34, 27
    contact(im, 20, 70)
    for k in (-1, 1):
        stroke(d, [(cx + k * 14, cy + 18), (cx + k * 23, b - 2)], SS(col, -36), 6)
        ell(d, cx + k * 23 - 5, b - 5, cx + k * 23 + 4, b, DARK)
        # a bell, tipped outwards
        bx, by = cx + k * 19, cy - 29
        d.pieslice([bx - 14, by - 12, bx + 14, by + 14], 180 + k * 30, 360 + k * 30, fill=(214, 218, 232))
        ell(d, bx + k * 5 - 2, by - 13, bx + k * 5 + 2, by - 9, DARK)
        d.arc([bx - 10, by - 8, bx + 8, by + 10], 200 + k * 30, 260 + k * 30, fill=WHITE, width=2)
        stroke(d, [(bx - k * 3, by + 4), (cx + k * 11, cy - 22)], METAL, 3)
    d.arc([cx - 17, cy - 50, cx + 17, cy - 22], 190, 350, fill=DARK, width=3)      # carry handle
    stroke(d, [(cx, cy - 26), (cx, cy - 36)], DARK, 2)
    ell(d, cx - 3, cy - 40, cx + 3, cy - 34, DARK)                                  # hammer
    ell(d, cx - r, cy - r, cx + r, cy + r, col)
    d.arc([cx - r + 2, cy - r + 2, cx + r - 2, cy + r - 2], 190, 250, fill=SS(col, 48), width=3)
    d.arc([cx - r + 1, cy - r + 1, cx + r - 1, cy + r - 1], 10, 80, fill=SS(col, -38), width=3)
    ell(d, cx - 21, cy - 21, cx + 21, cy + 21, WHITE)
    for i in range(12):
        an = math.radians(i * 30)
        r0 = 14 if i % 3 == 0 else 17
        d.line([cx + r0 * math.sin(an), cy - r0 * math.cos(an),
                cx + 18 * math.sin(an), cy - 18 * math.cos(an)], fill=INK, width=2 if i % 3 == 0 else 1)
    stroke(d, [(cx, cy), (cx - 9, cy - 6)], INK, 3)                                 # ten past ten
    stroke(d, [(cx, cy), (cx + 12, cy - 9)], INK, 2)
    ell(d, cx - 2, cy - 2, cx + 2, cy + 2, col)
    d.arc([cx - 17, cy - 17, cx + 17, cy + 17], 200, 240, fill=(214, 232, 246), width=2)
    return crop(im)


# ================= comics =================
def flat_slab(d, x0, x1, y1, col, th=6, skew=0):
    """A comic lying flat, seen from just above: its cover edge over white pages."""
    poly(d, [(x0, y1 - th), (x1, y1 - th + skew), (x1, y1 + skew), (x0, y1)], (244, 240, 230))
    poly(d, [(x0, y1 - th), (x1, y1 - th + skew), (x1, y1 - th + skew + 3), (x0, y1 - th + 3)], col)
    d.line([x0, y1, x1, y1 + skew], fill=(196, 184, 180))


def comics(kind="A"):
    im, d = canvas(180, 150)
    b = im.height - 1
    contact(im, 6, 140)
    flat_slab(d, 8, 122, b, RED)
    flat_slab(d, 16, 134, b - 6, BLUE, skew=-1)
    flat_slab(d, 4, 116, b - 12, (232, 190, 100), skew=1)
    flat_slab(d, 22, 128, b - 18, GREEN)
    poly(d, [(128, b - 24), (142, b - 30), (134, b - 18), (126, b - 18)], (244, 240, 230))   # curled corner
    if kind == "A":                                   # one stood up against the pile, leaning
        s = 0.16                                      # slope of the top edge
        x0, y0, w, h = 34, b - 126, 74, 100
        lean = 16
        poly(d, [(x0, y0), (x0 + w, y0 + w * s), (x0 + w + lean, y0 + h + w * s), (x0 + lean, y0 + h)], WHITE)
        poly(d, [(x0 + 3, y0 + 3), (x0 + w - 2, y0 + 2 + w * s), (x0 + w - 3 + lean, y0 + h - 3 + w * s),
                 (x0 + 3 + lean, y0 + h - 3)], PURPLE)
        poly(d, [(x0 + 3, y0 + 3), (x0 + w - 2, y0 + 2 + w * s), (x0 + w + 2, y0 + 30 + w * s),
                 (x0 + 7, y0 + 30)], YELLOW)
        stepped_text(im, x0 + 11, y0 + 11, "ZOOM!", (170, 62, 74), slope=s, k=2)
        d = ImageDraw.Draw(im)
        # a starburst with a rocket flying through it
        cx, cy = x0 + 48, y0 + 68
        pts = []
        for i in range(18):
            an = i * math.pi / 9
            rr = 30 if i % 2 == 0 else 18
            pts.append((cx + rr * math.cos(an), cy + rr * math.sin(an)))
        poly(d, pts, (246, 236, 220))
        poly(d, [(cx - 14, cy + 6), (cx + 2, cy - 14), (cx + 18, cy - 20), (cx + 13, cy - 4), (cx - 7, cy + 13)], RED)
        ell(d, cx + 2, cy - 11, cx + 9, cy - 4, BLUE)
        poly(d, [(cx - 14, cy + 6), (cx - 20, cy), (cx - 7, cy - 1)], SS(RED, -36))
        poly(d, [(cx - 7, cy + 13), (cx, cy + 19), (cx + 2, cy + 5)], SS(RED, -36))
        poly(d, [(cx - 12, cy + 9), (cx - 24, cy + 22), (cx - 9, cy + 14)], (250, 170, 70))
    else:                                             # all flat, a messier heap
        flat_slab(d, 0, 112, b - 24, PURPLE, skew=-3)
        flat_slab(d, 26, 138, b - 32, RED, skew=2)
        poly(d, [(16, b - 54), (108, b - 62), (128, b - 40), (32, b - 34)], WHITE)
        poly(d, [(20, b - 52), (106, b - 59), (123, b - 42), (34, b - 37)], YELLOW)
        stepped_text(im, 42, b - 54, "ZOOM!", (170, 62, 74), slope=-0.07, k=2)
    return crop(im)


# ================= plastic T. rex =================
def dino(kind="A"):
    im, d = canvas(190, 130)
    b = im.height - 1
    g, dk, lt, belly = (132, 178, 108), (108, 150, 96), (168, 206, 132), (222, 214, 160)

    def P(pts, col, dx=0):
        poly(d, [(x + dx, b - h) for x, h in pts], col)

    def E(x0, h0, x1, h1, col):
        ell(d, x0, b - h1, x1, b - h0, col)

    def foot(x, col):
        P([(x, 0), (x + 3, 7), (x + 17, 7), (x + 26, 3), (x + 26, 0)], col)
        for cx in (x + 15, x + 20, x + 25):
            d.point([cx, b], fill=WHITE)
            d.line([cx - 1, b - 1, cx, b - 1], fill=WHITE)

    def jaws(dx, dh):
        J = lambda pts, col: P([(x + dx, h + dh) for x, h in pts], col)
        J([(94, 82), (128, 84), (124, 70), (100, 72)], (150, 70, 88))           # inside of the mouth
        J([(92, 74), (100, 74), (122, 68), (124, 72), (120, 64), (102, 60), (90, 66)], g)   # lower jaw
        J([(94, 66), (104, 61), (118, 63), (106, 66)], belly)
        J([(80, 82), (84, 98), (96, 105), (112, 103), (132, 94), (134, 84), (128, 80), (100, 82), (92, 74)], g)
        J([(86, 98), (96, 104), (110, 102), (96, 99)], lt)
        for x in range(104, 128, 7):
            J([(x, 82), (x + 2, 76), (x + 4, 82)], WHITE)
        for x in range(108, 122, 7):
            J([(x, 70), (x + 2, 75), (x + 4, 69)], WHITE)
        E(99 + dx, 89 + dh, 108 + dx, 98 + dh, WHITE)
        E(103 + dx, 91 + dh, 106 + dx, 96 + dh, INK)
        J([(95, 100), (110, 98), (110, 96), (97, 97)], dk)                      # brow
        E(125 + dx, 89 + dh, 129 + dx, 92 + dh, dk)                            # nostril

    contact(im, 56 if kind == "B" else 4, 112)
    # far leg
    E(68, 24, 94, 58, dk)
    P([(78, 30), (90, 30), (88, 6), (80, 6)], dk)
    foot(80, dk)
    if kind == "A":                                   # upright, the tail props it up
        P([(62, 58), (38, 38), (18, 18), (0, 4), (1, 0), (16, 2), (40, 14), (66, 28)], g)
        P([(10, 4), (20, 5), (44, 18), (64, 32), (62, 27), (40, 14), (16, 3)], belly)
        P([(52, 34), (54, 52), (68, 66), (80, 84), (94, 86), (96, 62), (90, 40), (76, 26), (62, 26)], g)
        P([(82, 78), (94, 74), (95, 60), (88, 42), (78, 32), (80, 46), (86, 60)], belly)
        jaws(0, 0)
        for x, h in ((58, 50), (46, 40), (34, 29), (70, 62)):
            P([(x, h), (x + 7, h + 6), (x + 9, h - 1), (x + 5, h - 4)], dk)
        ax, ah = 89, 57
    else:                                             # leaning forward, tail up behind
        P([(54, 54), (30, 56), (10, 66), (0, 76), (2, 68), (16, 52), (34, 40), (58, 30)], g)
        P([(36, 40), (56, 32), (60, 38), (42, 46)], belly)
        P([(48, 34), (46, 54), (64, 66), (90, 70), (104, 82), (108, 60), (96, 40), (76, 26), (60, 26)], g)
        P([(100, 66), (106, 58), (94, 40), (78, 30), (86, 46)], belly)
        jaws(18, -10)
        for x, h in ((24, 52), (42, 53), (62, 59), (80, 63)):
            P([(x, h), (x + 6, h + 4), (x + 10, h - 2), (x + 5, h - 5)], dk)
        ax, ah = 96, 48
    # tiny arm with two claws
    stroke(d, [(ax, b - ah), (ax + 11, b - ah + 6), (ax + 17, b - ah + 2)], dk, 6)
    stroke(d, [(ax + 17, b - ah + 3), (ax + 20, b - ah + 9)], g, 3)
    stroke(d, [(ax + 14, b - ah + 4), (ax + 15, b - ah + 10)], g, 3)
    # near leg
    E(52, 20, 84, 58, g)
    P([(60, 30), (74, 26), (62, 13), (68, 5), (58, 5), (52, 14)], g)
    d.arc([54, b - 56, 82, b - 22], 190, 290, fill=lt, width=3)
    foot(56, g)
    return crop(im)


# ================= toy cars =================
def wheel(d, x, y, r=6):
    ell(d, x - r, y - r, x + r, y + r, DARK)
    ell(d, x - r // 2, y - r // 2, x + r // 2, y + r // 2, (222, 224, 236))


def car(col, kind):
    im, d = canvas(60, 34)
    b = im.height - 1
    glass = (212, 236, 248)
    if kind == "sports":
        poly(d, [(2, b - 6), (3, b - 14), (16, b - 16), (24, b - 23), (38, b - 23), (46, b - 15),
                 (57, b - 12), (58, b - 6)], col)
        poly(d, [(20, b - 16), (25, b - 21), (31, b - 21), (31, b - 16)], glass)
        poly(d, [(34, b - 21), (37, b - 21), (42, b - 16), (34, b - 16)], glass)
        d.rectangle([1, b - 19, 9, b - 17], fill=SS(col, -36))
        d.rectangle([5, b - 17, 7, b - 13], fill=SS(col, -36))
        d.rectangle([8, b - 11, 50, b - 10], fill=WHITE)
    elif kind == "bug":
        d.pieslice([10, b - 30, 46, b + 8], 180, 360, fill=col)
        d.rounded_rectangle([3, b - 16, 55, b - 6], 5, fill=col)
        d.pieslice([15, b - 26, 41, b], 185, 268, fill=glass)
        d.pieslice([15, b - 26, 41, b], 272, 355, fill=glass)
    else:                                             # wagon
        d.rounded_rectangle([4, b - 27, 40, b - 12], 4, fill=col)
        d.rounded_rectangle([3, b - 17, 56, b - 6], 4, fill=col)
        for x in (8, 19, 30):
            d.rectangle([x, b - 24, x + 8, b - 17], fill=glass)
        d.rectangle([3, b - 12, 56, b - 10], fill=(196, 150, 106))
    d.line([6, b - 14, 20, b - 14], fill=SS(col, 45))
    d.rectangle([5, b - 8, 54, b - 6], fill=SS(col, -36))
    d.rectangle([54, b - 12, 57, b - 10], fill=(255, 240, 170))
    wheel(d, 15, b - 6)
    wheel(d, 44, b - 6)
    return crop(im)


def cars(kind="A"):
    im, d = canvas(170, 60)
    b = im.height - 1
    contact(im, 4, 54)
    contact(im, 62, 112)
    contact(im, 114, 160)
    place(im, car((236, 190, 80), "bug"), 2, b)
    place(im, car(BLUE, "sports"), 60, b)
    # the wagon has driven up onto the sports car's tail
    w = car(GREEN, "wagon").rotate(-13, resample=Image.NEAREST, expand=True)
    w = w.crop(w.getbbox())
    drop(im, [(100, b - 18), (116, b - 18), (116, b), (100, b)])
    im.alpha_composite(w, (103, b - w.height + 1))
    return crop(im)


# ================= backpack =================
def bag(kind="A"):
    im, d = canvas(180, 180)
    b = im.height - 1
    col = TEAL if kind == "A" else (172, 96, 110)
    contact(im, 26, 156)
    # loop handle
    d.arc([72, b - 160, 104, b - 128], 180, 360, fill=SS(col, -40), width=6)
    # padded strap from behind the top, curling on the desk; drawn first so the bag covers it
    strap = [(56, b - 126), (36, b - 108), (20, b - 74), (16, b - 36), (22, b - 10), (38, b - 4),
             (60, b - 5)]
    drop(im, [(x + 5, y + 3) for x, y in strap] + [(x + 14, y + 3) for x, y in strap[::-1]])
    stroke(d := ImageDraw.Draw(im), strap, SS(col, -46), 11)
    stroke(d, [(x - 1, y - 2) for x, y in strap[:-1]], SS(col, -20), 3)
    d.rectangle([13, b - 44, 24, b - 34], fill=DARK)
    d.rectangle([16, b - 41, 21, b - 37], fill=METAL)
    d = ImageDraw.Draw(im)
    # body, slumped a little to one side
    body = [(40, b), (34, b - 20), (36, b - 76), (44, b - 114), (58, b - 136), (80, b - 147),
            (108, b - 142), (128, b - 122), (138, b - 90), (144, b - 40), (142, b - 8), (134, b)]
    poly(d, body, col)
    poly(d, [(108, b - 142), (128, b - 122), (138, b - 90), (144, b - 40), (142, b - 8), (134, b),
             (124, b), (128, b - 50), (122, b - 100), (100, b - 140)], SS(col, -28))
    stroke(d, [(46, b - 100), (58, b - 128), (78, b - 141)], SS(col, 30), 4)
    if kind == "A":
        d.arc([44, b - 132, 124, b - 56], 188, 352, fill=YELLOW, width=2)               # main zip
        stroke(d, [(48, b - 108), (46, b - 98)], METAL, 3)
        d.rounded_rectangle([46, b - 68, 120, b - 6], 16, fill=SS(col, -22))
        d.line([60, b - 67, 106, b - 67], fill=SS(col, 24))
        d.line([54, b - 52, 112, b - 52], fill=YELLOW, width=2)
        stroke(d, [(106, b - 51), (108, b - 40)], METAL, 3)
        d.rectangle([106, b - 41, 110, b - 35], fill=RED)
        for i, x in enumerate(range(66, 100, 3)):                                          # a star patch
            pass
        pts = []
        for i in range(10):
            an = -math.pi / 2 + i * math.pi / 5
            rr = 12 if i % 2 == 0 else 5.5
            pts.append((76 + rr * math.cos(an), b - 29 + rr * math.sin(an)))
        ell(d, 62, b - 43, 90, b - 15, WHITE)
        poly(d, pts, RED)
    else:                                             # flap and two buckles
        poly(d, [(46, b - 118), (60, b - 137), (80, b - 147), (108, b - 142), (126, b - 124),
                 (132, b - 100), (128, b - 66), (110, b - 58), (62, b - 58), (44, b - 70)], SS(col, 18))
        stroke(d, [(46, b - 70), (62, b - 59), (110, b - 59), (127, b - 66)], SS(col, -34), 3)
        for x in (62, 104):
            d.rectangle([x, b - 96, x + 9, b - 36], fill=(196, 150, 106))
            d.rectangle([x - 2, b - 54, x + 11, b - 42], fill=YELLOW)
            d.rectangle([x + 2, b - 51, x + 7, b - 45], fill=(196, 150, 106))
        d.rounded_rectangle([48, b - 34, 122, b - 6], 6, fill=SS(col, -22))
    return crop(im)


# ================= mitt and ball =================
LEATHER = (198, 136, 88)


def ball():
    im, d = canvas(40, 40)
    b = im.height - 1
    ell(d, 4, b - 31, 35, b, (250, 246, 234))
    night = Image.new("RGBA", im.size)
    ImageDraw.Draw(night).chord([4, b - 31, 35, b], 340, 140, fill=(120, 100, 130, 55))
    im.alpha_composite(night)
    d = ImageDraw.Draw(im)
    red = (214, 96, 92)
    for x0, a0, a1, k in ((-14, -48, 48, 1), (24, 132, 228, -1)):
        d.arc([x0, b - 31, x0 + 29, b - 1], a0, a1, fill=red)
        for an in range(a0 + 8, a1, 16):
            x = x0 + 14.5 + 14.5 * math.cos(math.radians(an))
            y = b - 16 + 15 * math.sin(math.radians(an))
            d.line([x - 2, y - 1, x + 2, y + 1], fill=red)
    d.arc([8, b - 28, 30, b - 6], 195, 240, fill=(255, 255, 255), width=2)
    return crop(im)


def lace(d, p0, p1, n, col=(236, 200, 150)):
    for i in range(n):
        t0, t1 = i / n, (i + 0.6) / n
        stroke(d, [(p0[0] + (p1[0] - p0[0]) * t0, p0[1] + (p1[1] - p0[1]) * t0),
                   (p0[0] + (p1[0] - p0[0]) * t1, p0[1] + (p1[1] - p0[1]) * t1 - 2)], col, 2)


def mitt(kind="A"):
    im, d = canvas(170, 150)
    b = im.height - 1
    L, D, H = LEATHER, SS(LEATHER, -34), SS(LEATHER, 26)
    if kind == "A":                                   # standing on its heel, fingers up
        contact(im, 44, 124)
        # thumb
        stroke(d, [(62, b - 16), (36, b - 36), (30, b - 68), (32, b - 80)], L, 24)
        stroke(d, [(22, b - 74), (24, b - 46), (38, b - 27)], D, 3)
        # web: a leather frame with laces crossing
        poly(d, [(36, b - 90), (58, b - 100), (66, b - 50), (44, b - 58)], D)
        for k in range(4):
            y = b - 86 + k * 9
            stroke(d, [(37 + k * 2, y), (62 + k, y + 7)], (236, 200, 150), 2)
            stroke(d, [(61 + k, y - 4), (39 + k * 2, y + 10)], (236, 200, 150), 2)
        stroke(d, [(34, b - 90), (59, b - 102)], L, 7)
        # four fingers, fanned
        tips = [(66, b - 108), (85, b - 112), (104, b - 106), (119, b - 90)]
        roots = [(72, b - 40), (84, b - 40), (96, b - 40), (106, b - 34)]
        for i, (t, r_) in enumerate(zip(tips, roots)):
            stroke(d, [(t[0], t[1]), (r_[0], r_[1])], D, 21)
            stroke(d, [(t[0], t[1]), (r_[0], r_[1])], L, 18)
            stroke(d, [(t[0] - 4, t[1] + 1), (r_[0] - 5, r_[1] - 20)], H, 3)
        for p, q in zip(tips, tips[1:]):
            lace(d, (p[0] + 5, p[1] + 2), (q[0] - 5, q[1] + 2), 2)
        # palm and heel
        poly(d, [(42, b - 36), (60, b - 56), (108, b - 50), (124, b - 34), (116, b - 8), (96, b),
                 (68, b), (50, b - 10)], L)
        poly(d, [(96, b), (116, b - 8), (124, b - 34), (114, b - 28), (104, b - 8), (84, b)], D)
        poly(d, [(56, b - 56), (72, b - 68), (96, b - 66), (108, b - 48), (98, b - 28), (72, b - 24),
                 (56, b - 36)], D)                                             # pocket
        lace(d, (56, b - 16), (102, b - 16), 6)
        d.arc([54, b - 40, 108, b - 6], 20, 160, fill=D, width=2)
        x = ball()
        im.alpha_composite(x, (64, b - 67))
    else:                                             # lying on its back, ball in the cup
        contact(im, 24, 150)
        for tx, ty in ((126, b - 74), (142, b - 62), (150, b - 46), (150, b - 30)):
            stroke(d, [(92, b - 22), (tx, ty)], D, 20)
            stroke(d, [(92, b - 22), (tx, ty)], L, 17)
            stroke(d, [(108, (b - 26 + ty) // 2 - 2), (tx - 3, ty - 4)], H, 2)
        stroke(d, [(62, b - 18), (38, b - 40), (38, b - 66), (46, b - 76)], D, 24)     # thumb
        stroke(d, [(62, b - 18), (38, b - 40), (38, b - 66), (46, b - 76)], L, 21)
        poly(d, [(46, b - 80), (66, b - 72), (92, b - 76), (120, b - 74), (96, b - 30), (56, b - 30)], D)
        for k in range(5):
            stroke(d, [(52 + k * 11, b - 70), (66 + k * 8, b - 44)], (236, 200, 150), 2)
            stroke(d, [(66 + k * 11, b - 70), (52 + k * 9, b - 44)], (236, 200, 150), 2)
        stroke(d, [(46, b - 78), (66, b - 70), (92, b - 75), (122, b - 74)], L, 8)
        x = ball()
        im.alpha_composite(x, (64, b - 56))
        d = ImageDraw.Draw(im)
        poly(d, [(28, b - 34), (44, b - 40), (60, b - 27), (90, b - 24), (122, b - 40), (132, b - 30),
                 (118, b - 8), (94, b), (56, b), (36, b - 12)], L)
        stroke(d, [(44, b - 39), (60, b - 27), (90, b - 24), (122, b - 39)], H, 3)
        poly(d, [(94, b), (118, b - 8), (132, b - 30), (114, b - 16), (90, b - 6), (56, b - 6), (56, b)], D)
        lace(d, (50, b - 14), (100, b - 14), 6)
        d.rectangle([22, b - 30, 34, b - 12], fill=D)
        lace(d, (28, b - 28), (28, b - 12), 2)
    return crop(im)


# ================= homework =================
def homework(kind="A"):
    """Loose ruled sheets lying flat, a pencil across them and an eraser."""
    im, d = canvas(180, 60)
    b = im.height - 1
    contact(im, 4, 166)
    line = (160, 186, 226)
    for pts, col in (([(2, b - 15), (106, b - 18), (124, b - 2), (12, b)], (224, 228, 242)),
                     ([(52, b - 23), (164, b - 17), (150, b - 3), (30, b - 8)], (253, 251, 242))):
        poly(d, pts, col)
        a_, b_, c_, e_ = pts
        for k in (1, 2, 3):                                  # ruled lines, following the sheet
            t = k / 4
            p0 = (a_[0] + (e_[0] - a_[0]) * t + 5, a_[1] + (e_[1] - a_[1]) * t)
            p1 = (b_[0] + (c_[0] - b_[0]) * t - 5, b_[1] + (c_[1] - b_[1]) * t)
            d.line([p0, p1], fill=line)
        d.line([e_, c_], fill=(190, 182, 196))               # the near edge
    stroke(d, [(66, b - 7), (134, b - 12)], YELLOW, 6)
    d.line([68, b - 3, 134, b - 8], fill=SS(YELLOW, -44))
    poly(d, [(139, b - 14), (150, b - 11), (139, b - 8)], (226, 190, 150))
    poly(d, [(146, b - 12), (150, b - 11), (146, b - 10)], INK)
    d.rectangle([61, b - 9, 66, b - 3], fill=METAL)
    d.rectangle([54, b - 9, 61, b - 3], fill=(236, 150, 160))
    d.rounded_rectangle([152, b - 12, 172, b], 2, fill=(236, 150, 160))
    d.line([154, b - 11, 170, b - 11], fill=(250, 196, 200))
    return crop(im)


# ================= cassette player and headphones =================
def reel(d, x, y, r=7):
    ell(d, x - r, y - r, x + r, y + r, DARK)
    ell(d, x - 3, y - 3, x + 3, y + 3, WHITE)
    for dx, dy in ((0, -2), (2, 1), (-2, 1)):
        d.point([x + dx, y + dy], fill=DARK)


def pad(d, x, y):
    ell(d, x - 11, y - 14, x + 11, y + 14, (244, 146, 76))
    ell(d, x - 7, y - 10, x + 7, y + 10, (226, 122, 66))
    for i in range(-8, 9, 4):
        for j in range(-10, 11, 4):
            if (i * i) / 64 + (j * j) / 110 < 1:
                d.point([x + i + (j // 4 % 2) * 2, y + j], fill=(250, 176, 110))


def tipped_pad(d, x, y, turn):
    """A foam ear pad, turned `turn` degrees clockwise."""
    a_ = math.radians(turn)
    def P(u, v):
        return (x + u * math.cos(a_) - v * math.sin(a_), y + u * math.sin(a_) + v * math.cos(a_))
    for rx, ry, col in ((11, 14, (244, 146, 76)), (7, 10, (226, 122, 66))):
        poly(d, [P(rx * math.cos(t / 20 * math.pi), ry * math.sin(t / 20 * math.pi)) for t in range(40)], col)
    for u, v in ((-2, -6), (2, -2), (-3, 3), (1, 6), (3, 3)):
        d.point([round(c) for c in P(u, v)], fill=(250, 176, 110))


def leaning_headphones(d, cx, cy, turn=10):
    """Leaning on the player's front: one pad against its face, the other on the desk."""
    a_ = math.radians(turn)
    def P(u, v):
        return (cx + u * math.cos(a_) - v * math.sin(a_), cy + u * math.sin(a_) + v * math.cos(a_))
    band = [P(-25.5 * math.cos(k / 80 * math.pi), -2 - 31.5 * math.sin(k / 80 * math.pi)) for k in range(81)]
    band = [P(-25.5, 6)] + band + [P(25.5, 6)]
    stroke(d, band, METAL, 5)
    stroke(d, [(x, y + 2) for x, y in band], SS(METAL, -36), 2)
    for side in (-1, 1):
        stroke(d, [P(side * 25.5, -3), P(side * 25.5, 5)], DARK, 4)
        tipped_pad(d, *P(side * 26, 14), turn)


def cassette(kind="A"):
    im, d = canvas(206, 110)
    b = im.height - 1
    col = BLUE
    if kind == "A":                                   # on its long side, keys out of the end
        contact(im, 8, 92)
        for i, c in enumerate((RED, METAL, METAL, METAL)):       # keys, one held down
            h = 4 if i == 0 else 7
            d.rectangle([16 - h, b - 46 + i * 11, 18, b - 38 + i * 11], fill=c)
            d.line([16 - h, b - 46 + i * 11, 16 - h, b - 38 + i * 11], fill=SS(c, 40))
        d.rounded_rectangle([16, b - 54, 92, b], 6, fill=col)
        d.line([22, b - 53, 86, b - 53], fill=SS(col, 40))
        d.rounded_rectangle([17, b - 8, 91, b], 4, fill=SS(col, -34))
        d.rounded_rectangle([30, b - 49, 64, b - 10], 4, fill=METAL)          # the window, sideways
        d.rectangle([33, b - 46, 61, b - 13], fill=(226, 240, 248))
        d.rectangle([35, b - 44, 40, b - 15], fill=YELLOW)
        reel(d, 50, b - 38)
        reel(d, 50, b - 21)
        d.rectangle([49, b - 31, 51, b - 28], fill=DARK)
        d.rectangle([74, b - 49, 77, b - 10], fill=RED)
        d.rectangle([80, b - 49, 82, b - 22], fill=YELLOW)
        cable = [(92, b - 18), (98, b - 14), (97, b - 4), (106, b - 2)]
    else:                                             # lying flat, the old school recorder
        contact(im, 6, 108)
        poly(d, [(14, b - 58), (100, b - 58), (108, b - 28), (6, b - 28)], SS(col, 24))       # top
        poly(d, [(36, b - 55), (80, b - 55), (83, b - 39), (33, b - 39)], (226, 240, 248))
        reel(d, 47, b - 47, 6)
        reel(d, 70, b - 47, 6)
        d.rectangle([6, b - 28, 108, b], fill=col)
        d.rectangle([98, b - 27, 108, b], fill=SS(col, -32))
        for i, c in enumerate((RED, METAL, METAL, METAL, METAL)):
            d.rectangle([22 + i * 14, b - 34 + (2 if i == 1 else 0), 33 + i * 14, b - 26], fill=c)
            d.line([22 + i * 14, b - 26, 33 + i * 14, b - 26], fill=SS(c, -44))
        for x in range(14, 44, 4):
            d.rectangle([x, b - 20, x + 1, b - 6], fill=SS(col, -44))
        d.rectangle([54, b - 16, 90, b - 8], fill=METAL)
        cable = [(108, b - 16), (118, b - 4), (128, b - 3)]
        hx = 128
    if kind == "A":
        contact(im, 101, 125, alpha=60)
        drop(im, [(50, b - 36), (74, b - 42), (76, b - 10), (54, b - 8)], alpha=45)
        d = ImageDraw.Draw(im)
        for p, q in zip(cable, cable[1:]):
            stroke(d, [p, q], DARK, 2)
        leaning_headphones(d, 90, b - 33)
        return crop(im)
    for p, q in zip(cable, cable[1:]):
        stroke(d, [p, q], DARK, 2)
    # headphones leaning on their pads: a thin metal band over two orange foam pads
    d.arc([hx, b - 70, hx + 54, b + 6], 180, 360, fill=METAL, width=4)
    d.arc([hx + 4, b - 66, hx + 50, b + 2], 200, 340, fill=SS(METAL, -36), width=2)
    contact(im, hx - 6, hx + 66, alpha=50)
    d = ImageDraw.Draw(im)
    for x, y in ((hx + 3, b - 18), (hx + 53, b - 16)):
        stroke(d, [(x, y - 16), (x, y - 8)], DARK, 4)
        pad(d, x, y)
    stroke(d, [(hx + 3, b - 8), (hx, b - 2)], DARK, 2)
    return crop(im)


# The order a longer hub adds them in (DESK_GUIDE.md), and the pick shown in the mock-up.
MAKERS = {"bag": bag, "mitt": mitt, "homework": homework, "cassette": cassette, "dino": dino,
          "cars": cars, "comics": comics, "globe": globe, "lamp": lamp, "books": books, "clock": clock}


def faded(name, kind="A"):
    return fade(MAKERS[name](kind), PROP_FADE)


# ================= the sheet =================
def row(items):
    """CRT and character for scale, then the options left to right with a tag under each."""
    im = bare_desk(760)
    x = 190
    placed = []
    for tag, obj in items:
        placed.append((tag, obj, x))
        x += max(obj.width, len(tag) * 6) + 16
    assert x <= 776, ("row too wide", x, [t for t, _ in items])
    for tag, obj, px in placed:
        place(im, obj, px)
        label(im, px, 222, tag)
    put_crt(im, -50)
    put_hero(im, 166)
    return im.crop((0, 8, 760, 236))


def main():
    f = faded
    rows = [
        row([("LAMP A", f("lamp", "A")), ("LAMP B", f("lamp", "B")), ("LAMP C", f("lamp", "C")),
             ("CLOCK", f("clock", "A"))]),
        row([("GLOBE A", f("globe", "A")), ("GLOBE B", f("globe", "B")), ("BOOKS A", f("books", "A")),
             ("BOOKS B", f("books", "B"))]),
        row([("COMICS A", f("comics", "A")), ("COMICS B", f("comics", "B")), ("T. REX A", f("dino", "A"))]),
        row([("T. REX B", f("dino", "B")), ("TOY CARS", f("cars")), ("CLOCK B", f("clock", "B"))]),
        row([("BACKPACK A", f("bag", "A")), ("BACKPACK B", f("bag", "B")), ("MITT A", f("mitt", "A"))]),
        row([("MITT B", f("mitt", "B")), ("HOMEWORK", f("homework"))]),
        row([("CASSETTE A", f("cassette", "A")), ("CASSETTE B", f("cassette", "B"))]),
    ]
    half = len(rows) // 2 + 1
    stack_rows(rows[:half], "bg_props_options_1.png")
    stack_rows(rows[half:], "bg_props_options_2.png")


if __name__ == "__main__":
    main()
