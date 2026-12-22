"""The console pictures on the cartridges, signs and panels: one for every
console folder Onion and RedOnion ship. General shapes only, no logos.

Run: python3 design/theme/console_icons.py   (needs Pillow). Writes src/icons.c.
One pixel here is 2 on the screen. Wide ones are at most 24 x 16, tall ones 18 x 24.
Consoles whose box is a plain slab show their controller, which is easier to tell apart.
"""
import os
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
K = (30, 22, 32)


def sh(c, n): return tuple(max(0, min(255, v + n)) for v in c)


def canvas(w, h):
    im = Image.new("RGBA", (w, h)); return im, ImageDraw.Draw(im)


def body(w, h, col, r=2):
    im, d = canvas(w, h)
    d.rounded_rectangle([0, 0, w - 1, h - 1], r, fill=col, outline=K)
    d.line([1 + r, 1, w - 2 - r, 1], fill=sh(col, 34)); d.line([1 + r, h - 2, w - 2 - r, h - 2], fill=sh(col, -34))
    return im, d


def dpad(d, x, y, col): d.line([x, y + 1, x + 2, y + 1], fill=col); d.line([x + 1, y, x + 1, y + 2], fill=col)
def bigpad(d, x, y, col): d.rectangle([x, y + 2, x + 6, y + 4], fill=col); d.rectangle([x + 2, y, x + 4, y + 6], fill=col)
def dots(d, pts, col): d.point(pts, fill=col)
def dot2(d, x, y, col): d.rectangle([x, y, x + 1, y + 1], fill=col)


def screen(d, x0, y0, x1, y1, col, frame=None):
    if frame: d.rectangle([x0 - 1, y0 - 1, x1 + 1, y1 + 1], fill=frame)
    d.rectangle([x0, y0, x1, y1], fill=col)
    d.line([x0 + 1, y0 + 1, x0 + 3, y0 + 1], fill=sh(col, 60)); d.point([x0 + 1, y0 + 2], fill=sh(col, 60))


def disc(d, x, y, r=4):
    d.ellipse([x, y, x + 2 * r, y + 2 * r], fill=(214, 220, 236), outline=K)
    d.point([(x + 2, y + 2), (x + 3, y + 1)], fill=(150, 210, 240)); d.point([(x + 2 * r - 2, y + 2 * r - 2)], fill=(244, 190, 220))
    d.rectangle([x + r - 1, y + r - 1, x + r + 1, y + r + 1], fill=(90, 90, 110)); d.point([x + r, y + r], fill=(230, 232, 240))


# ---- handhelds ----
def tall(col, scr, frame, btn, pad=(52, 50, 62), r=2):
    im, d = body(15, 22, col, r); screen(d, 4, 4, 10, 9, scr, frame)
    dpad(d, 2, 13, pad); dot2(d, 11, 13, btn); dot2(d, 9, 15, btn)
    return im, d


