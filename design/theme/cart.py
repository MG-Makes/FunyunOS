"""Cartridge doors and the open slotted-wood holder, three shell options.

Half-size pixels, like crt.py. Run: python3 design/theme/cart.py   (needs Pillow)
Writes cart_options.png: each option is one holder with three cartridges, the middle one open,
the character standing in front of it.
The console on top of each cartridge is a plain placeholder here; the game draws its real console.
"""
import os
from PIL import Image, ImageDraw
from crt import (HERE, ROOT, GROUND, W, H, OUT, text, shade, desk, PAPER, hexc)

DOOR_GLOW = hexc(0xFFD27A)
WOOD, WOOD_HI, WOOD_LO = (206, 150, 96), (236, 184, 124), (168, 112, 70)
BACKC = (176, 124, 80)
BASE, DIVIDER, BACK = 8, 27, 42       # board thickness, divider height (~1/3), back panel height

# three consoles, sizes from desk_layout.py, halved
CARTS = [("GB", 46, 76, (150, 190, 120), (255, 246, 214), "corner"),
         ("SFC", 52, 90, (170, 170, 180), (236, 120, 110), "none"),
         ("MD", 48, 78, (60, 60, 80), (255, 214, 100), "side")]
GAP = 34


def tw(s):
    return len(s) * 6 - 1


def placeholder_console(d, cx, bottom):
    d.rectangle([cx - 11, bottom - 14, cx + 11, bottom - 1], fill=(120, 120, 150), outline=OUT)
    d.rectangle([cx - 7, bottom - 11, cx + 7, bottom - 5], fill=(60, 74, 92))


def shell(d, style, x0, top, w, h, col, notch):
    """The cartridge body. Returns the label box."""
    x1, bot = x0 + w, top + h
    lit, dark = shade(col, 40), shade(col, -40)
    if style == "A":      # flat slab, grip ridges along the top, cut corner
        pts = [(x0, top), (x1, top), (x1, bot), (x0, bot)]
        if notch == "corner":
            pts = [(x0, top), (x1 - 8, top), (x1, top + 8), (x1, bot), (x0, bot)]
        d.polygon(pts, fill=col, outline=OUT)
        d.line([(x0 + 1, top + 1), (x1 - 9 if notch == "corner" else x1 - 1, top + 1)], fill=lit)
        for k in range(3):
            d.line([(x0 + 6, top + 5 + k * 3), (x1 - 10, top + 5 + k * 3)], fill=dark)
        lab = (x0 + 5, top + 16, x1 - 5, top + 16 + int(h * 0.45))
    elif style == "B":    # rounded top shoulders, a wide grip dip, label in a recess
        d.rounded_rectangle([x0, top, x1, bot], 8, fill=col, outline=OUT)
        d.rectangle([x0, bot - 8, x1, bot], fill=col, outline=OUT)
        d.line([(x0 + 1, bot - 8), (x1 - 1, bot - 8)], fill=col)
        d.line([(x0 + 8, top + 1), (x1 - 8, top + 1)], fill=lit)
        d.arc([x0 + 10, top - 6, x1 - 10, top + 8], 20, 160, fill=dark)
        if notch == "side":
            d.rectangle([x0 - 1, top + 30, x0 + 3, top + 40], fill=dark, outline=OUT)
        lab = (x0 + 5, top + 12, x1 - 5, top + 12 + int(h * 0.48))
        d.rectangle([lab[0] - 2, lab[1] - 2, lab[2] + 2, lab[3] + 2], fill=dark)
    else:                 # C: a step: narrower top part, wider bottom, like a two-part shell
        st = top + int(h * 0.28)
        d.rectangle([x0 + 5, top, x1 - 5, st], fill=col, outline=OUT)
        d.rectangle([x0, st, x1, bot], fill=col, outline=OUT)
        d.line([(x0 + 6, top + 1), (x1 - 6, top + 1)], fill=lit)
        d.line([(x0 + 1, st + 1), (x1 - 1, st + 1)], fill=lit)
        for k in range(4):
            d.line([(x0 + 10 + k * 4, top + 4), (x0 + 10 + k * 4, st - 4)], fill=dark)
        if notch == "corner":
            d.polygon([(x1 - 5, top), (x1 - 12, top), (x1 - 5, top + 7)], fill=(255, 238, 208), outline=OUT)
        lab = (x0 + 5, st + 6, x1 - 5, st + 6 + int(h * 0.38))
    return lab


