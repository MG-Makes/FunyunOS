"""Outside the windows: near (layer 4, scroll 0.03) is trees and rooftops, far (layer 5, 0.01)
is sky, clouds, a kite and a plane. Soft shades, faded toward the sky, nothing repeats.

Run: python3 design/theme/bg_outside.py   (needs Pillow)
Writes bg_outside_near_options.png and bg_outside_far_options.png.
"""
import math, random
from PIL import Image, ImageDraw
from bg_common import (GROUND, SS, fade, canvas, poly, ell, stroke, label, put_hero, put_crt,
                       bare_desk, stack_rows, NEAR_FADE, NEAR_TO, FAR_FADE, FAR_TO, CREAM)

# the strips are drawn in screen rows: y is the same as on the 320x240 screen
STRIP_W = 520
ROOF = (214, 112, 96)
LEAF = [(112, 176, 116), (138, 192, 118), (96, 160, 128)]
TRUNK = (150, 112, 96)


def round_tree(d, x, top, w, col, base):
    d.rectangle([x + w // 2 - 3, top + w // 2, x + w // 2 + 3, base], fill=TRUNK)
    for dx, dy, k in ((0, .18, .62), (.36, .2, .64), (.14, 0, .72), (.18, .34, .66)):
        ell(d, x + dx * w, top + dy * w, x + (dx + k) * w, top + (dy + k) * w, col)
    ell(d, x + .2 * w, top + .06 * w, x + .52 * w, top + .32 * w, SS(col, 22))
    d.chord([x + .24 * w, top + .5 * w, x + .84 * w, top + .98 * w], 0, 180, fill=SS(col, -22))


def pine(d, x, top, w, col, base):
    d.rectangle([x + w // 2 - 2, base - 16, x + w // 2 + 2, base], fill=TRUNK)
    h = base - 10 - top
    for i in range(3):
        y0 = top + i * h * .24
        half = w * (.28 + i * .11)
        poly(d, [(x + w / 2, y0), (x + w / 2 + half, y0 + h * .5), (x + w / 2 - half, y0 + h * .5)], col)
        poly(d, [(x + w / 2, y0), (x + w / 2 + half, y0 + h * .5), (x + w / 2 + 2, y0 + h * .5)], SS(col, -20))


def house(d, x, top, w, wall, base, roof=ROOF, chimney=True, gable=False):
    d.rectangle([x, top, x + w, base], fill=wall)
    d.rectangle([x + w - 7, top, x + w, base], fill=SS(wall, -20))
    if chimney:
        d.rectangle([x + w - 20, top - 20, x + w - 11, top], fill=(186, 112, 100))
        d.rectangle([x + w - 22, top - 23, x + w - 9, top - 20], fill=(160, 100, 96))
    if gable:                                                   # the end wall faces us
        poly(d, [(x - 5, top + 2), (x + w / 2, top - 24), (x + w + 5, top + 2)], roof)
        poly(d, [(x + 2, top + 1), (x + w / 2, top - 18), (x + w - 2, top + 1)], wall)
        ell(d, x + w / 2 - 4, top - 10, x + w / 2 + 4, top - 2, (148, 188, 224))
    else:                                                       # the long roof faces us
        poly(d, [(x - 5, top + 2), (x + 9, top - 18), (x + w - 9, top - 18), (x + w + 5, top + 2)], roof)
        d.line([x + 9, top - 18, x + w - 9, top - 18], fill=SS(roof, 34))
        for k in (-12, -6, 0):
            d.line([x + 2 - k // 3, top + k, x + w - 2 + k // 3, top + k], fill=SS(roof, -18))
    n = 2 if w > 46 else 1
    for i in range(n):
        wx = x + 8 + i * (w - 28)
        d.rectangle([wx, top + 10, wx + 11, top + 23], fill=(148, 188, 224))
        d.rectangle([wx + 5, top + 10, wx + 6, top + 23], fill=SS(wall, 16))
        d.rectangle([wx - 1, top + 24, wx + 12, top + 25], fill=SS(wall, -30))


def near(kind="A"):
    """A: a street of houses with trees between. B: mostly treetops with a few roofs.
    C: rooftops close together, one steeple-like water tower."""
    im, d = canvas(STRIP_W, GROUND)
    base = GROUND
    walls = [(250, 214, 170), (248, 236, 204), (206, 222, 246), (246, 198, 190), (208, 232, 208)]
    # a far row of treetops, paler, so the near things have something behind them
    rnd = random.Random(3)
    x = -20
    while x < STRIP_W:
        r = rnd.randint(16, 30)
        ell(d, x, 138 - r // 2 + rnd.randint(-6, 6), x + r * 2, 190, (164, 206, 176))
        x += rnd.randint(18, 34)
    d.rectangle([0, 156, STRIP_W, base], fill=(164, 206, 176))
    if kind == "A":
        round_tree(d, -10, 98, 52, LEAF[0], base)
        house(d, 34, 134, 64, walls[0], base)
        pine(d, 100, 90, 40, LEAF[2], base)
        round_tree(d, 134, 112, 46, LEAF[1], base)
        house(d, 182, 142, 42, walls[2], base, roof=(128, 140, 186), gable=True, chimney=False)
        round_tree(d, 226, 82, 68, LEAF[0], base)
        house(d, 298, 130, 74, walls[1], base)
        round_tree(d, 368, 120, 40, LEAF[1], base)
        pine(d, 406, 102, 34, LEAF[2], base)
        house(d, 444, 138, 48, walls[3], base, gable=True)
        round_tree(d, 486, 104, 50, LEAF[0], base)
    elif kind == "B":
        house(d, 56, 128, 56, walls[1], base)
        house(d, 262, 136, 46, walls[3], base, gable=True)
        house(d, 420, 126, 66, walls[2], base, roof=(128, 140, 186))
        for i, (x, top, w, c) in enumerate(((-14, 112, 66, 0), (100, 92, 74, 1), (158, 122, 50, 2),
                                            (198, 100, 66, 0), (310, 88, 80, 0), (378, 134, 44, 1),
                                            (482, 108, 56, 2))):
            round_tree(d, x, top, w, LEAF[c], base)
        for x, top in ((40, 120), (234, 116), (286, 108)):
            pine(d, x, top, 30, LEAF[2], base)
    else:
        # water tower behind the roofs
        for x in (296, 326):
            d.line([x, 96, x + (8 if x < 310 else -8), 170], fill=(150, 150, 176), width=3)
        d.line([300, 124, 324, 146], fill=(150, 150, 176))
        d.rounded_rectangle([288, 70, 336, 100], 6, fill=(178, 184, 208))
        poly(d, [(286, 72), (312, 58), (338, 72)], (150, 150, 176))
        round_tree(d, -8, 108, 48, LEAF[0], base)
        for i, (x, top, w) in enumerate(((28, 140, 58), (80, 122, 50), (138, 146, 66), (196, 128, 48),
                                         (240, 150, 56), (332, 136, 62), (388, 120, 46), (440, 144, 60))):
            house(d, x, top, w, walls[i % 5], base, roof=ROOF if i % 3 else (128, 140, 186),
                  gable=i % 2 == 1, chimney=i % 3 != 2)
        round_tree(d, 486, 112, 46, LEAF[1], base)
    return fade(im, NEAR_FADE, NEAR_TO)


# ================= far =================
def cloud(d, x, y, w):
    """Flat bottom, lumpy top, a soft blue underside."""
    h = w * .34
    base = y + h
    for dx, k in ((.0, .34), (.2, .56), (.46, .46), (.66, .34)):
        r = w * k / 2
        ell(d, x + dx * w, base - 2 * r * .92, x + dx * w + 2 * r, base + r * .1, (255, 255, 255))
    d.rectangle([x + w * .1, base - w * .1, x + w * .9, base], fill=(255, 255, 255))
    d.rectangle([x + 2, base + 1, x + w * 1.0 - 2, y + h * 2], fill=(0, 0, 0, 0))   # keep it flat
    d.rectangle([x + w * .08, base - 3, x + w * .92, base], fill=(218, 236, 252))


def kite(d, x, y, kind="A", end=(0, 0)):
    a, b_ = ((232, 100, 108), (250, 206, 90)) if kind == "A" else ((150, 120, 200), (110, 188, 150))
    top, right, bot, left = (x, y - 16), (x + 12, y - 2), (x, y + 17), (x - 12, y - 2)
    mid = (x, y - 2)
    poly(d, [top, right, mid], a)
    poly(d, [right, bot, mid], b_)
    poly(d, [bot, left, mid], a)
    poly(d, [left, top, mid], b_)
    d.line([top, bot], fill=(255, 250, 240))
    d.line([left, right], fill=(255, 250, 240))
    # the string, sagging, toward someone out of sight
    ex, ey = end
    pts = []
    for i in range(21):
        t = i / 20
        pts.append((x + (ex - x) * t, y - 2 + (ey - y + 2) * t + math.sin(math.pi * t) * 14))
    d.line(pts, fill=(255, 255, 255), width=1)
    # tail with bows
    tail = [(x, y + 17), (x + 9, y + 27), (x + 5, y + 37), (x + 16, y + 45), (x + 14, y + 55)]
    d.line(tail, fill=(255, 255, 255), width=1)
    for i, (tx, ty) in enumerate(tail[1:]):
        c = b_ if i % 2 else a
        poly(d, [(tx - 5, ty - 3), (tx, ty), (tx - 5, ty + 3)], c)
        poly(d, [(tx + 5, ty - 3), (tx, ty), (tx + 5, ty + 3)], c)


def plane(d, x, y, kind="A"):
    if kind == "A":                                   # little propeller plane, facing right
        red = (226, 104, 96)
        d.rounded_rectangle([x, y, x + 34, y + 9], 4, fill=(252, 248, 240))
        poly(d, [(x + 2, y + 2), (x - 3, y - 8), (x + 5, y - 8), (x + 11, y + 1)], red)
        d.line([x + 2, y + 5, x + 32, y + 5], fill=red)
        poly(d, [(x + 12, y + 5), (x + 24, y + 5), (x + 16, y + 15), (x + 9, y + 15)], red)
        poly(d, [(x + 16, y), (x + 23, y), (x + 17, y - 6), (x + 13, y - 6)], SS(red, -30))
        d.rectangle([x + 24, y + 1, x + 28, y + 3], fill=(120, 170, 214))
        d.line([x + 36, y - 3, x + 36, y + 12], fill=(150, 160, 190))
        for i in range(6):                            # a dotted trail behind
            d.line([x - 14 - i * 10, y + 5, x - 9 - i * 10, y + 5], fill=(255, 255, 255))
    else:                                             # jet high up with two long trails
        poly(d, [(x + 22, y), (x + 34, y + 3), (x + 22, y + 5)], (248, 248, 252))
        d.rectangle([x + 4, y + 1, x + 23, y + 4], fill=(248, 248, 252))
        poly(d, [(x + 12, y + 3), (x + 19, y + 3), (x + 9, y + 11), (x + 6, y + 11)], (196, 206, 228))
        poly(d, [(x + 5, y + 2), (x + 10, y + 2), (x + 3, y - 5), (x + 1, y - 5)], (196, 206, 228))
        for i in range(x + 2, x - 76, -1):
            t = (x + 2 - i) / 78
            col = (255, 255, 255, int(255 * (1 - t * t)))
            d.point([i, y + 1 + round(t * 3)], fill=col)
            d.point([i, y + 4 + round(t * 6)], fill=col)


def sky(w=STRIP_W):
    im = Image.new("RGBA", (w, GROUND))
    d = ImageDraw.Draw(im)
    bands = [(122, 196, 248), (138, 207, 249), (156, 218, 251), (176, 228, 252), (198, 237, 253), (218, 244, 255)]
    for i, col in enumerate(bands):
        d.rectangle([0, i * 30, w, i * 30 + 30], fill=col)
    d.rectangle([0, 180, w, GROUND], fill=bands[-1])
    return im


def far(kind="A"):
    """A: round puffy clouds, red and yellow kite, propeller plane.
    B: fewer, bigger clouds, purple kite, a jet with trails. C: many small clouds, no sun."""
    im = Image.new("RGBA", (STRIP_W, GROUND))
    d = ImageDraw.Draw(im)
    if kind != "C":
        ell(d, 296, 30, 328, 62, (255, 240, 170))
        ell(d, 301, 35, 323, 57, (255, 232, 130))
    spots = {"A": [(6, 40, 60), (112, 88, 44), (190, 26, 60), (268, 80, 52), (350, 44, 56), (452, 92, 46)],
             "B": [(14, 62, 100), (200, 80, 74), (360, 52, 80)],
             "C": [(10, 36, 38), (70, 82, 30), (132, 48, 46), (206, 100, 34), (262, 38, 30), (330, 70, 42),
                   (404, 34, 36), (460, 86, 40)]}[kind]
    for x, y, w in spots:
        cloud(d, x, y, w)
    if kind == "B":
        kite(d, 150, 56, "B", (96, 170))
        plane(d, 244, 40, "B")
    else:
        kite(d, 162, 60, "A", (110, 170))
        plane(d, 250, 44, "A")
    # hills right at the horizon
    for x, r, col in ((-40, 110, (176, 214, 222)), (130, 90, (188, 222, 226)), (270, 130, (176, 214, 222)),
                      (430, 100, (188, 222, 226))):
        d.pieslice([x, 112, x + r * 2, 112 + r * 2], 180, 360, fill=col)
    out = sky()
    out.alpha_composite(fade(im, FAR_FADE, FAR_TO))
    return out


# ================= the sheets =================
def holes(im, near_strip, far_strip, xs, offs):
    """Two bare openings in the wall showing the outside, for judging these two layers."""
    d = ImageDraw.Draw(im)
    for x, off in zip(xs, offs):
        y0, y1, w = 26, 162, 156
        d.rectangle([x - 6, y0 - 6, x + w + 6, y1 + 6], fill=(255, 252, 244))
        view = far_strip.crop((off, y0, off + w, y1))
        view.alpha_composite(near_strip.crop((off, y0, off + w, y1)))
        im.paste(view, (x, y0))


def window_row(n, f, tag):
    im = bare_desk(520)
    holes(im, n, f, (150, 340), (66, 196))
    put_crt(im, -96)
    put_hero(im, 118)
    label(im, 150, 222, tag)
    return im.crop((0, 12, 520, 236))


def strip_row(layer, tag):
    im = Image.new("RGBA", (STRIP_W, 168), CREAM)
    base = sky()
    base.alpha_composite(layer)
    im.paste(base.crop((0, 10, STRIP_W, 162)), (0, 0))
    label(im, 6, 156, tag, (92, 74, 96))
    return im


def main():
    f = far("A")
    stack_rows([window_row(near(k), f, t) for k, t in
                (("A", "NEAR A  street"), ("B", "NEAR B  mostly trees"), ("C", "NEAR C  rooftops"))]
               + [strip_row(near(k), "NEAR %s  the whole strip" % k) for k in "ABC"],
               "bg_outside_near_options.png")
    blank = Image.new("RGBA", (STRIP_W, GROUND))
    n = near("A")
    stack_rows([window_row(n, far(k), t) for k, t in
                (("A", "FAR A  puffy clouds, prop plane"), ("B", "FAR B  big clouds, jet, purple kite"),
                 ("C", "FAR C  small clouds, no sun"))]
               + [strip_row(far(k), "FAR %s  the whole strip" % k) for k in "ABC"],
               "bg_outside_far_options.png")


if __name__ == "__main__":
    main()
