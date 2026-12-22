"""The cat wall clock: round body, arms hanging from the shoulders, paws flat beside the dial, toes down.

Run: python3 design/theme/cat_clock.py [output folder]   (needs Pillow)
Writes cat_clock.png, a sheet of the three coats. With a folder it also writes cat0.png .. cat15.png there, one
swing of the tail, faded and doubled like the other desk props. The game draws the hands, centred on DIAL.
Half-size pixels, like the other art scripts.
"""
import math, os, sys
from PIL import Image, ImageDraw
TO = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else None      # before bg_common changes folder
from bg_common import SS, CREAM, poly, ell, stroke, fade, PROP_FADE
HERE = os.path.dirname(os.path.abspath(__file__))
CATS = {"A": ((62, 54, 78), (244, 238, 226), (232, 98, 88)),       # coat, face and paws, collar
        "B": ((228, 148, 82), (255, 240, 214), (78, 150, 160)),
        "C": ((126, 98, 158), (244, 232, 240), (248, 200, 96))}
SIZE, DIAL, FRAMES = (80, 128), (40, 62), 16

# The paws on the left; the right ones are mirrored. e line, c coat, h light on the coat, p pale, s shade on the pale.
# The arm has no line across the top, so it grows out of the shoulder.
ARM = (".....cccc.....",
       "....ccccccc...",
       "...hccccccc...",
       "...hccccccc...",
       "..ehccccccce..",
       "..ehccccccce..",
       ".ehcccccccce..",
       ".ehcccccccce..",
       ".ecccccccccce.",
       ".ecccccccccce.",
       ".ecccpppppcce.",
       "..ecpppppppce.",
       "..epppppppppe.",
       "..eppppppppppe",
       "..eppppppppppe",
       "..eppppppppppe",
       "..epppepppeppe",
       "...eppeppsepe.",
       "....eeeeeeee..")
FOOT = (".....eeeeeee.....",
        "...eepppppppee...",
        "..epppppppppppe..",
        ".epppppppppppppe.",
        ".epppppppppppppe.",
        "epppppppppppppppe",
        "epppppppppppppppe",
        "epppppppppppppppe",
        ".eppppepppeppppe.",
        ".espppepppepppse.",
        "..esssesssessse..",
        "....eeeeeeeee....")


def stamp(im, rows, x, y, cols, flip):
    for j, row in enumerate(rows):
        for i, c in enumerate(row[::-1] if flip else row):
            if c in cols: im.putpixel((x + i, y + j), cols[c] + (255,))


def cat(kind, t, hour=None):
    """t: 0..1, one swing there and back. The eyes look the way the tail goes. hour draws the hands, for pictures."""
    coat, pale, collar = CATS[kind]
    swing = math.sin(t * 2 * math.pi)
    im = Image.new("RGBA", SIZE); d = ImageDraw.Draw(im); cx, cy = DIAL
    dark = sum(coat) < 250
    edge = SS(coat, -34 if dark else -46)
    cols = {"e": edge, "c": coat, "h": SS(coat, 16), "p": pale, "s": SS(pale, -22)}
    # tail: hangs from behind, curls at the end
    pts = []
    for i in range(15):
        u = i / 14
        pts.append((cx + swing * 11 * u + 7 * math.sin(u * 4.4), 78 + 36 * u))
    x, y = pts[-1]
    pts += [(x + 1, y + 4), (x + 4, y + 7), (x + 8, y + 7), (x + 11, y + 4), (x + 11, y + 1)]
    stroke(d, pts, coat, 6)
    if kind == "B":
        for i in (4, 7, 10): ell(d, pts[i][0] - 3, pts[i][1] - 1, pts[i][0] + 3, pts[i][1] + 1, SS(coat, -36))
    # body: a pear with the clock for a tummy
    ell(d, cx - 24, 38, cx + 24, 88, coat); ell(d, cx - 21, 34, cx + 21, 66, coat)
    ell(d, cx - 17, cy - 17, cx + 17, cy + 17, SS(coat, -36)); ell(d, cx - 15, cy - 15, cx + 15, cy + 15, pale)
    for k in range(12):
        a = k * math.pi / 6
        x, y = round(cx + 12 * math.sin(a)), round(cy - 12 * math.cos(a))
        d.rectangle([x - (k % 3 == 0), y - (k % 3 == 0), x, y], fill=SS(coat, -40))
    if hour is not None:
        for turn, n, w in ((hour / 12, 7, 2), (hour % 1, 11, 1)):
            a = turn * 2 * math.pi
            d.line([cx, cy, cx + n * math.sin(a), cy - n * math.cos(a)], fill=SS(coat, -90), width=w)
        ell(d, cx - 1, cy - 1, cx + 1, cy + 1, collar)
    for flip in (False, True):
        for rows, x, y in ((ARM, 13, 41), (FOOT, 19, 80)):
            stamp(im, rows, 2 * cx - x - len(rows[0]) + 1 if flip else x, y, cols, flip)
    # head
    for s in (-1, 1):
        poly(d, [(cx + s * 20, 2), (cx + s * 21, 20), (cx + s * 6, 11)], coat)
        poly(d, [(cx + s * 18, 6), (cx + s * 18, 16), (cx + s * 10, 12)], (240, 164, 164))
    ell(d, cx - 22, 8, cx + 22, 40, coat)
    ell(d, cx - 11, 24, cx + 11, 38, pale)
    if kind == "B":
        for dx in (-5, 0, 5): d.line([cx + dx, 9, cx + dx, 13], fill=SS(coat, -36), width=2)
    for s in (-1, 1):
        ex = cx + s * 10
        ell(d, ex - 7, 14, ex + 7, 28, (255, 252, 240))
        px = ex + round(swing * 4)
        ell(d, px - 2, 16, px + 2, 26, (44, 36, 56)); d.point([px - 1, 18], fill=(255, 255, 255))
        for k in (0, 3): d.line([cx + s * 13, 31 + k, cx + s * 25, 29 + k * 2], fill=SS(pale, -40))
    poly(d, [(cx - 3, 28), (cx + 3, 28), (cx, 31)], (232, 120, 128))
    d.line([cx, 31, cx, 33], fill=SS(coat, -20))
    d.arc([cx - 6, 29, cx, 35], 20, 160, fill=SS(coat, -20)); d.arc([cx, 29, cx + 6, 35], 20, 160, fill=SS(coat, -20))
    d.rounded_rectangle([cx - 13, 37, cx + 13, 41], 2, fill=collar)
    ell(d, cx - 3, 38, cx + 3, 44, (250, 206, 100)); d.point([cx, 42], fill=(150, 100, 50))
    return im


def game(im, k=2):
    im = fade(im, PROP_FADE)
    return im.resize((im.width * k, im.height * k), Image.NEAREST)


if __name__ == "__main__":
    sheet = Image.new("RGB", (620, 290), CREAM)
    for k, c in enumerate("BAC"):
        p = game(cat(c, .25 * k, 10.17)); sheet.paste(p, (20 + k * 200, 16), p)
    sheet.save(os.path.join(HERE, "cat_clock.png"))
    if TO:
        for k in range(FRAMES): game(cat("B", k / FRAMES)).save(os.path.join(TO, "cat%d.png" % k))
