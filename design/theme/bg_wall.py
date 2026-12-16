"""The wall (layer 3, scroll 0.06 to 0.12): warm cream paper, two windows of one size, one poster.

Run: python3 design/theme/bg_wall.py   (needs Pillow). Writes bg_wall_options.png.
The window is a hole: the outside layers are drawn behind it.
"""
import math, random
from PIL import Image, ImageDraw
from bg_common import (GROUND, CREAM, INK, SS, shade, fade, canvas, poly, ell, stroke, label,
                       stepped_text, put_hero, put_crt, bare_desk, stack_rows)
import bg_outside as O
from crt import text

WIN_W, WIN_H = 136, 128            # the glass
WIN_TOP = 24                       # screen row of the top of the glass
FRAME = (255, 251, 240)
FRAME_SH = (232, 214, 194)


def view(off):
    """What shows through a window whose left edge looks at column `off` of the outside strips."""
    far, near = O.far("A"), O.near("A")
    box = (off, WIN_TOP, off + WIN_W, WIN_TOP + WIN_H)
    v = far.crop(box)
    v.alpha_composite(near.crop(box))
    return v


def window(im, x, kind="A", off=66, outside=None, plant=True):
    """(x, WIN_TOP) is the top-left of the glass."""
    y, w, h = WIN_TOP, WIN_W, WIN_H
    d = ImageDraw.Draw(im)
    d.rectangle([x - 4, y - 2, x + w + 11, y + h + 10], fill=(244, 222, 194))        # shadow on the wall
    d.rectangle([x - 7, y - 7, x + w + 6, y + h + 6], fill=FRAME)
    d.rectangle([x - 1, y - 1, x + w, y + h], fill=FRAME_SH)
    im.paste(outside if outside is not None else view(off), (x, y))
    d = ImageDraw.Draw(im)
    d.line([x, y, x + w - 1, y], fill=(170, 206, 236))                               # the reveal's shadow
    d.line([x, y + 1, x + w - 1, y + 1], fill=(190, 220, 244))
    mid = x + w // 2
    if kind == "A":                                   # four panes, curtains tied back
        d.rectangle([mid - 3, y, mid + 2, y + h - 1], fill=FRAME)
        d.rectangle([x, y + 58, x + w - 1, y + 63], fill=FRAME)
        d.line([mid + 3, y, mid + 3, y + h - 1], fill=FRAME_SH)
        d.line([x, y + 64, x + w - 1, y + 64], fill=FRAME_SH)
    elif kind == "B":                                 # sash window with a striped roller blind
        d.rectangle([x, y + 66, x + w - 1, y + 73], fill=FRAME)
        d.line([x, y + 74, x + w - 1, y + 74], fill=FRAME_SH)
        d.rectangle([mid - 8, y + 68, mid + 8, y + 70], fill=FRAME_SH)
        d.rectangle([x, y, x + w - 1, y + 26], fill=(240, 180, 164))
        for sx in range(x + 8, x + w - 6, 20):
            d.rectangle([sx, y, sx + 8, y + 26], fill=(250, 214, 196))
        for i in range(8):                            # scalloped edge
            d.pieslice([x + i * 17, y + 20, x + i * 17 + 16, y + 34], 0, 180, fill=(240, 180, 164))
        d.line([mid, y + 34, mid, y + 46], fill=(200, 150, 130))
        d.ellipse([mid - 3, y + 45, mid + 3, y + 51], outline=(200, 150, 130))
    else:                                             # two tall panes, a plant on the sill
        d.rectangle([mid - 3, y, mid + 2, y + h - 1], fill=FRAME)
        d.line([mid + 3, y, mid + 3, y + h - 1], fill=FRAME_SH)
        for hx in (mid - 10, mid + 5):
            d.rectangle([hx, y + 66, hx + 4, y + 70], fill=(214, 184, 130))
    # sill
    d.rectangle([x - 13, y + h + 1, x + w + 12, y + h + 9], fill=FRAME)
    d.rectangle([x - 13, y + h + 7, x + w + 12, y + h + 9], fill=FRAME_SH)
    d.line([x - 10, y + h + 10, x + w + 14, y + h + 10], fill=(236, 210, 182))
    if kind == "A":
        curtain, fold = (236, 156, 140), (222, 134, 126)
        d.rectangle([x - 22, y - 14, x + w + 21, y - 11], fill=(196, 150, 112))      # rod
        for ex in (x - 24, x + w + 21):
            ell(d, ex - 1, y - 16, ex + 5, y - 9, (196, 150, 112))
        for side in (-1, 1):
            edge = x - 16 if side < 0 else x + w + 15
            P = lambda dx, yy: (edge - side * dx, yy)
            poly(d, [P(0, y - 11), P(34, y - 11), P(28, y + 24), P(12, y + 70), P(16, y + 82),
                     P(26, y + h + 4), P(-4, y + h + 4), P(-2, y + 82), P(0, y + 70)], curtain)
            for a_, b_ in (((10, y - 9), (4, y + 66)), ((22, y - 9), (8, y + 66)),
                           ((4, y + 84), (10, y + h + 2)), ((9, y + 84), (19, y + h + 2))):
                stroke(d, [P(*a_), P(*b_)], fold, 3)
            poly(d, [P(-3, y + 69), P(15, y + 71), P(15, y + 80), P(-3, y + 78)], (250, 206, 100))
    if kind == "C" and plant:
        px, py = x + 18, y + h + 1
        for dx, dy, r in ((-6, -26, 9), (6, -30, 10), (12, -18, 8), (-10, -16, 7), (1, -20, 10)):
            ell(d, px + 8 + dx - r, py + dy - r, px + 8 + dx + r, py + dy + r, (128, 176, 120))
        ell(d, px + 5, py - 36, px + 15, py - 28, (156, 198, 136))
        poly(d, [(px - 2, py - 15), (px + 19, py - 15), (px + 15, py), (px + 2, py)], (214, 134, 106))
        d.rectangle([px - 4, py - 18, px + 21, py - 14], fill=(226, 150, 120))


