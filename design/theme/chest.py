"""Favorites treasure chest options, each closed and open, next to the character.

Half-size pixels, about 5 half-px to a centimetre (same scale as pile.py).
Going in works like the cartridges: Up, he turns, jumps, flips and is pulled in, here through the open lid.
Run: python3 design/theme/chest.py   (needs Pillow). Writes chest_options.png.
"""
import os
from PIL import Image, ImageDraw
from crt import HERE, ROOT, GROUND, OUT, text, shade, desk
import math

os.chdir(os.path.join(ROOT, "design", "character"))
import anim as a

GOLD = (240, 196, 80)


def label(im, x, y, s, col, k=1):
    t = Image.new("RGBA", (len(s) * 6, 8)); text(ImageDraw.Draw(t), 0, 0, s, col)
    if k > 1: t = t.resize((t.width * k, t.height * k), Image.NEAREST)
    im.alpha_composite(t, (x, y)); return t.width


def star(d, cx, cy, r, col=(255, 230, 110)):
    pts = []
    for i in range(10):
        ang = -math.pi / 2 + i * math.pi / 5
        rr = r if i % 2 == 0 else r * 0.45
        pts.append((round(cx + rr * math.cos(ang)), round(cy + rr * math.sin(ang))))
    d.polygon(pts, fill=col, outline=OUT)
    d.point([cx - 1, cy - r // 2 + 1], fill=(255, 250, 220))


GLOW = [(255, 236, 170), (255, 222, 130)]
INSIDE = (70, 40, 40)


def planks(d, x0, y0, x1, y1, wood, step=7):
    d.rectangle([x0, y0, x1, y1], fill=wood, outline=OUT)
    for y in range(y0 + step, y1 - 2, step):
        d.line([x0 + 1, y, x1 - 1, y], fill=shade(wood, -35))
    d.line([x0 + 1, y0 + 1, x1 - 1, y0 + 1], fill=shade(wood, 28))
    d.rectangle([x1 - 3, y0 + 1, x1 - 1, y1 - 1], fill=shade(wood, -40))


def bands(d, x0, x1, y0, y1, col):
    for bx in (x0 + 8, x1 - 13):
        d.rectangle([bx, y0, bx + 5, y1], fill=col, outline=OUT)
        d.line([bx + 1, y0 + 1, bx + 1, y1 - 1], fill=shade(col, 40))
        for ry in range(y0 + 4, y1 - 2, 8):
            d.point([bx + 3, ry], fill=shade(col, -70))


def lock(d, cx, y, col):
    """Lock plate with the star on it."""
    d.rounded_rectangle([cx - 9, y - 6, cx + 9, y + 12], 3, fill=col, outline=OUT)
    star(d, cx, y + 3, 7, (255, 246, 200))


def glow_inside(d, x0, x1, y, k=1.0):
    """Light coming up out of the open chest, in front of the lid's inside."""
    S = lambda v: round(v * k)
    for i, c in enumerate(GLOW):
        d.chord([x0 + S(5 + i * 6), y - S(20 - i * 7), x1 - S(5 + i * 6), y + S(20 - i * 7)], 180, 360, fill=c)
    for sx, sy in ((x0 + S(14), y - S(24)), (x1 - S(16), y - S(20)), ((x0 + x1) // 2, y - S(30))):
        d.line([sx - 2, sy, sx + 2, sy], fill=(255, 250, 220)); d.line([sx, sy - 2, sx, sy + 2], fill=(255, 250, 220))


# ---------- A: classic, rounded lid, wood with gold bands ----------
def chest_a(im, d, x0, open_):
    w, body = 72, 30
    wood = (176, 108, 62)
    top = GROUND - body
    if open_:
        # lid swung back: you see its inside, tipped up behind the body
        d.polygon([(x0 + 2, top), (x0 + 6, top - 26), (x0 + w - 6, top - 26), (x0 + w - 2, top)], fill=shade(wood, -30), outline=OUT)
        d.polygon([(x0 + 6, top - 2), (x0 + 9, top - 23), (x0 + w - 9, top - 23), (x0 + w - 6, top - 2)], fill=shade(wood, -55))
        d.rectangle([x0 + 1, top - 3, x0 + w - 1, top + 2], fill=INSIDE, outline=OUT)
        glow_inside(d, x0, x0 + w, top - 2)
    planks(d, x0, top, x0 + w, GROUND, wood)
    bands(d, x0, x0 + w, top, GROUND, GOLD)
    if not open_:
        d.pieslice([x0, top - 22, x0 + w, top + 22], 180, 360, fill=wood, outline=OUT)
        for k in (8, 15):
            d.arc([x0 + 1, top - 22 + k, x0 + w - 1, top + 22 - k], 200, 340, fill=shade(wood, -35))
        d.arc([x0 + 2, top - 20, x0 + w - 2, top + 20], 200, 260, fill=shade(wood, 28))
        import math
        for bx in (x0 + 8, x0 + w - 13):
            u = (bx + 2.5 - (x0 + w / 2)) / (w / 2)
            hy = round(22 * math.sqrt(max(0, 1 - u * u)))
            d.rectangle([bx, top - hy + 1, bx + 5, top], fill=GOLD, outline=OUT)
        d.line([x0, top, x0 + w, top], fill=OUT)
        lock(d, x0 + w // 2, top, GOLD)
    else:
        lock(d, x0 + w // 2, top + 6, GOLD)
    return x0 + w // 2


# ---------- B: flat lid, all gold-trimmed, star big on the front ----------
def chest_b(im, d, x0, open_):
    w, body = 66, 30
    wood = (120, 70, 110)          # painted plum, gold trim
    top = GROUND - body
    if open_:
        d.polygon([(x0, top), (x0 + 4, top - 22), (x0 + w - 4, top - 22), (x0 + w, top)], fill=shade(wood, -20), outline=OUT)
        d.rectangle([x0 + 1, top - 3, x0 + w - 1, top + 2], fill=INSIDE, outline=OUT)
        glow_inside(d, x0, x0 + w, top - 2)
    planks(d, x0, top, x0 + w, GROUND, wood)
    d.rectangle([x0, top, x0 + w, top + 3], fill=GOLD, outline=OUT)
    d.rectangle([x0, GROUND - 4, x0 + w, GROUND], fill=GOLD, outline=OUT)
    for cx in (x0, x0 + w - 6):
        d.rectangle([cx, top, cx + 6, GROUND], fill=GOLD, outline=OUT)
    if not open_:
        d.rectangle([x0 - 2, top - 14, x0 + w + 2, top], fill=wood, outline=OUT)
        d.rectangle([x0 - 2, top - 14, x0 + w + 2, top - 11], fill=GOLD, outline=OUT)
        d.line([x0, top - 10, x0 + w, top - 10], fill=shade(wood, 28))
    star(d, x0 + w // 2, top + 15, 11, GOLD)
    return x0 + w // 2


# ---------- C: a square trunk: flat rectangular lid, level boards, iron up both sides ----------
def chest_c(im, d, x0, open_, k=1.0):
    """k scales everything but the 1 px outlines (the desk uses 1.5)."""
    S = lambda v: round(v * k)
    w, body = S(58), S(32)
    wood = (204, 150, 92)
    iron = (110, 110, 130)
    top = GROUND - body
    side = S(5)

    def straps(y0, y1):
        for sx in (x0, x0 + w - side):
            d.rectangle([sx, y0, sx + side, y1], fill=iron, outline=OUT)
            d.line([sx + 1, y0 + 1, sx + 1, y1 - 1], fill=shade(iron, 40))
            for ry in (y0 + S(3), y1 - S(3)):
                d.point([sx + side // 2 + 1, ry], fill=shade(iron, 70))

    if open_:  # the lid swung back: a rectangle, seen from inside
        planks(d, x0, top - S(28), x0 + w, top, shade(wood, -45), S(7))
        straps(top - S(28), top)
        d.rectangle([x0 + 1, top - S(3), x0 + w - 1, top + S(2)], fill=INSIDE, outline=OUT)
        mid, base = x0 + w // 2, top - S(3)
        for i, c in enumerate(GLOW):  # flat half circles of light coming out of the mouth
            r = w // 2 - side - 3 - i * 8
            d.pieslice([mid - r, base - r, mid + r, base + r], 180, 360, fill=c)
        for sx, sy in ((x0 + S(11), top - S(23)), (x0 + w - S(11), top - S(20)), (x0 + w // 2, top - S(26))):
            d.line([sx - 2, sy, sx + 2, sy], fill=(255, 250, 220)); d.line([sx, sy - 2, sx, sy + 2], fill=(255, 250, 220))
    planks(d, x0, top, x0 + w, GROUND, wood, S(7))
    straps(top, GROUND)
    if not open_:
        planks(d, x0, top - S(18), x0 + w, top, wood, S(7))
        straps(top - S(18), top)
        star(d, x0 + w // 2, top - S(9), S(7), GOLD)
    d.rounded_rectangle([x0 + w // 2 - S(6), top + S(4), x0 + w // 2 + S(6), top + S(16)], 2, fill=iron, outline=OUT)
    d.rectangle([x0 + w // 2 - S(1), top + S(9), x0 + w // 2 + (1 if k > 1 else 0), top + S(12)], fill=OUT)
    return x0 + w // 2


def main():
    opts = [("A rounded lid", chest_a), ("B plum and gold", chest_b), ("C domed, star on top", chest_c)]
    PANEL = 230
    im = Image.new("RGBA", (PANEL * len(opts), 240))
    bg = Image.new("RGBA", (320, 240)); desk(ImageDraw.Draw(bg))
    for x in range(0, im.width, 160): im.paste(bg, (x, 0))
    d = ImageDraw.Draw(im)
    hero = a.standing()
    for i, (lbl, fn) in enumerate(opts):
        x = i * PANEL
        im.alpha_composite(hero, (x + 26 - a.CX, GROUND - a.G - 1))
        fn(im, d, x + 50, False)
        fn(im, d, x + 140, True)
        label(im, x + 6, 222, lbl, (255, 240, 220))
        label(im, x + 52, 212, "closed", (255, 240, 220)); label(im, x + 142, 212, "open", (255, 240, 220))
    out = im.crop((0, 130, im.width, 240))
    out.resize((out.width * 2, out.height * 2), Image.NEAREST).save(os.path.join(HERE, "chest_options.png"))


if __name__ == "__main__":
    main()
