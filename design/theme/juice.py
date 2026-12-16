"""Juice box options, with the die block floating above, next to the character.

Half-size pixels. Run: python3 design/theme/juice.py   (needs Pillow)
Writes juice_options.png.
"""
import os
from PIL import Image, ImageDraw
from crt import HERE, ROOT, GROUND, OUT, text, shade, desk, PAPER

os.chdir(os.path.join(ROOT, "design", "character"))
import anim as a

STRAW = (120, 200, 230)
PANEL = 150          # width of one option


def box(d, x0, y0, x1, y1, fill, outline=OUT):
    d.rectangle([x0, y0, x1, y1], fill=fill, outline=outline)
    d.rectangle([x0 + 1, y0 + 1, x1 - 1, y0 + 2], fill=shade(fill, 30))
    d.rectangle([x1 - 3, y0 + 1, x1 - 1, y1 - 1], fill=shade(fill, -40))


def straw(d, x, top, bend):
    """A straw standing at x from top, bending sideways by bend at the top."""
    d.rectangle([x - 2, top + 6, x + 1, top + 24], fill=STRAW, outline=OUT)
    if bend:
        bx = x + bend
        d.rectangle([min(x, bx) - 2, top, max(x, bx) + 1, top + 3], fill=STRAW, outline=OUT)
        d.rectangle([x - 2, top, x + 1, top + 8], fill=STRAW, outline=OUT)
        d.rectangle([x - 1, top + 1, x, top + 7], fill=STRAW)
        d.rectangle([min(x, bx) - 1, top + 1, max(x, bx), top + 2], fill=STRAW)


def apple(d, cx, cy, r, col):
    d.ellipse([cx - r, cy - r + 1, cx + r, cy + r], fill=col, outline=OUT)
    d.rectangle([cx - r + 2, cy - r + 3, cx - r + 3, cy - r + 4], fill=shade(col, 60))
    d.rectangle([cx, cy - r - 3, cx + 1, cy - r + 1], fill=(110, 70, 40))
    d.rectangle([cx + 2, cy - r - 3, cx + 5, cy - r - 1], fill=(110, 190, 90), outline=OUT)


def opt_a(d, cx):
    """Tall box, bent straw, apple on the front."""
    w, h = 30, 40; x0, y0 = cx - w // 2, GROUND - h
    box(d, x0, y0, x0 + w, GROUND, (250, 180, 70))
    d.rectangle([x0 + 3, y0 + 12, x0 + w - 4, y0 + 30], fill=(255, 246, 220), outline=OUT)
    apple(d, cx - 1, y0 + 21, 6, (230, 80, 70))
    straw(d, x0 + w - 8, y0 - 18, -6)
    return y0


def opt_b(d, cx):
    """Gable-top carton, straw through the roof."""
    w, h = 28, 34; x0, y0 = cx - w // 2, GROUND - h
    col = (130, 200, 120)
    d.polygon([(x0, y0), (cx, y0 - 10), (x0 + w, y0)], fill=shade(col, 25), outline=OUT)
    d.rectangle([cx - 1, y0 - 13, cx + 1, y0 - 9], fill=shade(col, -30), outline=OUT)
    box(d, x0, y0, x0 + w, GROUND, col)
    d.rectangle([x0 + 3, y0 + 8, x0 + w - 4, y0 + 26], fill=(255, 246, 220), outline=OUT)
    d.ellipse([cx - 7, y0 + 11, cx + 5, y0 + 23], fill=(255, 160, 60), outline=OUT)   # an orange
    d.rectangle([cx - 4, y0 + 13, cx - 3, y0 + 14], fill=(255, 210, 140))
    straw(d, x0 + 7, y0 - 22, 0)
    return y0 - 10


def opt_c(d, cx):
    """Short wide box, straight straw, stripe."""
    w, h = 40, 28; x0, y0 = cx - w // 2, GROUND - h
    col = (180, 140, 220)
    box(d, x0, y0, x0 + w, GROUND, col)
    d.rectangle([x0 + 1, y0 + 9, x0 + w - 1, y0 + 19], fill=(255, 246, 220))
    d.line([x0, y0 + 9, x0 + w, y0 + 9], fill=OUT); d.line([x0, y0 + 19, x0 + w, y0 + 19], fill=OUT)
    for i, gx in enumerate((cx - 10, cx - 2, cx + 6)):        # grapes
        d.ellipse([gx, y0 + 11, gx + 6, y0 + 17], fill=(130, 80, 170), outline=OUT)
    straw(d, x0 + w - 9, y0 - 16, 0)
    return y0


def die(d, cx, cy):
    s = 22; x0, y0 = cx - s // 2, cy - s // 2
    d.rounded_rectangle([x0, y0, x0 + s, y0 + s], 4, fill=(255, 252, 244), outline=OUT)
    d.rectangle([x0 + 2, y0 + s - 3, x0 + s - 2, y0 + s - 2], fill=(220, 210, 200))
    for px, py in ((-6, -6), (0, 0), (6, 6), (6, -6), (-6, 6)):
        d.rectangle([cx + px - 1, cy + py - 1, cx + px + 1, cy + py + 1], fill=(200, 60, 80))


def main():
    opts = [("A tall, bent straw", opt_a), ("B carton roof", opt_b), ("C short and wide", opt_c)]
    im = Image.new("RGBA", (PANEL * len(opts), 160)); d = ImageDraw.Draw(im)
    full = Image.new("RGBA", (PANEL * len(opts), 240)); fd = ImageDraw.Draw(full)
    bg = Image.new("RGBA", (320, 240)); desk(ImageDraw.Draw(bg))
    full.paste(bg, (0, 0)); full.paste(bg, (160, 0))
    hero = a.standing()
    for i, (label, fn) in enumerate(opts):
        bx = i * PANEL + 95
        top = fn(fd, bx)
        die(fd, bx, top - 48)                 # a double jump up from the box top
        full.alpha_composite(hero, (i * PANEL + 50 - 40, GROUND - 72))
        text(fd, i * PANEL + 8, 96, label, OUT)
    out = full.crop((0, 90, full.width, 240))
    out = out.resize((out.width * 2, out.height * 2), Image.NEAREST)
    out.save(os.path.join(HERE, "juice_options.png"))


main()