# ================= poster =================
def satellite():
    """Two blue solar wings, a gold body and a dish, tipped a little."""
    im, d = canvas(48, 30)
    for x0 in (1, 32):
        d.rectangle([x0, 11, x0 + 14, 21], fill=(214, 228, 246))
        d.rectangle([x0 + 1, 12, x0 + 13, 20], fill=(112, 176, 232))
        for x in (x0 + 5, x0 + 9):
            d.line([x, 12, x, 20], fill=(214, 228, 246))
        d.line([x0 + 1, 16, x0 + 13, 16], fill=(214, 228, 246))
    d.line([15, 16, 32, 16], fill=(214, 218, 232), width=2)
    d.rectangle([19, 9, 28, 23], fill=(246, 196, 84))
    d.rectangle([19, 9, 21, 23], fill=(255, 226, 140))
    d.rectangle([22, 13, 26, 17], fill=(120, 110, 150))
    d.chord([18, -1, 30, 11], 0, 180, fill=(246, 246, 252))
    d.line([24, 5, 24, 1], fill=(246, 246, 252))
    d.point([24, 0], fill=(236, 100, 96))
    d.line([23, 24, 23, 28], fill=(214, 218, 232))
    out = im.rotate(14, resample=Image.NEAREST, expand=True)
    return out.crop(out.getbbox())



