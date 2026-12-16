"""Squeezed juice box options: a carton half drunk, pinched and dented, with the die above.

Half-size pixels. Run: python3 design/theme/juice2.py   (needs Pillow)
Writes juice2_options.png.
"""
import os, math
from PIL import Image, ImageDraw
from crt import HERE, ROOT, GROUND, OUT, text, shade, desk

os.chdir(os.path.join(ROOT, "design", "character"))
import anim as a

STRAW = (130, 205, 235)
CREAM = (255, 246, 222)
W, Hh = 46, 66        # carton size
PANEL = 160


def side(y, h, pinch, at):
    """How far a side caves in at height y (0 top .. h bottom)."""
    t = (y - at * h) / (h * 0.32)
    return pinch * max(0.0, 1 - t * t)


def carton(im, cx, col, pinchL, pinchR, at, lean, dents):
    h, w = Hh, W
    top = GROUND - h
    d = ImageDraw.Draw(im)
    L, R = [], []
    for y in range(0, h + 1):
        sh = lean * (1 - y / h)                    # top leans a little
        L.append((cx - w // 2 + sh + side(y, h, pinchL, at), top + y))
        R.append((cx + w // 2 + sh - side(y, h, pinchR, at), top + y))
    poly = [(round(x), y) for x, y in L] + [(round(x), y) for x, y in reversed(R)]
    d.polygon(poly, fill=col, outline=OUT)
    # dark right side and lit left strip follow the squeeze
    for (lx, y), (rx, _) in zip(L[1:-1], R[1:-1]):
        d.line([round(rx) - 4, y, round(rx) - 1, y], fill=shade(col, -38))
        d.line([round(lx) + 1, y, round(lx) + 2, y], fill=shade(col, 28))
    # creases where the sides cave in
    for (lx, y), (rx, _) in zip(L, R):
        if abs(y - (top + at * h)) < 1 and (pinchL or pinchR):
            if pinchL: d.line([round(lx) + 1, y, round(lx) + 7, y + 2], fill=shade(col, -55))
            if pinchR: d.line([round(rx) - 9, y + 2, round(rx) - 5, y], fill=shade(col, -55))
    # top seam and the folded ears
    tl, tr = L[0][0], R[0][0]
    d.rectangle([round(tl), top - 4, round(tr), top], fill=shade(col, 15), outline=OUT)
    d.polygon([(round(tl), top + 1), (round(tl) - 5, top + 6), (round(tl), top + 10)], fill=shade(col, -20), outline=OUT)
    d.polygon([(round(tr), top + 1), (round(tr) + 5, top + 5), (round(tr), top + 9)], fill=shade(col, -45), outline=OUT)
    # label, also squeezed
    ly0, ly1 = top + 14, top + 44
    lab = [(round(x) + 5, y) for x, y in L[14:45]] + [(round(x) - 7, y) for x, y in reversed(R[14:45])]
    d.polygon(lab, fill=CREAM, outline=OUT)
    mid = round((L[29][0] + R[29][0]) / 2) - 1
    # dents: a dark scoop with a light edge under it
    for dx, dy, r in dents:
        x, y = mid + dx, top + dy
        d.chord([x - r, y - r // 2, x + r, y + r // 2], 180, 360, fill=shade(col if not (ly0 < y < ly1) else CREAM, -40))
        d.arc([x - r, y - r // 2, x + r, y + r // 2], 0, 180, fill=shade(CREAM, 0))
    return top - 4, mid


def fruit(d, cx, cy):
    d.ellipse([cx - 7, cy - 6, cx + 7, cy + 7], fill=(236, 84, 72), outline=OUT)
    d.rectangle([cx - 4, cy - 3, cx - 3, cy - 2], fill=(255, 190, 170))
    d.rectangle([cx, cy - 10, cx + 1, cy - 5], fill=(110, 70, 40))
    d.polygon([(cx + 2, cy - 9), (cx + 8, cy - 11), (cx + 5, cy - 6)], fill=(110, 190, 90), outline=OUT)


def straw(d, x, top, tip_dx):
    """Bendy straw: a stick, a ridged bend, a short tip."""
    d.rectangle([x - 2, top - 20, x + 1, top + 2], fill=STRAW, outline=OUT)
    d.line([x - 1, top - 19, x - 1, top + 1], fill=shade(STRAW, 40))
    for i in range(3):
        d.line([x - 2, top - 20 - i * 2, x + 1, top - 20 - i * 2], fill=OUT)
    s = 1 if tip_dx > 0 else -1
    d.rectangle([min(x, x + tip_dx) - 2, top - 27, max(x, x + tip_dx) + 1, top - 24], fill=STRAW, outline=OUT)
    d.rectangle([x - 2, top - 27, x + 1, top - 20], fill=STRAW, outline=OUT)
    d.line([x - 2, top - 22, x + 1, top - 22], fill=OUT)


def die(d, cx, cy):
    s = 22; x0, y0 = cx - s // 2, cy - s // 2
    d.rounded_rectangle([x0, y0, x0 + s, y0 + s], 4, fill=(255, 252, 244), outline=OUT)
    d.rectangle([x0 + 2, y0 + s - 3, x0 + s - 2, y0 + s - 2], fill=(222, 212, 200))
    for px, py in ((-6, -6), (0, 0), (6, 6), (6, -6), (-6, 6)):
        d.rectangle([cx + px - 1, cy + py - 1, cx + px + 1, cy + py + 1], fill=(200, 60, 80))


OPTS = [
    ("A pinched both sides", (250, 178, 70), 5, 5, 0.55, 0, [(-8, 54, 5)]),
    ("B squeezed one side", (250, 178, 70), 0, 8, 0.5, 2, [(6, 20, 5), (-6, 56, 4)]),
    ("C crumpled, leaning", (250, 178, 70), 6, 3, 0.4, -4, [(-6, 10, 5), (8, 52, 6)]),
]


def main():
    full = Image.new("RGBA", (PANEL * len(OPTS), 240))
    bg = Image.new("RGBA", (320, 240)); desk(ImageDraw.Draw(bg))
    for x in range(0, full.width, 320): full.paste(bg, (x, 0))
    hero = a.standing()
    for i, (label, col, pl, pr, at, lean, dents) in enumerate(OPTS):
        d = ImageDraw.Draw(full)
        bx = i * PANEL + 100
        top, mid = carton(full, bx, col, pl, pr, at, lean, dents)
        fruit(d, mid, GROUND - Hh + 29)
        straw(d, bx - W // 2 + lean + 12, top, -6)
        die(d, bx, top - 60)
        full.alpha_composite(hero, (i * PANEL + 40 - 40, GROUND - 72))
        text(d, i * PANEL + 6, 222, label, (255, 240, 220))
    out = full.crop((0, 54, full.width, 240))
    out.resize((out.width * 2, out.height * 2), Image.NEAREST).save(os.path.join(HERE, "juice2_options.png"))


main()
