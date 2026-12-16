"""Favorites bug box options and "My collection" sign options, next to the character.

Half-size pixels, about 5 half-px to a centimetre (same scale as pile.py).
Run: python3 design/theme/favs.py   (needs Pillow). Writes bugbox_options.png and sign_options.png.
"""
import os, math
from PIL import Image, ImageDraw
from crt import HERE, ROOT, GROUND, OUT, text, shade, desk

os.chdir(os.path.join(ROOT, "design", "character"))
import anim as a

GOLD = (240, 196, 80)
GLASS = (222, 238, 242)
PANEL = 170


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


def glass_panel(d, x0, y0, x1, y1, bg):
    """See-through glass: the background tinted a touch, shine lines, outline."""
    d.rectangle([x0, y0, x1, y1], fill=shade(bg, -10), outline=OUT)
    d.line([x0 + 3, y0 + 3, x0 + 3, y1 - 6], fill=(255, 255, 255))
    d.line([x0 + 6, y0 + 3, x0 + 6, y0 + 10], fill=(255, 255, 255))
    d.line([x1 - 2, y0 + 2, x1 - 2, y1 - 2], fill=shade(bg, -35))


def twig(d, x0, y1):
    br = (130, 90, 60)
    d.line([x0, y1 - 1, x0 + 26, y1 - 12], fill=br, width=2)
    d.line([x0 + 16, y1 - 7, x0 + 20, y1 - 16], fill=br)
    d.ellipse([x0 + 19, y1 - 21, x0 + 27, y1 - 15], fill=(120, 190, 100), outline=OUT)


# ---------- bug boxes ----------
def box_a(im, d, x0, bg):
    """A: plastic-free glass critter box, gold lid with air slots, star on the lid front, carry handle."""
    w, h = 70, 44
    y0 = GROUND - h
    glass_panel(d, x0, y0, x0 + w, GROUND, bg)
    d.rectangle([x0 + 1, GROUND - 4, x0 + w - 1, GROUND - 1], fill=(200, 170, 120))   # a bit of sand
    twig(d, x0 + 30, GROUND - 3)
    lid = y0 - 10
    d.rounded_rectangle([x0 - 3, lid, x0 + w + 3, y0], 2, fill=GOLD, outline=OUT)
    d.line([x0 - 1, lid + 1, x0 + w + 1, lid + 1], fill=shade(GOLD, 40))
    for sx in range(x0 + 6, x0 + w - 4, 6):
        d.rectangle([sx, lid + 3, sx + 3, lid + 4], fill=shade(GOLD, -70))
    d.arc([x0 + 18, lid - 16, x0 + 52, lid + 4], 180, 360, fill=OUT, width=4)        # handle
    d.arc([x0 + 19, lid - 15, x0 + 51, lid + 3], 185, 355, fill=GOLD, width=2)
    d.rectangle([x0 + 2, lid - 1, x0 + w - 2, lid + 9], outline=None)
    star(d, x0 + 12, lid + 5, 7)
    return lid - 16