def wide(col, scr, btn, frame=(24, 22, 34), r=4, w=24, h=15, sw=8):
    im, d = body(w, h, col, r); m = (w - sw) // 2
    screen(d, m, 4, m + sw - 1, h - 5, scr, frame); dpad(d, 3, h // 2 - 1, (24, 22, 34))
    dot2(d, w - 5, h // 2 + 1, btn); dot2(d, w - 4, h // 2 - 2, btn)
    return im, d


def gb():
    im, d = tall((214, 212, 200), (138, 164, 60), (96, 96, 112), (190, 52, 92))
    dots(d, [(9, 19), (11, 19), (10, 18), (12, 18)], (150, 148, 140)); d.line([4, 18, 6, 18], fill=(130, 130, 140)); return im
def gbc():
    im, d = tall((150, 92, 208), (96, 190, 176), (40, 34, 52), (240, 90, 110), r=3)
    dots(d, [(4, 11), (6, 11), (8, 11), (10, 11)], (250, 210, 90)); d.line([9, 19, 12, 19], fill=(104, 58, 156)); return im
def gba():
    im, d = canvas(24, 14); c = (92, 88, 196)
    d.rounded_rectangle([0, 2, 23, 12], 4, fill=c, outline=K); d.rounded_rectangle([4, 0, 19, 13], 2, fill=c, outline=K)
    d.rectangle([1, 5, 5, 9], fill=c); d.rectangle([18, 5, 22, 9], fill=c); d.line([6, 1, 17, 1], fill=sh(c, 44)); d.line([2, 4, 4, 3], fill=sh(c, 44))
    screen(d, 7, 3, 16, 9, (120, 200, 230), (34, 32, 50)); dpad(d, 2, 6, (30, 28, 46)); dots(d, [(21, 6), (20, 8)], (236, 230, 250)); d.line([9, 11, 14, 11], fill=sh(c, -40)); return im
def nds():
    im, d = canvas(20, 22); c = (226, 228, 238)
    d.rounded_rectangle([0, 0, 19, 10], 2, fill=c, outline=K); d.rounded_rectangle([0, 11, 19, 21], 2, fill=c, outline=K); d.rectangle([3, 9, 16, 12], fill=(150, 152, 172), outline=K)
    screen(d, 5, 2, 14, 7, (110, 180, 230), (50, 50, 66)); screen(d, 6, 14, 13, 19, (250, 206, 120), (50, 50, 66)); dpad(d, 1, 15, (60, 60, 78)); dots(d, [(17, 15), (17, 18), (16, 16)], (210, 70, 90)); return im
def gg():
    im, d = body(24, 15, (50, 50, 62), 4); screen(d, 8, 4, 15, 10, (90, 200, 160), (18, 18, 26)); d.ellipse([2, 5, 6, 9], fill=(20, 20, 28)); dpad(d, 3, 6, (110, 112, 130))
    dot2(d, 18, 8, (84, 144, 240)); dot2(d, 20, 5, (84, 144, 240)); dots(d, [(9, 12), (11, 12), (13, 12)], (220, 70, 70)); return im
def poke():
    im, d = body(16, 18, (108, 184, 232), 3); screen(d, 4, 4, 11, 9, (150, 166, 120), (42, 74, 106)); dpad(d, 3, 12, (42, 74, 106)); dot2(d, 10, 12, (250, 214, 90)); return im
def megaduck():
    im, d = tall((238, 230, 210), (72, 128, 118), (42, 58, 58), (232, 150, 60)); d.line([4, 19, 7, 19], fill=(180, 170, 150)); return im
def supervision():
    im, d = wide((92, 98, 116), (150, 170, 190), (226, 190, 70), h=16, sw=10); return im
def gw():
    im, d = body(24, 15, (214, 176, 92), 2); d.rectangle([6, 2, 17, 12], fill=(170, 60, 60)); screen(d, 8, 4, 15, 10, (216, 214, 190), K)
    d.ellipse([2, 7, 4, 9], fill=(200, 60, 60)); d.ellipse([19, 7, 21, 9], fill=(200, 60, 60)); d.rectangle([11, 7, 12, 9], fill=K); return im
def vb():
    im, d = canvas(24, 16); c = (196, 44, 48)
    d.rounded_rectangle([0, 0, 23, 9], 3, fill=c, outline=K); d.line([4, 1, 19, 1], fill=sh(c, 44)); d.rounded_rectangle([3, 3, 20, 7], 1, fill=(24, 20, 28)); d.rectangle([5, 4, 9, 6], fill=(240, 90, 80)); d.rectangle([14, 4, 18, 6], fill=(240, 90, 80))
    d.line([11, 10, 11, 12], fill=K); d.line([12, 10, 12, 12], fill=K); d.line([11, 12, 6, 15], fill=K); d.line([12, 12, 17, 15], fill=K); return im
def ngp():
    im, d = wide((60, 120, 200), (150, 210, 190), (232, 232, 240), h=16); d.ellipse([2, 6, 6, 10], fill=(24, 22, 34)); d.point([4, 8], fill=(140, 140, 160)); return im
def ws():
    im, d = body(24, 14, (96, 160, 216), 2); screen(d, 8, 3, 17, 10, (190, 214, 170), (40, 56, 80))
    for x, y in ((3, 3), (2, 4), (4, 4), (3, 5), (3, 8), (2, 9), (4, 9), (3, 10)): d.point([x, y], fill=(30, 44, 66))
    dot2(d, 20, 8, (240, 240, 246)); d.point([21, 6], fill=(240, 240, 246)); return im
def lynx():
    im, d = wide((54, 54, 66), (240, 170, 90), (230, 100, 50), h=14, r=3); d.line([2, 11, 6, 11], fill=(110, 110, 126)); d.line([17, 11, 21, 11], fill=(110, 110, 126)); return im


# ---- controllers ----
def nes():
    im, d = canvas(24, 12)
    d.rectangle([0, 0, 23, 11], fill=(218, 216, 212), outline=K); d.line([1, 1, 22, 1], fill=(250, 248, 242)); d.rectangle([2, 3, 21, 9], fill=(44, 42, 52))
    dpad(d, 3, 5, (206, 204, 204)); d.point([4, 6], fill=(120, 118, 126))
    d.rectangle([8, 4, 13, 5], fill=(150, 148, 154)); d.rectangle([8, 7, 13, 8], fill=(214, 212, 208)); d.line([9, 7, 9, 7], fill=K); d.line([12, 7, 12, 7], fill=K)
    d.rectangle([15, 5, 20, 8], fill=(214, 212, 208)); dot2(d, 15, 6, (226, 48, 48)); dot2(d, 19, 6, (226, 48, 48)); d.rectangle([17, 5, 18, 8], fill=(44, 42, 52)); return im
def snes():
    im, d = canvas(24, 13); c = (216, 216, 228)
    d.ellipse([0, 0, 11, 11], fill=c, outline=K); d.ellipse([12, 0, 23, 11], fill=c, outline=K); d.rectangle([6, 0, 17, 8], fill=c); d.line([6, 0, 17, 0], fill=K); d.line([9, 9, 14, 9], fill=K)
    d.line([4, 1, 19, 1], fill=(248, 248, 252)); d.ellipse([13, 1, 22, 10], fill=(150, 148, 170)); dpad(d, 4, 4, (54, 50, 66)); d.point([5, 5], fill=(120, 116, 134))
    dot2(d, 17, 2, (74, 124, 224)); dot2(d, 17, 8, (246, 206, 70)); dot2(d, 14, 5, (74, 186, 104)); dot2(d, 20, 5, (228, 64, 72)); d.point([(10, 6), (9, 7), (12, 6), (11, 7)], fill=(96, 92, 112)); return im.crop(im.getbbox())
def genesis():
    im, d = canvas(24, 14); c = (52, 52, 64)
    d.polygon([(3, 1), (20, 1), (23, 5), (22, 11), (19, 13), (15, 10), (8, 10), (4, 13), (1, 11), (0, 5)], fill=c, outline=K); d.line([5, 2, 18, 2], fill=(116, 118, 138))
    d.ellipse([2, 3, 8, 9], fill=(28, 28, 38)); dpad(d, 4, 5, (170, 172, 190)); d.rectangle([10, 4, 13, 4], fill=(230, 60, 56))
    for x, y in ((14, 7), (17, 6), (20, 5)): dot2(d, x - (x == 20), y, (190, 192, 208))
    return im
def psx():
    im, d = canvas(24, 16); c = (188, 190, 202)
    d.polygon([(3, 1), (8, 1), (10, 3), (13, 3), (15, 1), (20, 1), (23, 6), (23, 13), (20, 15), (18, 14), (15, 10), (8, 10), (5, 14), (3, 15), (0, 13), (0, 6)], fill=c, outline=K); d.line([4, 2, 7, 2], fill=(232, 234, 242)); d.line([16, 2, 19, 2], fill=(232, 234, 242))
    d.rectangle([3, 5, 7, 7], fill=(70, 70, 86)); d.rectangle([4, 4, 6, 8], fill=(70, 70, 86)); d.point([(5, 6)], fill=c)
    d.point([(18, 4)], fill=(60, 170, 120)); d.point([(20, 6)], fill=(222, 70, 80)); d.point([(18, 8)], fill=(74, 120, 220)); d.point([(16, 6)], fill=(226, 120, 180)); d.line([10, 6, 11, 6], fill=(90, 90, 108)); d.point([13, 6], fill=(90, 90, 108)); return im
def mastersys():
    im, d = canvas(24, 12); d.rounded_rectangle([0, 0, 23, 11], 1, fill=(48, 48, 58), outline=K); d.line([2, 1, 21, 1], fill=(104, 104, 120)); d.rectangle([2, 3, 8, 9], fill=(24, 22, 32)); d.rectangle([4, 5, 6, 7], fill=(130, 130, 148)); d.line([10, 3, 21, 3], fill=(224, 60, 60))
    for x in (12, 17): d.rectangle([x, 5, x + 3, 8], fill=(206, 206, 216)); d.point([x, 5], fill=(48, 48, 58))
    return im
def saturn():
    im, d = canvas(24, 14); c = (74, 74, 90)
    d.polygon([(3, 1), (20, 1), (23, 5), (22, 11), (19, 13), (15, 10), (8, 10), (4, 13), (1, 11), (0, 5)], fill=c, outline=K); d.line([5, 2, 18, 2], fill=(140, 142, 162)); d.ellipse([2, 3, 8, 9], fill=(40, 40, 54)); dpad(d, 4, 5, (190, 192, 210)); d.line([10, 7, 12, 7], fill=(150, 152, 176))
    for x, y in ((14, 7), (17, 6), (20, 5)): d.point([(x, y), (x, y + 1)], fill=(110, 170, 240)); d.point([x, y - 2], fill=(214, 216, 230))
    return im
def pce():
    im, d = canvas(24, 12); c = (240, 240, 240); d.rounded_rectangle([0, 0, 23, 11], 2, fill=c, outline=K); d.line([2, 10, 21, 10], fill=(200, 200, 208)); d.rectangle([2, 3, 8, 8], fill=(60, 60, 72)); dpad(d, 4, 4, (220, 220, 226)); d.rectangle([10, 7, 13, 7], fill=(110, 110, 124)); d.line([10, 3, 21, 3], fill=(232, 90, 60))
    for x in (15, 19): dot2(d, x, 6, (60, 60, 72))
    return im
def joystick(base, stick, btn, strip=None):
    im, d = canvas(18, 20); d.rectangle([7, 2, 10, 11], fill=stick, outline=K); d.rounded_rectangle([5, 0, 12, 5], 2, fill=stick, outline=K); d.line([7, 1, 9, 1], fill=sh(stick, 70))
    d.rounded_rectangle([0, 10, 17, 19], 2, fill=base, outline=K); d.line([2, 11, 15, 11], fill=sh(base, 40)); d.ellipse([5, 10, 12, 14], fill=sh(base, -26), outline=K); d.rectangle([7, 8, 10, 11], fill=stick); d.line([6, 8, 6, 11], fill=K); d.line([11, 8, 11, 11], fill=K); dot2(d, 2, 13, btn)
    if strip: d.rectangle([1, 16, 16, 17], fill=strip)
    return im
def keypad(col, face, knob, side=None):
    im, d = canvas(12, 23); d.rounded_rectangle([0, 0, 11, 22], 2, fill=col, outline=K); d.line([2, 1, 9, 1], fill=sh(col, 44)); d.ellipse([2, 2, 9, 9], fill=knob, outline=K); d.point([(5, 4), (4, 4)], fill=sh(knob, 60))
    for y in (12, 15, 18):
        for x in (2, 5, 8): d.rectangle([x, y, x + 1, y + 1], fill=face)
    if side: d.line([1, 5, 1, 9], fill=side); d.line([10, 5, 10, 9], fill=side)
    return im


# ---- boxes, cartridges, discs ----
def cart(col, label, stripe, notch=False):
    im, d = body(18, 20, col, 2)
    for y in (3, 5): d.line([4, y, 13, y], fill=sh(col, -30))
    d.rectangle([3, 8, 14, 16], fill=label, outline=K); d.rectangle([4, 10, 13, 11], fill=stripe[0]); d.rectangle([4, 13, 13, 14], fill=stripe[1])
    if notch: d.rectangle([5, 18, 12, 19], fill=(214, 180, 90)); d.line([4, 18, 4, 19], fill=K); d.line([13, 18, 13, 19], fill=K)
    return im
def slab(col, h=14, slot=True, wood=None, led=(230, 70, 60), top=None):
    im, d = body(24, h, col, 1)
    if top: d.rectangle([1, 1, 22, h // 2], fill=top)
    if slot: d.rectangle([5, 3, 18, 4], fill=(14, 12, 18))
    if wood: d.rectangle([1, h - 5, 22, h - 2], fill=wood); d.line([2, h - 4, 9, h - 4], fill=sh(wood, -28)); d.line([12, h - 3, 20, h - 3], fill=sh(wood, -28))
    d.point([20, h - 6], fill=led); return im, d
def lidbox(col, lid, dcol=None):
    im, d = canvas(24, 16); d.rounded_rectangle([0, 5, 23, 15], 2, fill=col, outline=K); d.line([3, 6, 13, 6], fill=sh(col, 40)); d.line([3, 11, 12, 11], fill=sh(col, -50)); d.point([(3, 13)], fill=(100, 220, 120)); d.point([(5, 13)], fill=(240, 80, 60)); d.rectangle([2, 8, 9, 9], fill=lid)
    disc(d, 13, 0, 5); d.line([12, 12, 21, 12], fill=sh(col, -50)); return im
def segacd():
    im, d = canvas(24, 16); c = (54, 56, 70)
    d.rounded_rectangle([0, 7, 23, 15], 2, fill=c, outline=K); d.line([3, 8, 12, 8], fill=(104, 106, 126)); d.line([3, 11, 12, 11], fill=(16, 14, 20)); d.rectangle([3, 13, 4, 13], fill=(240, 80, 60)); d.rectangle([6, 13, 7, 13], fill=(100, 220, 120)); disc(d, 12, 0, 5); return im
def fds():
    im, d = body(18, 20, (226, 180, 60), 1); d.rectangle([3, 2, 14, 10], fill=(250, 244, 226), outline=K); d.line([5, 5, 12, 5], fill=(200, 60, 60)); d.line([5, 7, 10, 7], fill=(150, 144, 150)); d.rectangle([5, 14, 12, 18], fill=(90, 88, 104), outline=K); d.rectangle([7, 15, 8, 17], fill=(30, 26, 36)); return im
def x32():
    im, d = canvas(24, 16); d.rounded_rectangle([0, 9, 23, 15], 2, fill=(46, 46, 56), outline=K); d.rounded_rectangle([3, 0, 20, 11], 4, fill=(66, 66, 80), outline=K); d.line([7, 1, 16, 1], fill=(130, 130, 150)); d.rectangle([7, 4, 16, 5], fill=(14, 12, 18)); d.line([8, 8, 15, 8], fill=(240, 180, 50)); d.point([20, 12], fill=(230, 70, 60)); return im
def sgfx():
    im, d = slab((60, 62, 76), 14); d.rectangle([2, 7, 21, 9], fill=(150, 152, 168)); d.line([4, 8, 19, 8], fill=(80, 160, 224)); return im
def satellaview():
    im, d = canvas(22, 17); d.line([9, 8, 9, 11], fill=K); d.line([10, 8, 10, 11], fill=K)
    d.pieslice([3, -6, 17, 8], 20, 200, fill=(226, 228, 238), outline=K); d.line([6, 4, 11, 6], fill=(176, 178, 196)); d.line([10, 1, 15, -2], fill=K); d.rectangle([13, 0, 14, 1], fill=(230, 70, 80))
    d.rounded_rectangle([0, 11, 21, 16], 1, fill=(120, 118, 144), outline=K); d.point([(18, 14)], fill=(110, 230, 130)); d.line([3, 14, 11, 14], fill=(60, 58, 80)); return im
def cab(main, dark, marquee, trim, stripe):
    im, d = canvas(18, 24)
    d.rounded_rectangle([1, 0, 16, 6], 1, fill=marquee, outline=K); d.line([3, 2, 14, 2], fill=sh(marquee, 60)); d.line([4, 4, 13, 4], fill=trim); d.rectangle([2, 6, 15, 14], fill=main, outline=K); screen(d, 5, 8, 12, 12, (80, 170, 220), (20, 16, 28))
    d.polygon([(2, 14), (15, 14), (17, 18), (0, 18)], fill=(240, 236, 228), outline=K); d.line([4, 13, 4, 16], fill=K); d.point([(4, 13)], fill=(230, 60, 60)); d.point([(9, 16)], fill=(70, 160, 90)); d.point([(11, 16)], fill=(240, 180, 50)); d.point([(13, 16)], fill=(74, 120, 220))
    d.rectangle([2, 18, 15, 23], fill=main, outline=K); d.rectangle([6, 20, 11, 22], fill=dark); d.point([(8, 21), (9, 21)], fill=(250, 210, 90)); d.line([3, 19, 3, 22], fill=stripe); return im


# ---- computers ----
def computer(col, keys, monitor=None, scr=None, stripe=None):
    if not monitor:
        im, d = canvas(24, 13); d.polygon([(2, 0), (21, 0), (23, 4), (23, 12), (0, 12), (0, 4)], fill=col, outline=K); d.line([3, 1, 20, 1], fill=sh(col, 36)); y0 = 4
    else:
        im, d = canvas(24, 20); d.rounded_rectangle([4, 0, 19, 12], 1, fill=monitor, outline=K); d.line([6, 1, 17, 1], fill=sh(monitor, 36)); screen(d, 7, 3, 16, 9, scr, K); d.polygon([(2, 13), (21, 13), (23, 19), (0, 19)], fill=col, outline=K); y0 = 15
    for r in range(3 if not monitor else 2):
        for x in range(3 + r % 2, 20, 2): d.point([x, y0 + r * 2], fill=keys)
    if not monitor: d.line([7, 10, 16, 10], fill=keys)
    if stripe:
        for i, c in enumerate(stripe): d.line([19 + i % 1, 2, 19, 2], fill=c); d.point([(17 + i, 9 - i % 2)], fill=c)
    return im
def vectrex():
    im, d = body(17, 23, (48, 48, 58), 1); screen(d, 3, 3, 13, 14, (14, 22, 30), (20, 18, 26)); d.polygon([(8, 5), (11, 11), (8, 9), (5, 11)], outline=(150, 236, 255)); d.rectangle([2, 17, 14, 20], fill=(90, 90, 106)); d.point([(4, 18), (4, 19)], fill=K); dots(d, [(8, 19), (10, 19), (12, 19)], (230, 90, 70)); return im
def pico():
    im = cart((40, 56, 110), (255, 244, 232), ((255, 0, 77), (41, 173, 255)), True); d = ImageDraw.Draw(im); d.rectangle([4, 9, 13, 15], fill=(255, 244, 232))
    for i, c in enumerate(((255, 0, 77), (255, 163, 0), (255, 236, 39), (0, 228, 54), (41, 173, 255))): d.rectangle([4 + i * 2, 10, 5 + i * 2, 14], fill=c)
    return im
def tic():
    im = cart((51, 60, 87), (26, 28, 44), ((26, 28, 44), (26, 28, 44)), True); d = ImageDraw.Draw(im)
    for i, c in enumerate(((177, 62, 83), (255, 205, 117), (56, 183, 100), (65, 166, 246))): d.rectangle([4 + (i % 2) * 5, 9 + (i // 2) * 4, 8 + (i % 2) * 5, 11 + (i // 2) * 4], fill=c)
    return im
def scumm():
    return computer((226, 220, 200), (150, 144, 130), (214, 206, 186), (74, 44, 110))


W = (224, 218, 200)
ICONS = {
    "GB": gb, "GBC": gbc, "GBA": gba, "NDS": nds, "GG": gg, "FC": nes, "SFC": snes, "MD": genesis, "SEGACD": segacd, "PSX": psx, "PICO": pico,
    "NEOGEO": lambda: cab((206, 48, 48), (120, 24, 34), (250, 202, 70), (206, 48, 48), (250, 202, 70)),
    "ARCADE": lambda: cab((52, 108, 220), (26, 52, 130), (250, 202, 70), (52, 108, 220), (120, 180, 255)),
    "PORTS": lambda: computer((196, 206, 196), (90, 104, 96), (84, 150, 98), (244, 242, 224)),
    "SGB": lambda: cart((142, 140, 156), (138, 164, 60), ((74, 100, 40), (190, 206, 120))), "POKE": poke, "MEGADUCK": megaduck, "SUPERVISION": supervision, "GW": gw, "VB": vb, "NGP": ngp, "WS": ws, "LYNX": lynx,
    "FDS": fds, "MS": mastersys, "SATELLAVIEW": satellaview, "SUFAMI": lambda: cart((232, 208, 144), (244, 240, 228), ((224, 90, 110), (90, 150, 220))),
    "THIRTYTWOX": x32, "PCE": pce, "PCECD": lambda: lidbox((234, 234, 238), (74, 74, 90)), "SGFX": sgfx, "SATURN": saturn,
    "CPS1": lambda: cab((232, 192, 48), (150, 104, 20), (206, 48, 48), (255, 240, 200), (255, 236, 150)), "CPS2": lambda: cab((116, 68, 190), (60, 30, 110), (90, 220, 250), (60, 40, 120), (190, 150, 250)), "CPS3": lambda: cab((66, 66, 80), (30, 28, 40), (60, 206, 166), (30, 60, 60), (60, 206, 166)),
    "NEOCD": lambda: lidbox((56, 56, 68), (212, 172, 74)),
    "ATARI": lambda: joystick((74, 68, 74), (104, 98, 108), (230, 70, 50), (176, 116, 64)), "SEVENTYEIGHTHUNDRED": lambda: slab((52, 52, 62), 14, wood=(150, 152, 166))[0],
    "FIFTYTWOHUNDRED": lambda: keypad((52, 52, 62), (206, 206, 216), (30, 28, 36), (230, 110, 50)), "INTELLIVISION": lambda: keypad((112, 74, 48), (236, 216, 170), (220, 176, 84)), "COLECO": lambda: keypad((46, 46, 56), (220, 222, 232), (90, 200, 232)),
    "ODYSSEY": lambda: joystick((190, 192, 204), (48, 48, 58), (230, 70, 50)), "VIDEOPAC": lambda: joystick((84, 86, 102), (214, 216, 226), (138, 232, 255)), "FAIRCHILD": lambda: slab((48, 44, 46), 14, wood=(152, 100, 54), led=(250, 210, 90))[0],
    "SEGASGONE": lambda: joystick((56, 56, 66), (206, 206, 216), (230, 64, 56)), "GAMETANK": lambda: cart((74, 112, 192), (250, 240, 214), ((242, 194, 48), (74, 112, 192))), "VECTREX": vectrex,
    "COMMODORE": lambda: computer((160, 142, 112), (74, 58, 42), stripe=((210, 70, 60), (240, 180, 60), (80, 170, 90), (70, 120, 210))), "VIC20": lambda: computer((236, 228, 208), (104, 80, 60)), "ZXS": lambda: computer((50, 50, 60), (180, 182, 198), stripe=((226, 60, 60), (246, 210, 70), (80, 190, 100), (80, 180, 230))),
    "CPC": lambda: computer((62, 62, 74), (120, 176, 236), (62, 62, 74), (60, 80, 200)), "MSX": lambda: computer((70, 74, 96), (220, 222, 234)), "AMIGA": lambda: computer(W, (140, 132, 116), W, (80, 140, 220)),
    "DOS": lambda: computer(W, (140, 134, 120), W, (24, 60, 40)), "SCUMMVM": scumm, "TIC": tic,
}


def write_icons():
    runs, heads = [], []
    for name, fn in ICONS.items():
        im = fn(); first = len(runs); px = im.load()
        for y in range(im.height):
            x = 0
            while x < im.width:
                if not px[x, y][3]: x += 1; continue
                n = 1
                while x + n < im.width and px[x + n, y] == px[x, y]: n += 1
                runs.append((x, y, n, "0x%02X%02X%02X" % px[x, y][:3])); x += n
        heads.append('    {"%s", %d, %d, %d, %d},' % (name, im.width, im.height, first, len(runs) - first))
    with open(os.path.join(ROOT, "src", "icons.c"), "w") as f:
        f.write("/* Made by design/theme/console_icons.py. Don't edit by hand. */\n#include \"icons.h\"\n\nconst IconRun icon_runs[] = {\n")
        for i in range(0, len(runs), 6): f.write("    " + " ".join("{%d,%d,%d,%s}," % r for r in runs[i:i + 6]) + "\n")
        f.write("};\n\nconst IconArt icon_art[] = {\n" + "\n".join(heads) + "\n    {0, 0, 0, 0, 0},\n};\n")
    print("icons:", len(ICONS), "runs:", len(runs))


def sheet(path, z=6):
    cols = 10; im = Image.new("RGB", (cols * 26 * z, ((len(ICONS) + cols - 1) // cols) * 32 * z), (150, 190, 220)); d = ImageDraw.Draw(im)
    for k, (n, fn) in enumerate(ICONS.items()):
        i = fn(); i = i.resize((i.width * z, i.height * z), 0); x, y = (k % cols) * 26 * z + 6, (k // cols) * 32 * z + 6
        im.paste(i, (x, y), i); d.text((x, y + 25 * z), n, fill=K)
    im.save(path)


if __name__ == "__main__":
    write_icons()
    import sys
    if len(sys.argv) > 1: sheet(sys.argv[1])
