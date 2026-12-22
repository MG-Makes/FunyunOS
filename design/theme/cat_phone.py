"""The cat wall clock and the red phone on its modem, on the desk.

Run: python3 design/theme/cat_phone.py   (needs Pillow)
Writes web/desk/cat.png (the tail and eyes from one side to the other, side by side) and
web/desk/phone.png (Wi-Fi off, weak, fair, strong, side by side). The game draws the clock's hands, centred on DIAL.
Half-size pixels, like the other art scripts.
"""
import math, os
from PIL import Image, ImageDraw
import crt
from bg_common import SS, poly, ell, stroke, fade, PROP_FADE
DESK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "web", "desk")
OUT = crt.OUT
COAT, PALE, COLLAR, EDGE = (228, 148, 82), (255, 240, 214), (78, 150, 160), (178, 98, 32)
DIAL, FRAMES = (40, 63), 9
GREEN, DIM = (92, 208, 122), (74, 68, 88)


def paw(im, px, py, turn, k=1):
    """turn 0: toes down. 90: toes toward the right. k: size."""
    a = math.radians(turn); rx, ry = 8.4 * k, 6.9 * k
    def inside(x, y):
        dx, dy = x - px, y - py
        u, v = dx * math.cos(a) - dy * math.sin(a), dx * math.sin(a) + dy * math.cos(a)
        return (u / rx) ** 2 + (v / ry) ** 2 <= 1
    for y in range(im.height):
        for x in range(im.width):
            if not inside(x, y): continue
            line = not all(inside(x + i, y + j) for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            im.putpixel((x, y), (EDGE if line else PALE) + (255,))
    d = ImageDraw.Draw(im)
    for u in (-2.6, 2.6):                                        # toes
        p = [(px + u * math.cos(a) + v * math.sin(a), py - u * math.sin(a) + v * math.cos(a)) for v in (ry * .15, ry * .86)]
        d.line([(round(x), round(y)) for x, y in p], fill=EDGE)


def cat(swing):
    """swing: -1 to 1, where the tail is. The eyes look the same way."""
    im = Image.new("RGBA", (80, 128)); d = ImageDraw.Draw(im); cx, cy = DIAL
    pts = [(cx + swing * 11 * i / 14 + 7 * math.sin(i / 14 * 4.4), 78 + 36 * i / 14) for i in range(15)]
    x, y = pts[-1]
    pts += [(x + 1, y + 3), (x + 4, y + 5), (x + 7, y + 4), (x + 9, y + 1)]
    stroke(d, pts, COAT, 6)
    for i in (4, 7, 10): ell(d, pts[i][0] - 3, pts[i][1] - 1, pts[i][0] + 3, pts[i][1] + 1, SS(COAT, -36))
    # body: a pear with the clock for a tummy
    ell(d, cx - 23, 38, cx + 23, 88, COAT); ell(d, cx - 16, 32, cx + 16, 60, COAT)
    ell(d, cx - 17, 46, cx + 17, 80, SS(COAT, -26)); ell(d, cx - 15, 48, cx + 15, 78, PALE)
    for k in range(12):
        a = k * math.pi / 6
        x, y = round(cx + 12 * math.sin(a)), round(cy - 12 * math.cos(a))
        d.rectangle([x - (k % 3 == 0), y - (k % 3 == 0), x, y], fill=SS(COAT, -40))
    # paws: two at the bottom, two smaller ones over the top corners of the clock
    left = Image.new("RGBA", (81, 128)); paw(left, cx - 12, 86, 0); paw(left, cx - 16, 53, 60, .84)
    for l in (left, left.transpose(Image.FLIP_LEFT_RIGHT)): im.alpha_composite(l.crop((0, 0, 80, 128)))
    d = ImageDraw.Draw(im)
    # head
    pink = (240, 164, 164)
    for s in (-1, 1):
        poly(d, [(cx + s * 20, 2), (cx + s * 21, 20), (cx + s * 6, 11)], COAT)
        poly(d, [(cx + s * 18, 6), (cx + s * 18, 16), (cx + s * 10, 12)], pink)
    ell(d, cx - 22, 8, cx + 22, 40, COAT); ell(d, cx - 11, 24, cx + 11, 38, PALE)
    for dx in (-5, 0, 5): d.line([cx + dx, 9, cx + dx, 13], fill=SS(COAT, -36), width=2)
    for s in (-1, 1):
        ex = cx + s * 10; ell(d, ex - 7, 14, ex + 7, 28, (255, 252, 240))
        px = ex + round(swing * 4); ell(d, px - 2, 16, px + 2, 26, (44, 36, 56)); d.point([px - 1, 18], fill=(255, 255, 255))
        for k in (0, 3): d.line([cx + s * 13, 31 + k, cx + s * 25, 29 + k * 2], fill=SS(PALE, -40))
    poly(d, [(cx - 3, 28), (cx + 3, 28), (cx, 31)], (232, 120, 128)); d.line([cx, 31, cx, 33], fill=SS(COAT, -20))
    d.arc([cx - 6, 29, cx, 35], 20, 160, fill=SS(COAT, -20)); d.arc([cx, 29, cx + 6, 35], 20, 160, fill=SS(COAT, -20))
    d.rounded_rectangle([cx - 13, 37, cx + 13, 41], 2, fill=COLLAR)
    ell(d, cx - 3, 38, cx + 3, 44, (250, 206, 100)); d.point([cx, 42], fill=(150, 100, 50))
    return im


PHONE_W, MODEM_W, MODEM_H, PHONE_H = 118, 146, 24, 37      # half-size; next to the can (12 cm tall) the phone is about 22 cm long


def coil(im, pts, red, hi, deep):
    """A curly cord along a smooth line through pts: round turns with a dark gap between them."""
    line = []
    ends = [pts[0]] + pts + [pts[-1]]
    for p0, p1, p2, p3 in zip(ends, ends[1:], ends[2:], ends[3:]):
        for k in range(24):
            t = k / 24
            line.append(tuple(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - e) * t * t + (3 * b - a - 3 * c + e) * t ** 3)
                              for a, b, c, e in zip(p0, p1, p2, p3)))
    far, s = [0], 0
    for p, q in zip(line, line[1:]): s += math.dist(p, q); far.append(s)
    turns = max(1, round(s / 4)); step = s / turns                # 4 half-size pixels a turn
    body = {}
    for y in range(im.height):
        for x in range(im.width):
            i = min(range(len(line) - 1), key=lambda k: math.dist(line[k], (x, y)))
            (ax, ay), (bx, by) = line[i], line[i + 1]
            n = math.dist(line[i], line[i + 1]) or 1
            side = ((bx - ax) * (y - ay) - (by - ay) * (x - ax)) / n
            if math.dist(line[i], (x, y)) > 3: continue
            turn = ((far[i] + side * .3) / step) % 1              # the turns slant a little across the cord
            gap = turn < .3
            if gap and abs(side) > 1.9: continue                  # a notch in the edge between turns
            lit = (bx - ax) * .6 - (by - ay) * .8                 # which side of the cord faces the window light
            body[x, y] = deep if gap else hi if .3 < side * (1 if lit < 0 else -1) < 1.6 else red
    for x, y in body:
        for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            q = x + i, y + j
            if q not in body and 0 <= q[0] < im.width and 0 <= q[1] < im.height: im.putpixel(q, OUT + (255,) if len(OUT) == 3 else OUT)
    for q, c in body.items(): im.putpixel(q, c + (255,))


