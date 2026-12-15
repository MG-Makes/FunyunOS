"""PC Cola can options (a made-up brand), a bit crushed, with the die above.

Half-size pixels. Run: python3 design/theme/can.py   (needs Pillow)
Writes can_options.png.
"""
import os
from PIL import Image, ImageDraw
from crt import HERE, ROOT, GROUND, OUT, text, shade, desk

os.chdir(os.path.join(ROOT, "design", "character"))
import anim as a

W, Hc = 40, 64
PANEL = 160
METAL = (214, 214, 224)


def big(d, x, y, s, col, k=2):
    """Pixel text at k times size."""
    t = Image.new("RGBA", (len(s) * 6, 8)); text(ImageDraw.Draw(t), 0, 0, s, col)
    return t.resize((t.width * k, t.height * k), Image.NEAREST)


def can(im, cx, body, ink, crush, lean, mark):
    d = ImageDraw.Draw(im)
    top = GROUND - Hc
    # outline shape: rims top and bottom, body that pinches at the crush line
    def half(y):
        w = W // 2
        if y < 5: w -= 3 - min(3, y)            # shoulder up to the lid
        if y > Hc - 4: w -= y - (Hc - 4)        # foot
        cy = crush[0]
        if abs(y - cy) <= 4: w -= crush[1] * (1 - abs(y - cy) / 5)
        return w
    L, R = [], []
    for y in range(Hc + 1):
        sh = lean * (1 - y / Hc)
        L.append((round(cx - half(y) + sh), top + y)); R.append((round(cx + half(y) + sh), top + y))
    d.polygon(L + R[::-1], fill=body, outline=OUT)
    # cylinder shading per row: light band left of centre, dark right edge
    for (lx, y), (rx, _) in zip(L[1:-1], R[1:-1]):
        wdt = rx - lx
        d.line([lx + wdt * 0.2, y, lx + wdt * 0.3, y], fill=shade(body, 45))
        d.line([rx - wdt * 0.22, y, rx - 1, y], fill=shade(body, -35))
    # metal lid and foot
    for y0, y1 in ((0, 5), (Hc - 4, Hc)):
        for y in range(y0 + 1, y1):
            lx, rx = L[y][0], R[y][0]
            d.line([lx + 1, top + y, rx - 1, top + y], fill=METAL)
            d.line([rx - (rx - lx) // 4, top + y, rx - 1, top + y], fill=shade(METAL, -40))
        d.line([L[y1][0], top + y1, R[y1][0], top + y1], fill=OUT)
    # pull tab, bent up
    tx = cx + lean - 6                       # hinge on the lid, tab leaning up and right
    tab = [(tx, top - 1), (tx + 4, top - 1), (tx + 12, top - 9), (tx + 12, top - 13), (tx + 8, top - 13)]
    d.polygon(tab, fill=METAL, outline=OUT)
    d.polygon([(tx + 6, top - 6), (tx + 9, top - 9), (tx + 10, top - 9), (tx + 10, top - 11), (tx + 9, top - 11), (tx + 6, top - 8)], fill=OUT)
    d.line([tx + 1, top - 2, tx + 8, top - 9], fill=shade(METAL, 30))
    # crush creases
    cy = top + crush[0]
    for k in ((-3, 1) if crush[1] else ()):
        d.line([L[crush[0]][0] + 2, cy + k, L[crush[0]][0] + 8, cy + k + 2], fill=shade(body, -60))
        d.line([R[crush[0]][0] - 10, cy + k + 2, R[crush[0]][0] - 3, cy + k], fill=shade(body, -60))
    mark(im, d, cx + lean // 2, top, ink, body)
    mask = Image.new("L", im.size); ImageDraw.Draw(mask).polygon([(x + 1, y) for x, y in L[6:Hc - 4]] + [(x - 1, y) for x, y in R[6:Hc - 4][::-1]], fill=255)
    for m in ("_mark", "_mark2"):
        if hasattr(im, m):
            clip_paste(im, *getattr(im, m), mask); delattr(im, m)
    # shading over the words too, so they wrap around the can
    for (lx, y), (rx, _) in zip(L[6:Hc - 4], R[6:Hc - 4]):
        wdt = rx - lx
        for x in range(rx - wdt // 5, rx):
            p = im.getpixel((x, y)); im.putpixel((x, y), shade(p[:3], -30) + (255,))
        d.point([lx, y], fill=OUT); d.point([rx, y], fill=OUT)
    return top - 13


def rising(im, cx, top, s, ink, k, slope, band=None, body=None):
    """Text rising to the right at slope, column by column (stays on the grid), clipped to the can."""
    if "\n" in s:
        a_, b_ = s.split("\n"); ta, tb = big(None, 0, 0, a_, ink, k), big(None, 0, 0, b_, ink, k)
        t = Image.new("RGBA", (max(ta.width, tb.width), ta.height + tb.height + 2))
        t.alpha_composite(ta, ((t.width - ta.width) // 2, 0)); t.alpha_composite(tb, ((t.width - tb.width) // 2, ta.height + 2))
    else:
        t = big(None, 0, 0, s, ink, k)
    pad = 3
    out = Image.new("RGBA", (t.width + pad * 2, t.height + pad * 2 + int(t.width * slope) + 2))
    od = ImageDraw.Draw(out)
    lift = int(t.width * slope)
    for x in range(out.width):
        dy = lift - int((x - pad) * slope)
        if band:
            od.line([x, dy, x, dy + t.height + pad * 2 - 1], fill=band)
            od.point([x, dy], fill=OUT); od.point([x, dy + t.height + pad * 2 - 1], fill=OUT)
        if pad <= x < pad + t.width:
            out.paste(t.crop((x - pad, 0, x - pad + 1, t.height)), (x, dy + pad), t.crop((x - pad, 0, x - pad + 1, t.height)))
    return out


def logo_screen(im, d, cx, top, ink, body):
    """PC on a little monitor badge."""
    d.rounded_rectangle([cx - 16, top + 8, cx + 14, top + 30], 3, fill=ink, outline=OUT)
    d.rectangle([cx - 13, top + 11, cx + 11, top + 26], fill=shade(body, -40))
    im.alpha_composite(big(d, 0, 0, "PC", ink), (cx - 12, top + 11))
    d.rectangle([cx - 4, top + 31, cx + 2, top + 32], fill=ink)
    im.alpha_composite(big(d, 0, 0, "COLA", ink, 1), (cx - 12, top + 38))


def logo_stack(im, d, cx, top, ink, body):
    """Tall PC and a wave."""
    im.alpha_composite(big(d, 0, 0, "PC", ink, 3), (cx - 17, top + 10))
    for x in range(-18, 18):
        y = top + 40 + (1 if (x // 4) % 2 else -1)
        d.rectangle([cx + x, y, cx + x, y + 2], fill=ink)
    im.alpha_composite(big(d, 0, 0, "COLA", ink, 1), (cx - 12, top + 46))


def logo_bolt(im, d, cx, top, ink, body):
    """Power-button ring with PC inside."""
    d.ellipse([cx - 17, top + 6, cx + 15, top + 36], fill=ink, outline=OUT)
    d.ellipse([cx - 14, top + 9, cx + 12, top + 33], fill=body)
    im.alpha_composite(big(d, 0, 0, "PC", ink), (cx - 12, top + 13))
    im.alpha_composite(big(d, 0, 0, "COLA", ink, 1), (cx - 12, top + 42))


def clip_paste(im, layer, pos, mask):
    from PIL import ImageChops
    tmp = Image.new("RGBA", im.size); tmp.alpha_composite(layer, pos)
    tmp.putalpha(ImageChops.multiply(tmp.split()[3], mask))
    im.alpha_composite(tmp)


def rise_plain(im, d, cx, top, ink, body):
    im._mark = (rising(im, cx, top, "PC", ink, 3, 0.35), (cx - 20, top + 10))
    im._mark2 = (rising(im, cx, top, "COLA", ink, 1, 0.35), (cx - 20, top + 34))


def rise_band(im, d, cx, top, ink, body):
    im._mark = (rising(im, cx, top, "PC\nCOLA", body, 2, 0.3, band=ink), (cx - 26, top + 6))


def rise_two(im, d, cx, top, ink, body):
    im._mark = (rising(im, cx, top, "PC", ink, 3, 0.3), (cx - 22, top + 6))
    im._mark2 = (rising(im, cx, top, "COLA", ink, 1, 0.3), (cx - 10, top + 40))


OPTS = [
    ("A words rising", (70, 150, 120), (255, 240, 200), (30, 0), 0, rise_plain),
    ("B on a stripe", (120, 80, 160), (255, 214, 90), (30, 0), 0, rise_band),
    ("C big PC", (238, 238, 232), (60, 130, 160), (30, 0), 0, rise_two),
]


def die(d, cx, cy):
    s = 22; x0, y0 = cx - s // 2, cy - s // 2
    d.rounded_rectangle([x0, y0, x0 + s, y0 + s], 4, fill=(255, 252, 244), outline=OUT)
    d.rectangle([x0 + 2, y0 + s - 3, x0 + s - 2, y0 + s - 2], fill=(222, 212, 200))
    for px, py in ((-6, -6), (0, 0), (6, 6), (6, -6), (-6, 6)):
        d.rectangle([cx + px - 1, cy + py - 1, cx + px + 1, cy + py + 1], fill=(200, 60, 80))


def main():
    full = Image.new("RGBA", (PANEL * len(OPTS), 240))
    bg = Image.new("RGBA", (320, 240)); desk(ImageDraw.Draw(bg))
    for x in range(0, full.width, 320): full.paste(bg, (x, 0))
    hero = a.standing()
    for i, (label, body, ink, crush, lean, mark) in enumerate(OPTS):
        bx = i * PANEL + 100
        top = can(full, bx, body, ink, crush, lean, mark)
        d = ImageDraw.Draw(full)
        die(d, bx, top - 46)
        full.alpha_composite(hero, (i * PANEL, GROUND - 72))
        text(d, i * PANEL + 6, 222, label, (255, 240, 220))
    out = full.crop((0, 54, full.width, 240))
    out.resize((out.width * 2, out.height * 2), Image.NEAREST).save(os.path.join(HERE, "can_options.png"))


if __name__ == "__main__":
    main()