def label(d, lab, name, lcol):
    d.rectangle(lab, fill=lcol, outline=OUT)
    d.line([(lab[0] + 1, lab[1] + 1), (lab[2] - 1, lab[1] + 1)], fill=shade(lcol, 30))
    # a simple stripe pattern and the name
    d.rectangle([lab[0] + 2, lab[3] - 7, lab[2] - 2, lab[3] - 5], fill=shade(lcol, -50))
    cx = (lab[0] + lab[2]) // 2
    text(d, cx - tw(name) // 2, lab[1] + 5, name, (40, 30, 50) if sum(lcol) > 380 else PAPER)


def shell2(d, style, x0, top, w, h, col, lcol, name):
    x1, bot = x0 + w, top + h
    lit, dark = shade(col, 36), shade(col, -36)
    ink = (40, 30, 50) if sum(lcol) > 380 else PAPER
    if style == "D":   # like the photo: a chunky end with bevelled top corners, wide label band
        d.polygon([(x0, top + 6), (x0 + 6, top), (x1 - 6, top), (x1, top + 6), (x1, bot), (x0, bot)],
                  fill=col, outline=OUT)
        d.line([(x0 + 6, top + 1), (x1 - 6, top + 1)], fill=lit)
        d.line([(x1 - 1, top + 7), (x1 - 1, bot - 1)], fill=dark)
        ly = top + h // 4
        d.rectangle([x0 + 3, ly, x1 - 3, ly + 22], fill=lcol, outline=OUT)
        d.line([(x0 + 4, ly + 1), (x1 - 4, ly + 1)], fill=shade(lcol, 30))
        text(d, (x0 + x1) // 2 - tw(name) // 2, ly + 8, name, ink)
        for k in range(4):   # grip grooves below
            d.line([(x0 + 8, bot - 26 + k * 5), (x1 - 8, bot - 26 + k * 5)], fill=dark)
    elif style == "E":  # big sticker with a picture window, small arrow at the bottom
        d.rounded_rectangle([x0, top, x1, bot], 4, fill=col, outline=OUT)
        d.line([(x0 + 4, top + 1), (x1 - 4, top + 1)], fill=lit)
        lab = (x0 + 4, top + 8, x1 - 4, top + 8 + int(h * 0.6))
        d.rectangle(lab, fill=lcol, outline=OUT)
        d.rectangle([lab[0] + 3, lab[1] + 12, lab[2] - 3, lab[3] - 4], fill=shade(lcol, -45))
        d.ellipse([lab[0] + 8, lab[1] + 16, lab[0] + 16, lab[1] + 24], fill=shade(lcol, 40))
        text(d, (x0 + x1) // 2 - tw(name) // 2, lab[1] + 3, name, ink)
        cx = (x0 + x1) // 2
        d.polygon([(cx - 4, bot - 10), (cx + 4, bot - 10), (cx, bot - 5)], fill=dark)
    else:               # F: a handle ridge on top, side grips, label in the middle
        d.rectangle([x0, top + 8, x1, bot], fill=col, outline=OUT)
        d.rectangle([x0 + 8, top, x1 - 8, top + 8], fill=dark, outline=OUT)
        d.line([(x0 + 1, top + 9), (x1 - 1, top + 9)], fill=lit)
        for k in range(5):
            d.line([(x0 + 2, top + 20 + k * 4), (x0 + 5, top + 20 + k * 4)], fill=dark)
            d.line([(x1 - 5, top + 20 + k * 4), (x1 - 2, top + 20 + k * 4)], fill=dark)
        lab = (x0 + 9, top + 18, x1 - 9, top + 18 + int(h * 0.42))
        d.rectangle(lab, fill=lcol, outline=OUT)
        d.line([(lab[0] + 1, lab[1] + 1), (lab[2] - 1, lab[1] + 1)], fill=shade(lcol, 30))
        text(d, (x0 + x1) // 2 - tw(name) // 2, lab[1] + 5, name, ink)


def cart(d, style, x0, bottom, c, open_=False):
    name, w, h, col, lcol, notch = c
    top = bottom - h
    if open_:
        # inside: warm light, the swung-open front stands to the left, seen edge-on in perspective
        d.rectangle([x0, top, x0 + w, bottom], fill=shade(col, -60), outline=OUT)
        d.rectangle([x0 + 4, top + 4, x0 + w - 4, bottom - 1], fill=DOOR_GLOW)
        d.rectangle([x0 + 4, top + 4, x0 + w - 4, top + 7], fill=shade(DOOR_GLOW, -30))
        fx = x0 - 16
        d.polygon([(x0, top), (fx, top + 6), (fx, bottom - 4), (x0, bottom)], fill=shade(col, -25), outline=OUT)
        d.rectangle([fx + 3, top + 18, x0 - 3, top + 34], fill=lcol, outline=OUT)
        # light spills on the desk in front
        d.polygon([(x0 + 4, bottom), (x0 + w - 4, bottom), (x0 + w + 6, bottom + 6), (x0 - 2, bottom + 6)],
                  fill=shade(DOOR_GLOW, -10))
    else:
        shell2(d, style, x0, top, w, h, col, lcol, name)
    placeholder_console(d, x0 + w // 2, top)


def cubbies(d, x0, x1, walls, wall_h, back_h):
    """The rack behind the cartridges: back panel and the floor of each cubby (no top board)."""
    bot = GROUND - BASE
    d.rectangle([x0, bot - back_h, x1, bot], fill=BACKC, outline=OUT)
    d.line([(x0 + 1, bot - back_h + 1), (x1 - 1, bot - back_h + 1)], fill=WOOD_HI)
    for yy in range(12, back_h, 14):     # plank seams on the back
        d.line([(x0 + 1, bot - yy), (x1 - 1, bot - yy)], fill=shade(BACKC, -22))
    # shadow under the walls on the back panel
    for g in walls:
        d.rectangle([g + 3, bot - wall_h, g + 5, bot - 1], fill=shade(BACKC, -34))


def fronts(d, x0, x1, walls, wall_h):
    """Floor board and the full-depth walls between cubbies, drawn over the cartridges."""
    bot = GROUND - BASE
    d.rectangle([x0, bot, x1, GROUND - 1], fill=WOOD, outline=OUT)
    d.line([(x0 + 1, bot + 1), (x1 - 1, bot + 1)], fill=WOOD_HI)
    for g in walls:
        d.rectangle([g - 3, bot - wall_h, g + 3, bot], fill=WOOD, outline=OUT)
        d.line([(g - 2, bot - wall_h + 1), (g + 2, bot - wall_h + 1)], fill=WOOD_HI)
        d.line([(g - 2, bot - wall_h + 2), (g - 2, bot - 1)], fill=WOOD_HI)
        d.line([(g + 2, bot - wall_h + 2), (g + 2, bot - 1)], fill=WOOD_LO)


def frame(style, lbl, wall_frac=1.08, back_extra=0):
    im = Image.new("RGBA", (W, H))
    d = ImageDraw.Draw(im)
    desk(d)
    x = 70
    xs = []
    for c in CARTS:
        xs.append(x)
        x += c[1] + GAP
    hx0, hx1 = 58, x - GAP + 12
    walls = [hx0 + 3] + [xs[i] + CARTS[i][1] + GAP // 2 for i in range(len(CARTS) - 1)] + [hx1 - 3]
    tallest = max(c[2] for c in CARTS)
    wall_h = int(tallest * wall_frac)
    cubbies(d, hx0, hx1, walls, wall_h, wall_h + back_extra)
    for i, c in enumerate(CARTS):
        cart(d, style, xs[i], GROUND - BASE, c, open_=(i == 1))
    fronts(d, hx0, hx1, walls, wall_h)
    import anim as a
    im.alpha_composite(a.standing(), (xs[1] + CARTS[1][1] // 2 - a.CX, GROUND - a.G - 1))
    text(d, 4, H - 10, lbl, PAPER)
    return im.resize((W * 2, H * 2), Image.NEAREST)


# Plain tall rectangles, three times as tall as wide, each with its own top cutout, size, colour and texture.
SLIM = [  # width, colour, cutout, texture
    (30, (150, 190, 120), "triR", "lines"),
    (34, (170, 170, 186), "sqL", "grab"),
    (30, (60, 60, 84), "qcR", "lines"),
    (38, (226, 98, 84), "triL", "grab"),
    (31, (240, 222, 176), "sqR", "lines"),
    (33, (90, 140, 210), "none", "grab"),
]


def slim(d, x0, bot, w, col, cut, tex, bg=BACKC, tex_end=None):
    h = w * 3
    top, x1 = bot - h, x0 + w
    lit, dark = shade(col, 36), shade(col, -40)
    d.rectangle([x0, top, x1, bot], fill=col, outline=OUT)
    d.line([(x0 + 1, top + 1), (x1 - 1, top + 1)], fill=lit)
    d.line([(x1 - 1, top + 2), (x1 - 1, bot - 1)], fill=dark)
    c = 7               # cutout size
    right = cut.endswith("R")
    kind = cut.rstrip("LR")
    cx = x1 - c if right else x0 + c          # inner corner of the cut
    ex = x1 if right else x0                  # the edge
    lo, hi = (cx, ex) if right else (ex, cx)
    if kind == "tri":
        d.polygon([(cx, top), (ex, top), (ex, top + c)], fill=bg)
        d.line([(cx, top), (ex, top + c)], fill=OUT)
    elif kind == "sq":
        d.rectangle([lo, top, hi, top + c], fill=bg)
        d.line([(cx, top), (cx, top + c)], fill=OUT)
        d.line([(lo, top + c), (hi, top + c)], fill=OUT)
    elif kind == "qc":     # a quarter circle bitten out of the corner
        d.ellipse([ex - c, top - c, ex + c, top + c], fill=bg)
        d.arc([ex - c, top - c, ex + c, top + c], 90 if right else 0, 180 if right else 90, fill=OUT)
    if kind != "none":
        d.line([(ex, top + c), (ex, bot)], fill=OUT)
    # texture on the upper third
    ty0, ty1 = top + 10, (tex_end if tex_end else top + h // 3)
    if tex == "lines":
        for y in range(ty0, ty1, 3):
            d.line([(x0 + 4, y), (x1 - 5, y)], fill=dark)
    else:
        for y in range(ty0, ty1, 4):
            for x in range(x0 + 4 + (y // 4 % 2) * 2, x1 - 4, 4):
                d.rectangle([x, y, x + 1, y + 1], fill=dark)
                d.point((x, y), fill=lit)


def slim_frame():
    im = Image.new("RGBA", (W, H))
    d = ImageDraw.Draw(im)
    desk(d)
    pad, wall = 8, 6
    x = 40
    xs, walls = [], [x - pad // 2 - wall // 2]
    for w, *_ in SLIM:
        xs.append(x)
        x += w + pad + wall
        walls.append(x - pad // 2 - wall // 2 - 1)
    wall_h = int(max(w for w, *_ in SLIM) * 3 * 1.08)
    hx0, hx1 = walls[0] - 4, walls[-1] + 4
    cubbies(d, hx0, hx1, walls, wall_h, wall_h)
    for xx, (w, col, cut, tex) in zip(xs, SLIM):
        slim(d, xx, GROUND - BASE - 1, w, col, cut, tex)
    fronts(d, hx0, hx1, walls, wall_h)
    import anim as a
    im.alpha_composite(a.standing(), (x + 30 - a.CX, GROUND - a.G - 1))
    return im.resize((W * 2, H * 2), Image.NEAREST)


if __name__ == "__main__":
    os.chdir(os.path.join(ROOT, "design", "character"))
    slim_frame().save(os.path.join(HERE, "cart_options.png"))
    print("wrote cart_options.png")