def poster(kind="A"):
    """An even white border, a thin shadow and a strip of tape over each corner."""
    w, h = 62, 82
    im, d = canvas(w + 10, h + 10)
    x, y = 5, 5
    d.rectangle([x + 2, y + 2, x + w + 1, y + h + 1], fill=(236, 208, 180))
    d.rectangle([x, y, x + w - 1, y + h - 1], fill=(253, 250, 240))
    a = (x + 4, y + 4, x + w - 5, y + h - 5)
    cx = x + w // 2
    border = im.copy()                                # the art is trimmed to the white border
    if kind == "A":                                   # space
        d.rectangle(a, fill=(88, 90, 148))
        rnd = random.Random(5)
        for _ in range(26):
            d.point([rnd.randint(a[0] + 1, a[2] - 1), rnd.randint(a[1] + 1, a[3] - 14)], fill=(250, 244, 214))
        ell(d, a[0] - 16, y + 10, a[0] + 14, y + 40, (250, 206, 92))
        for r in (24, 40):
            d.arc([a[0] - r, y + 25 - r, a[0] + r, y + 25 + r], 290, 70, fill=(130, 134, 190))
        ell(d, x + 22, y + 13, x + 30, y + 21, (232, 130, 100))
        ell(d, x + 33, y + 29, x + 43, y + 39, (110, 180, 226))
        ell(d, x + 42, y + 10, x + 52, y + 20, (232, 190, 140))
        d.arc([x + 37, y + 12, x + 57, y + 19], 340, 200, fill=(250, 236, 200))
        sat = satellite()
        im.alpha_composite(sat, (cx - sat.width // 2 - 1, y + 36))
        d = ImageDraw.Draw(im)
        text(d, cx - 20, a[3] - 9, "SPACE!?", (253, 250, 240))
    elif kind == "B":                                 # a long-neck dinosaur
        d.rectangle(a, fill=(250, 208, 130))
        ell(d, x + 38, y + 16, x + 52, y + 30, (252, 236, 170))
        poly(d, [(a[0], y + 56), (x + 18, y + 40), (x + 34, y + 58), (x + 48, y + 46), (a[2], y + 60),
                 (a[2], a[3]), (a[0], a[3])], (206, 134, 100))
        d.rectangle([a[0], y + 62, a[2], a[3]], fill=(128, 170, 112))
        g = (96, 140, 116)
        ell(d, x + 16, y + 46, x + 42, y + 62, g)
        stroke(d, [(x + 36, y + 52), (x + 43, y + 36), (x + 44, y + 27)], g, 7)
        ell(d, x + 40, y + 22, x + 52, y + 29, g)
        stroke(d, [(x + 18, y + 54), (x + 10, y + 56), (x + 7, y + 62)], g, 4)
        for lx in (20, 26, 34):
            d.rectangle([x + lx, y + 58, x + lx + 3, y + 67], fill=g)
        d.point([x + 48, y + 24], fill=(253, 250, 240))
        d.rectangle([a[0], a[3] - 12, a[2], a[3]], fill=(253, 250, 240))
        text(d, cx - 11, a[3] - 9, "DINO", (150, 84, 70))
    else:                                             # a rocket
        d.rectangle(a, fill=(142, 196, 232))
        for dx, dy, r in ((-18, 62, 11), (-4, 66, 13), (14, 63, 11), (24, 68, 9)):
            ell(d, cx + dx - r, y + dy - r, cx + dx + r, y + dy + r, (240, 244, 252))
        d.rectangle([a[0], y + 66, a[2], a[3]], fill=(240, 244, 252))
        poly(d, [(cx - 6, y + 40), (cx, y + 60), (cx + 6, y + 40)], (250, 180, 70))
        d.rounded_rectangle([cx - 7, y + 17, cx + 7, y + 42], 5, fill=(253, 250, 240))
        poly(d, [(cx - 7, y + 22), (cx, y + 9), (cx + 7, y + 22)], (222, 98, 90))
        ell(d, cx - 4, y + 24, cx + 3, y + 31, (110, 160, 216))
        for k in (-1, 1):
            poly(d, [(cx + k * 7, y + 30), (cx + k * 14, y + 45), (cx + k * 7, y + 41)], (222, 98, 90))
        d.rectangle([a[0], a[3] - 12, a[2], a[3]], fill=(222, 98, 90))
        text(d, cx - 23, a[3] - 9, "LIFT OFF", (253, 250, 240))
    art = im.crop((a[0], a[1], a[2] + 1, a[3] + 1))
    im.paste(border)
    im.paste(art, (a[0], a[1]))
    d = ImageDraw.Draw(im)
    for tx, ty, k in ((x, y, 1), (x + w - 1, y, -1), (x, y + h - 1, -1), (x + w - 1, y + h - 1, 1)):
        stroke(d, [(tx - 4, ty + 4 * k), (tx + 4, ty - 4 * k)], (240, 224, 160), 5)
    return im


# ================= paper =================
def paper(im, kind="plain", x0=0, x1=None):
    """Wallpaper, very quiet. Drawn over a plain cream wall."""
    d = ImageDraw.Draw(im)
    x1 = im.width if x1 is None else x1
    if kind == "stripes":
        for x in range(x0, x1, 24):
            d.rectangle([x, 0, x + 10, GROUND - 1], fill=(255, 241, 214))
    elif kind == "stars":
        for j, y in enumerate(range(12, GROUND - 6, 22)):
            for x in range(x0 + 8 + (j % 2) * 16, x1, 32):
                d.line([x - 2, y, x + 2, y], fill=(252, 226, 182))
                d.line([x, y - 2, x, y + 2], fill=(252, 226, 182))


def wall_row(win, post, pat, tag):
    im = bare_desk(560)
    paper(im, pat)
    window(im, 140, win, 66)
    window(im, 396, win, 196)
    im.alpha_composite(poster(post), (303, 44))
    label(im, 150, 222, tag)
    put_crt(im, -96)
    put_hero(im, 112)
    return im.crop((0, 4, 560, 236))


def main():
    stack_rows([wall_row("A", "A", "plain", "WINDOW A curtains    POSTER A    PLAIN"),
                wall_row("B", "B", "stripes", "WINDOW B blind    POSTER B    STRIPES"),
                wall_row("C", "C", "stars", "WINDOW C plant    POSTER C    STARS")],
               "bg_wall_options.png")


if __name__ == "__main__":
    main()
