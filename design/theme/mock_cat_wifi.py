"""Mock-ups (Dec 21), not in the game: a cat wall clock, and four ways to show Wi-Fi on the desk.

Run: python3 design/theme/mock_cat_wifi.py [screenshots folder]   (needs Pillow)
Half-size pixels, like the other art scripts.
"""
import math, os, sys
from PIL import Image, ImageDraw, ImageFont
import refresh as R
from bg_common import SS, poly, ell, stroke, fade, PROP_FADE, crop
OUT = R.OUT
HERE = os.path.dirname(os.path.abspath(__file__))
x2 = lambda im, k=2: im.resize((im.width * k, im.height * k), Image.NEAREST)
CATS = {"A": ((62, 54, 78), (244, 238, 226), (232, 98, 88)),       # coat, face and belly, collar
        "B": ((228, 148, 82), (255, 240, 214), (78, 150, 160)),
        "C": ((126, 98, 158), (244, 232, 240), (248, 200, 96))}


DIAL = (40, 62)      # the middle of the clock face in the picture


def cat(kind, t, hour=None):
    """t: 0..1, one swing there and back. The eyes look the way the tail goes. The game draws the hands; hour draws them here."""
    coat, pale, collar = CATS[kind]
    swing = math.sin(t * 2 * math.pi)
    im = Image.new("RGBA", (80, 128)); d = ImageDraw.Draw(im); cx, cy = DIAL
    edge = SS(coat, -78)
    # tail: hangs from behind, curls at the end
    pts = []
    for i in range(15):
        u = i / 14
        pts.append((cx + swing * 11 * u + 7 * math.sin(u * 4.4), 78 + 36 * u))
    pts += [(pts[-1][0] + 4, pts[-1][1] + 1), (pts[-1][0] + 8, pts[-1][1] - 3)]
    stroke(d, pts, coat, 6)
    if kind == "B":
        for i in (4, 7, 10): ell(d, pts[i][0] - 3, pts[i][1] - 1, pts[i][0] + 3, pts[i][1] + 1, SS(coat, -36))
    ell(d, pts[-1][0] - 3, pts[-1][1] - 3, pts[-1][0] + 3, pts[-1][1] + 3, pale)
    # body: square shoulders, with room for the arms beside the clock
    d.rounded_rectangle([cx - 25, 38, cx + 25, 87], 9, fill=coat)
    ell(d, cx - 17, cy - 19, cx + 17, cy + 19, SS(coat, -40)); ell(d, cx - 15, cy - 17, cx + 15, cy + 17, pale)
    for k in range(12):
        a = k * math.pi / 6
        x, y = round(cx + 12 * math.sin(a)), round(cy - 14 * math.cos(a))
        d.rectangle([x - (k % 3 == 0), y - (k % 3 == 0), x, y], fill=SS(coat, -40))
    if hour is not None:
        for turn, n, w in ((hour / 12, 7, 2), (hour % 1, 11, 1)):
            a = turn * 2 * math.pi
            d.line([cx, cy, cx + n * math.sin(a), cy - n * math.cos(a)], fill=SS(coat, -90), width=w)
        ell(d, cx - 1, cy - 1, cx + 1, cy + 1, collar)
    for s in (-1, 1):
        # bottom paws: dark all round, with toes
        x = cx + s * 14
        ell(d, x - 8, 79, x + 8, 92, edge); ell(d, x - 7, 80, x + 7, 91, pale)
        for k in (-2, 2): d.line([x + k, 86, x + k, 90], fill=edge)
        # arms: down from the shoulders, bent in, the paws gripping the sides of the clock
        X = lambda v: cx + s * v
        arm = [(X(23), 45), (X(24), 53), (X(19), 58)]
        stroke(d, arm, edge, 9); stroke(d, arm, coat, 7)
        ell(d, min(X(11), X(22)), 52, max(X(11), X(22)), 64, edge); ell(d, min(X(12), X(21)), 53, max(X(12), X(21)), 63, pale)
        for y in (56, 60): d.line([X(12), y, X(15), y], fill=edge)           # toes over the edge of the clock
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


