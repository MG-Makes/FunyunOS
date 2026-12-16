"""Shared pieces for the desk overworld's background art sheets.

Half-size pixels (one pixel here is 2x2 on the Miyoo), about 5 to a centimetre like the
foreground art. The background has no dark outlines: shapes are told apart by soft shades,
and each layer is faded so it stays behind the foreground.
"""
import math, os, sys
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from crt import ROOT, GROUND, W, H, text, shade, desk, box            # noqa: E402
import crt                                                           # noqa: E402

os.chdir(os.path.join(ROOT, "design", "character"))     # anim.py reads files by relative path
import anim as a                                                     # noqa: E402

CREAM = (255, 238, 208)          # the wall, same as crt.desk()
INK = (92, 74, 96)               # darkest a background detail gets
SHEET_BG = (60, 46, 62)
SS = lambda c, k: shade(c, k)

# how far each layer is mixed toward what is behind it
PROP_FADE = 0.32
NEAR_FADE, NEAR_TO = 0.24, (196, 232, 252)
FAR_FADE, FAR_TO = 0.18, (206, 238, 254)


def fade(im, k, toward=CREAM):
    """Mix a layer's colours toward `toward`, keeping its transparency."""
    r, g, b, al = im.split()
    flat = Image.merge("RGB", (r, g, b))
    out = Image.blend(flat, Image.new("RGB", im.size, toward), k)
    out.putalpha(al)
    return out


def canvas(w=240, h=200):
    im = Image.new("RGBA", (w, h))
    return im, ImageDraw.Draw(im)


def crop(im):
    """Trim the sides and top; the bottom row stays the desk line."""
    l, t, r, _ = im.getbbox()
    return im.crop((l, t, r, im.height))


def poly(d, pts, col):
    d.polygon([(round(x), round(y)) for x, y in pts], fill=col)


def ell(d, x0, y0, x1, y1, col):
    d.ellipse([round(x0), round(y0), round(x1), round(y1)], fill=col)


def stroke(d, pts, col, w):
    """A thick line with round joints and ends."""
    for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
        n = max(1, int(max(abs(x1 - x0), abs(y1 - y0))))
        for i in range(n + 1):
            x, y = x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n
            if w <= 2:
                d.rectangle([round(x), round(y), round(x) + w - 1, round(y) + w - 1], fill=col)
            else:
                ell(d, x - w / 2, y - w / 2, x + w / 2 - 1, y + w / 2 - 1, col)


def contact(im, x0, x1, base=None, h=3, alpha=70):
    """A soft shadow where something meets the desk. Call before drawing the object."""
    base = im.height - 1 if base is None else base
    sh = Image.new("RGBA", im.size)
    d = ImageDraw.Draw(sh)
    for i in range(h):
        inset = (h - 1 - i) * 4
        d.line([x0 - 4 + inset // 2, base - h + 1 + i, x1 + 4 - inset // 2, base - h + 1 + i],
               fill=(120, 74, 70, alpha - (h - 1 - i) * 18))
    im.alpha_composite(sh)


def drop(im, pts, alpha=45):
    """A soft shadow one object throws on another (only where something is already drawn)."""
    sh = Image.new("RGBA", im.size)
    ImageDraw.Draw(sh).polygon(pts, fill=(96, 62, 86, alpha))
    keep = im.getchannel("A").point(lambda v: alpha if v else 0)
    sa = Image.composite(sh.getchannel("A"), Image.new("L", im.size, 0), keep.point(lambda v: 255 if v else 0))
    sh.putalpha(sa)
    im.alpha_composite(sh)


def stepped_text(im, x, y, s, col, slope=0.0, k=1):
    """Pixel text on a tilted surface: columns step up or down, letters are never turned."""
    t = Image.new("RGBA", (len(s) * 6, 8))
    text(ImageDraw.Draw(t), 0, 0, s, col)
    if k > 1:
        t = t.resize((t.width * k, t.height * k), Image.NEAREST)
    for i in range(t.width):
        c = t.crop((i, 0, i + 1, t.height))
        im.alpha_composite(c, (x + i, y + round((i // k * k) * slope)))


def label(im, x, y, s, col=(255, 244, 224)):
    text(ImageDraw.Draw(im), x, y, s, col)


def hero():
    return a.standing()


def put_hero(im, cx, ground=GROUND):
    im.alpha_composite(a.standing(), (cx - a.CX, ground - a.G - 1))


def put_crt(im, x0, twinkle=2):
    """The signed-off CRT on its two textbooks with the note. x0 is its left edge."""
    crt.TWINKLE_I = twinkle
    d = ImageDraw.Draw(im)
    two = [((90, 140, 220), 0, 16), ((236, 110, 90), 6, 14)]
    w = int(142 * 1.3) // 2 * 2
    x1, top = crt.crt_b(d, x0, crt.books(d, x0 - 6, x0 + w + 4, two), 1.3)
    crt.note_tilted(im, x1 - 72, top + 9)
    return x1


def bare_desk(w):
    im = Image.new("RGBA", (w, H))
    t = Image.new("RGBA", (W, H))
    desk(ImageDraw.Draw(t))
    for x in range(0, w, W):
        im.paste(t, (x, 0))
    return im


def place(im, obj, x, ground=GROUND):
    """Stand a cropped object on the desk line with its left edge at x."""
    im.alpha_composite(obj, (x, ground - obj.height + 1)) if x >= 0 else \
        im.alpha_composite(obj.crop((-x, 0, obj.width, obj.height)), (0, ground - obj.height + 1))


def scale_for_screen(im):
    return im.resize((im.width * 2, im.height * 2), Image.NEAREST)


def stack_rows(rows, name, gap=4):
    """Rows of half-size frames -> one sheet at game size."""
    w = max(r.width for r in rows)
    out = Image.new("RGB", (w, sum(r.height for r in rows) + gap * (len(rows) - 1)), SHEET_BG)
    y = 0
    for r in rows:
        out.paste(r, (0, y), r if r.mode == "RGBA" else None)
        y += r.height + gap
    scale_for_screen(out).save(os.path.join(HERE, name))
    print("wrote", name, (out.width * 2, out.height * 2))