def box_b(im, d, x0, bg):
    """B: tall bug jar, gold screw lid, star standing on top."""
    w, h = 52, 56
    y0 = GROUND - h
    d.rounded_rectangle([x0, y0 + 6, x0 + w, GROUND], 7, fill=shade(bg, -10), outline=OUT)
    d.line([x0 + 4, y0 + 12, x0 + 4, GROUND - 8], fill=(255, 255, 255))
    d.line([x0 + w - 3, y0 + 12, x0 + w - 3, GROUND - 6], fill=shade(bg, -35))
    d.rectangle([x0 + 4, y0 + 2, x0 + w - 4, y0 + 7], fill=shade(bg, -10), outline=OUT)
    twig(d, x0 + 16, GROUND - 2)
    lid = y0 - 8
    d.rounded_rectangle([x0 + 2, lid, x0 + w - 2, y0 + 3], 2, fill=GOLD, outline=OUT)
    for sx in range(x0 + 5, x0 + w - 4, 3):
        d.line([sx, lid + 2, sx, y0 + 1], fill=shade(GOLD, -40))
    for hx in (x0 + 14, x0 + 24, x0 + 34):
        d.point([hx, lid + 1], fill=OUT)
    star(d, x0 + w // 2, lid - 9, 10)
    return lid - 19


def box_c(im, d, x0, bg):
    """C: display case, gold frame on every edge, star badge on the front, hinged front."""
    w, h = 72, 46
    y0 = GROUND - h
    glass_panel(d, x0, y0, x0 + w, GROUND, bg)
    twig(d, x0 + 34, GROUND - 2)
    for x in (x0, x0 + w - 4):
        d.rectangle([x, y0, x + 4, GROUND], fill=GOLD, outline=OUT)
    d.rectangle([x0, GROUND - 5, x0 + w, GROUND], fill=GOLD, outline=OUT)
    lid = y0 - 8
    d.polygon([(x0 - 2, y0), (x0 + 6, lid), (x0 + w - 6, lid), (x0 + w + 2, y0)], fill=GOLD, outline=OUT)
    d.line([x0 + 7, lid + 1, x0 + w - 7, lid + 1], fill=shade(GOLD, 40))
    d.rectangle([x0 + w - 9, y0 + 16, x0 + w - 6, y0 + 24], fill=shade(GOLD, -20), outline=OUT)   # latch
    d.ellipse([x0 + w // 2 - 9, GROUND - 13, x0 + w // 2 + 9, GROUND + 3], fill=GOLD, outline=OUT)
    star(d, x0 + w // 2, GROUND - 5, 6)
    return lid


# ---------- signs ----------
def sign_a(im, d, x0, bg):
    """A: folded paper tent card, handwritten-blue words."""
    w, h = 76, 30
    y0 = GROUND - h
    d.polygon([(x0 + 4, y0), (x0 + w - 4, y0), (x0 + w, GROUND), (x0, GROUND)], fill=(250, 246, 234), outline=OUT)
    d.line([x0 + 5, y0 + 1, x0 + w - 5, y0 + 1], fill=(255, 255, 255))
    d.line([x0 + 2, GROUND - 3, x0 + w - 2, GROUND - 3], fill=(220, 214, 200))
    label(im, x0 + 9, y0 + 7, "My", (60, 90, 170))
    label(im, x0 + 9, y0 + 17, "collection", (60, 90, 170))
    d.line([x0 + 9, y0 + 26, x0 + 66, y0 + 26], fill=(220, 90, 80))       # underline
    return y0


def sign_b(im, d, x0, bg):
    """B: small wooden plaque on a little easel stand."""
    w, h = 84, 34
    y0 = GROUND - h - 8
    d.line([x0 + 16, y0 + h, x0 + 10, GROUND], fill=OUT, width=3)
    d.line([x0 + w - 16, y0 + h, x0 + w - 10, GROUND], fill=OUT, width=3)
    d.rounded_rectangle([x0, y0, x0 + w, y0 + h], 4, fill=(196, 140, 90), outline=OUT)
    d.rounded_rectangle([x0 + 3, y0 + 3, x0 + w - 3, y0 + h - 3], 2, fill=(226, 176, 116), outline=shade((196, 140, 90), -40))
    label(im, x0 + 9, y0 + 9, "My", (90, 50, 40), 1)
    label(im, x0 + 9, y0 + 19, "collection", (90, 50, 40), 1)
    for nx in (x0 + 5, x0 + w - 6):
        d.point([nx, y0 + 5], fill=(240, 220, 180))
    return y0


def sign_c(im, d, x0, bg):
    """C: museum plaque, brass on a dark base, words at 2x."""
    w = 82
    h = 40
    y0 = GROUND - h
    d.polygon([(x0 + 4, y0 + 6), (x0 + w - 4, y0 + 6), (x0 + w, GROUND), (x0, GROUND)], fill=(70, 50, 60), outline=OUT)
    d.rectangle([x0 + 5, y0, x0 + w - 5, y0 + h - 6], fill=GOLD, outline=OUT)
    d.line([x0 + 6, y0 + 1, x0 + w - 6, y0 + 1], fill=shade(GOLD, 40))
    label(im, x0 + w // 2 - 11, y0 + 4, "MY", (90, 60, 30), 2)
    label(im, x0 + w // 2 - 30, y0 + 23, "COLLECTION", (90, 60, 30), 1)
    star(d, x0 + 15, y0 + 11, 5); star(d, x0 + w - 16, y0 + 11, 5)
    return y0


def sheet(opts, name):
    im = Image.new("RGBA", (PANEL * len(opts), 240))
    bg = Image.new("RGBA", (320, 240)); desk(ImageDraw.Draw(bg))
    for x in range(0, im.width, 160): im.paste(bg, (x, 0))
    wall = bg.getpixel((100, 120))[:3]
    hero = a.standing()
    d = ImageDraw.Draw(im)
    for i, (lbl, fn) in enumerate(opts):
        fn(im, d, i * PANEL + 66, wall)
        im.alpha_composite(hero, (i * PANEL + 28 - a.CX, GROUND - a.G - 1))
        label(im, i * PANEL + 6, 222, lbl, (255, 240, 220))
    out = im.crop((0, 120, im.width, 240))
    out.resize((out.width * 2, out.height * 2), Image.NEAREST).save(os.path.join(HERE, name))


if __name__ == "__main__":
  sheet([("A critter box", box_a), ("B bug jar", box_b), ("C display case", box_c)], "bugbox_options.png")
  sheet([("A tent card", sign_a), ("B wooden plaque", sign_b), ("C brass plaque", sign_c)], "sign_options.png")