PHONE_W, MODEM_W, MODEM_H, PHONE_H = 118, 146, 24, 37      # half-size; next to the can (12 cm tall) the phone is about 22 cm long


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
    R.crt.text(d, 96, m + 8, "WI-FI", (150, 142, 168) if level == 0 else (244, 236, 214))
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
    # the cord: a plug in each half, then coils down over the end of the modem to the desk
    for y in (m - 21, m - 8):
        d.line([x1, y, x1 + 7, y], fill=OUT, width=3); d.line([x1 + 1, y, x1 + 7, y], fill=red)
    d.line([x1 + 7, m - 21, x1 + 9, m - 10], fill=OUT, width=3); d.line([x1 + 7, m - 21, x1 + 9, m - 10], fill=red)
    path = [(x1 + 10, m - 9), (x1 + 13, m - 4), (x1 + 14, m + 1), (x1 + 14, m + 6), (x1 + 15, m + 11), (x1 + 16, m + 16), (x1 + 19, m + 20)]
    n = 11
    for k in range(n + 1):
        q = k / n * (len(path) - 1); i = min(int(q), len(path) - 2); w = q - i
        x, y = path[i][0] + (path[i + 1][0] - path[i][0]) * w, path[i][1] + (path[i + 1][1] - path[i][1]) * w
        ell(d, x - 6, y - 2, x + 6, y + 2, OUT); ell(d, x - 5, y - 1, x + 5, y + 1, red)
        d.line([x - 3, y - 1, x + 1, y - 1], fill=hi)
    return im


# ---------- Wi-Fi. level: 3 strong .. 1 weak, 0 off ----------
GREEN, DIM, REDL = (92, 208, 122), (74, 68, 88), (232, 88, 74)


def arcs(d, cx, cy, level, off=(170, 160, 170)):
    for k in range(3):
        r = 5 + k * 5
        for w in (0, 1): d.arc([cx - r - w, cy - r - w, cx + r + w, cy + r + w], 222, 318, fill=GREEN if k < level else off)
    if level == 0:
        for s in (-1, 1): d.line([cx - 4 * s, cy - 15, cx + 4 * s, cy - 7], fill=REDL, width=2)


def router(level):
    im = Image.new("RGBA", (90, 80)); d = ImageDraw.Draw(im); b = 76
    for x, dx in ((14, -5), (74, 5)):
        d.line([x, b - 20, x + dx, b - 50], fill=OUT, width=5); d.line([x, b - 20, x + dx, b - 49], fill=(90, 88, 112), width=3)
    d.rounded_rectangle([6, b - 22, 82, b], 3, fill=(244, 238, 226), outline=OUT)
    d.line([9, b - 21, 79, b - 21], fill=(255, 255, 250)); d.rectangle([9, b - 4, 79, b - 1], fill=(206, 198, 186))
    d.rectangle([14, b - 15, 52, b - 7], fill=(48, 42, 60), outline=OUT)
    for k in range(4): d.rectangle([18 + k * 8, b - 12, 21 + k * 8, b - 10], fill=(REDL if level == 0 and k == 0 else GREEN if k == 0 or k <= level and level else DIM))
    for k in range(4): d.line([60 + k * 4, b - 15, 60 + k * 4, b - 8], fill=(190, 182, 172))
    arcs(d, 44, b - 27, level)
    return im