def trimline(level):
    """A long red phone, handset lying on its base, on a modem. Its left end goes behind the computer. Both can be
    stood on: the phone's top is PHONE_H + MODEM_H above the desk, the modem's top MODEM_H."""
    im = Image.new("RGBA", (MODEM_W + 6, MODEM_H + PHONE_H + 3)); d = ImageDraw.Draw(im); b = im.height - 1; m = b - MODEM_H
    beige, low, dark = (232, 220, 194), (198, 184, 158), (48, 42, 60)
    d.rounded_rectangle([0, m, MODEM_W, b - 2], 2, fill=beige, outline=OUT)
    d.line([2, m + 1, MODEM_W - 2, m + 1], fill=(250, 242, 222)); d.rectangle([1, b - 6, MODEM_W - 1, b - 3], fill=low)
    for x in (10, MODEM_W - 16): d.rectangle([x, b - 2, x + 9, b], fill=dark)
    d.rectangle([70, m + 5, 124, m + 17], fill=dark, outline=OUT)
    for k in range(3):
        h = 3 + k * 2
        d.rectangle([75 + k * 6, m + 14 - h, 78 + k * 6, m + 14], fill=GREEN if k < level else DIM)
    crt.text(d, 96, m + 8, "WI-FI", (150, 142, 168) if level == 0 else (244, 236, 214))
    red, hi, lo, deep = (222, 70, 66), (252, 160, 138), (184, 46, 56), (126, 30, 46)
    # two long halves: the handset arches, highest left of the middle, and tapers to the cord
    x1 = PHONE_W
    for x in range(0, x1 + 1):
        u = x / x1; v = (u - .42) / .58 if u > .42 else (.42 - u) / .42
        top = PHONE_H - round((9 if u > .42 else 5) * v ** 2.2)
        seam = 17 - round(3 * u)
        r = x1 - x; end = {0: 5, 1: 3, 2: 2, 3: 1, 4: 1}.get(r, 0); l = {0: 6, 1: 4, 2: 2, 3: 1}.get(x, 0)
        y0, ys, y1 = m - top + end + l, m - seam, m - 1 - {0: 3, 1: 2, 2: 1}.get(r, 0) - {0: 2, 1: 1}.get(x, 0)
        d.line([x, y0, x, y1], fill=OUT)
        if r == 0 or x == 0: continue
        d.line([x, y0 + 1, x, ys - 1], fill=red); d.line([x, ys + 2, x, y1 - 1], fill=red)
        d.line([x, ys - 3, x, ys - 1], fill=lo); d.point([x, ys], fill=OUT); d.point([x, ys + 1], fill=deep)
        d.line([x, y1 - 3, x, y1 - 1], fill=lo)
        if r > 4: d.point([x, ys + 3], fill=(240, 112, 98))
        if r > 9: d.point([x, y0 + 2], fill=(240, 112, 98))
        if 24 < r < 78: d.line([x, y0 + 3, x, y0 + (5 if 34 < r < 66 else 4)], fill=hi)          # the shine
        if r < 3: d.line([x, y0 + 2, x, ys - 1], fill=lo); d.line([x, ys + 2, x, y1 - 1], fill=lo)
    # the cord: out of the handset, down in front of the modem, and back up into the base
    for y, x in ((m - 21, x1 + 8), (m - 8, x1 + 5)):
        d.rectangle([x1, y - 2, x, y + 2], fill=OUT); d.line([x1 + 1, y - 1, x - 1, y - 1], fill=hi)
        d.rectangle([x1 + 1, y, x - 1, y + 1], fill=red)
    coil(im, [(x1 + 9, m - 21), (x1 + 17, m - 20), (x1 + 23, m - 14), (x1 + 25, m - 4), (x1 + 25, m + 8), (x1 + 22, m + 16),
              (x1 + 17, m + 18), (x1 + 12, m + 15), (x1 + 10, m + 7), (x1 + 10, m - 1), (x1 + 6, m - 8)], red, hi, deep)
    return im


def strip(ims, name):
    im = Image.new("RGBA", (sum(i.width for i in ims), ims[0].height))
    for k, i in enumerate(ims): im.paste(i, (k * i.width, 0))
    im.resize((im.width * 2, im.height * 2), Image.NEAREST).save(os.path.join(DESK, name))


if __name__ == "__main__":
    strip([fade(cat(k / (FRAMES - 1) * 2 - 1), PROP_FADE) for k in range(FRAMES)], "cat.png")
    strip([trimline(k) for k in range(4)], "phone.png")