def phone_modem(level):
    """A beige dial-up modem with a phone sitting on it. The modem's lights are the signal."""
    im = Image.new("RGBA", (120, 90)); d = ImageDraw.Draw(im); b = 86
    beige, low, dark = (232, 220, 194), (198, 184, 158), (48, 42, 60)
    # modem
    d.rounded_rectangle([6, b - 24, 104, b - 2], 2, fill=beige, outline=OUT)
    d.line([8, b - 23, 102, b - 23], fill=(250, 242, 222)); d.rectangle([8, b - 6, 102, b - 3], fill=low)
    for x in (12, 90): d.rectangle([x, b - 2, x + 8, b], fill=dark)
    d.rectangle([12, b - 19, 98, b - 9], fill=dark, outline=OUT)
    for k in range(3):                                          # signal, like bars
        h = 2 + k * 2
        d.rectangle([18 + k * 9, b - 11 - h, 23 + k * 9, b - 11], fill=GREEN if k < level else DIM)
    if level == 0: d.rectangle([48, b - 16, 53, b - 12], fill=REDL)
    else: d.rectangle([48, b - 16, 53, b - 12], fill=(250, 200, 84))
    R.crt.text(d, 62, b - 17, "WI-FI", (150, 142, 168) if level == 0 else (244, 236, 214))
    # phone, sitting on the modem
    red, hi, lo = (224, 92, 84), (246, 142, 126), (176, 62, 66)
    poly(d, [(24, b - 25), (90, b - 25), (80, b - 48), (34, b - 48)], OUT)
    poly(d, [(26, b - 26), (88, b - 26), (79, b - 47), (35, b - 47)], red)
    d.rectangle([27, b - 28, 87, b - 26], fill=lo)
    d.rounded_rectangle([43, b - 45, 71, b - 28], 2, fill=(250, 244, 226), outline=OUT)
    for j in range(4):
        for i in range(3): d.rectangle([47 + i * 8, b - 43 + j * 4, 51 + i * 8, b - 42 + j * 4], fill=(110, 100, 128))
    for x in (36, 70): d.rectangle([x, b - 53, x + 8, b - 47], fill=lo, outline=OUT)
    d.rounded_rectangle([24, b - 60, 90, b - 53], 3, fill=red, outline=OUT)
    for x in (22, 76): d.rounded_rectangle([x, b - 60, x + 16, b - 48], 3, fill=red, outline=OUT)
    d.line([27, b - 59, 87, b - 59], fill=hi)
    for k in range(6): d.arc([90 + (k % 2) * 3, b - 52 + k * 5, 98 + (k % 2) * 3, b - 45 + k * 5], 0, 360, fill=lo, width=2)   # curly cord
    return im


def robot(level):
    pile = Image.open(os.path.join(R.DESK, "pile.png")).convert("RGBA")
    rob = pile.crop((526, 0, 612, pile.height)).resize((43, pile.height // 2), Image.NEAREST)
    im = Image.new("RGBA", (76, 126)); im.alpha_composite(rob, (4, 126 - rob.height)); d = ImageDraw.Draw(im)
    for k in range(5): d.rectangle([20, 126 - 31 - k * 4, 30, 126 - 29 - k * 4], fill=(96, 200, 90))
    arcs(d, 49, 126 - rob.height + 4, level)
    return im


WIFI = (("1  Router", router), ("2  Phone on a modem", phone_modem), ("3  On the robot", robot))
f = lambda n: ImageFont.truetype("/System/Library/Fonts/Helvetica.ttc", n)
BG, INK = (255, 238, 208), (58, 42, 72)


def wifi_sheet():
    im = Image.new("RGB", (1000, 900), BG); d = ImageDraw.Draw(im)
    for k, t in enumerate(("Strong", "Weak", "Off")): d.text((300 + k * 240, 10), t, fill=INK, font=f(20))
    y = 50
    for name, fn in WIFI:
        d.text((16, y + 60), name, fill=INK, font=f(20)); h = 0
        for k, lev in enumerate((3, 1, 0)):
            p = x2(fn(lev)); im.paste(p, (270 + k * 240, y), p); h = p.height
        y += h + 40
    return im.crop((0, 0, 1000, y))


def main(shots):
    im = Image.new("RGB", (1000, 210), BG); d = ImageDraw.Draw(im)
    for k, (t, lev) in enumerate((("Strong", 3), ("Weak", 1), ("Off", 0))):
        p = x2(trimline(lev)); im.paste(p, (16 + k * 325, 60), p); d.text((140 + k * 325, 14), t, fill=INK, font=f(20))
    im.save(os.path.join(HERE, "mock_wifi.png"))
    im = Image.new("RGB", (620, 330), BG)
    for k, c in enumerate("ABC"):
        p = x2(fade(cat(c, .25, 10.17), PROP_FADE)); im.paste(p, (20 + k * 200, 40), p); ImageDraw.Draw(im).text((90 + k * 200, 10), c, fill=INK, font=f(20))
    im.save(os.path.join(HERE, "mock_cat.png"))


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "")
