"""Recent games pile: five things to stand on, each 16 half-px (32 px) higher than the last.

Half-size pixels, about 5 half-px to a real centimetre (the CRT is about 35 cm tall, the can 13).
Standing tops: truck deck 24, cube 40, jar 56, books 72, robot head 88.
Run: python3 design/theme/pile.py   (needs Pillow). Writes pile.png.
"""
import os, random
from PIL import Image, ImageDraw
from crt import HERE, ROOT, GROUND, OUT, text, shade, desk
import can as C

os.chdir(os.path.join(ROOT, "design", "character"))
import anim as a

TOPS = [24, 40, 56, 72, 88]
CREAM = (250, 242, 222)


def block(d, x0, y0, x1, y1, col, r=0, lit=True):
    d.rounded_rectangle([x0, y0, x1, y1], r, fill=col, outline=OUT)
    if lit: d.line([x0 + 1 + r // 2, y0 + 1, x1 - 1 - r // 2, y0 + 1], fill=shade(col, 30))
    d.rectangle([x1 - 3, y0 + 1 + r // 2, x1 - 1, y1 - 1 - r // 2], fill=shade(col, -35))


def label(im, x, y, s, col, k=1):
    t = Image.new("RGBA", (len(s) * 6, 8)); text(ImageDraw.Draw(t), 0, 0, s, col)
    if k > 1: t = t.resize((t.width * k, t.height * k), Image.NEAREST)
    im.alpha_composite(t, (x, y))
    return t.width


# ---------- 1. flatbed truck, facing right, you stand on the deck ----------
def truck(im, d, x0):
    red, dark = (226, 92, 78), (60, 50, 70)
    deck = GROUND - TOPS[0]
    # chassis rail under everything
    d.rectangle([x0 + 2, GROUND - 12, x0 + 78, GROUND - 8], fill=dark, outline=OUT)
    # flat wooden deck, no sides, with stake pockets along its edge
    block(d, x0, deck, x0 + 51, deck + 4, (196, 140, 90))
    d.rectangle([x0 + 1, deck + 5, x0 + 51, GROUND - 12], fill=(170, 70, 64), outline=OUT)    # side skirt down to the frame
    for px in range(x0 + 5, x0 + 48, 8):
        d.rectangle([px, deck + 5, px + 2, deck + 7], fill=dark)
    d.line([x0 + 1, deck + 2, x0 + 49, deck + 2], fill=(170, 116, 72))
    # headboard rack behind the cab
    d.rectangle([x0 + 46, deck - 6, x0 + 49, deck], fill=(190, 190, 205), outline=OUT)
    # cab
    cab_top = GROUND - 32
    d.polygon([(x0 + 50, GROUND - 8), (x0 + 50, cab_top), (x0 + 64, cab_top), (x0 + 70, GROUND - 19),
               (x0 + 80, GROUND - 18), (x0 + 81, GROUND - 8)], fill=red, outline=OUT)
    d.line([x0 + 51, cab_top + 1, x0 + 63, cab_top + 1], fill=shade(red, 35))
    d.polygon([(x0 + 54, cab_top + 3), (x0 + 63, cab_top + 3), (x0 + 67, GROUND - 20), (x0 + 54, GROUND - 20)],
              fill=(170, 220, 240), outline=OUT)                                   # window
    d.line([x0 + 56, cab_top + 4, x0 + 59, cab_top + 4], fill=(240, 250, 255))
    d.rectangle([x0 + 52, GROUND - 19, x0 + 68, GROUND - 9], outline=shade(red, -60))  # door
    d.rectangle([x0 + 55, GROUND - 17, x0 + 58, GROUND - 16], fill=(190, 190, 205))   # handle
    d.rectangle([x0 + 77, GROUND - 16, x0 + 80, GROUND - 13], fill=(255, 236, 150), outline=OUT)  # light
    d.rectangle([x0 + 78, GROUND - 10, x0 + 83, GROUND - 7], fill=(190, 190, 205), outline=OUT)   # bumper
    for wx in (x0 + 14, x0 + 66):
        d.ellipse([wx - 8, GROUND - 15, wx + 8, GROUND], fill=dark, outline=OUT)
        d.ellipse([wx - 4, GROUND - 11, wx + 3, GROUND - 4], fill=(200, 200, 210), outline=OUT)
        d.point([wx - 1, GROUND - 8], fill=dark)
    return x0 + 2, x0 + 44, x0 + 84


# ---------- 2. shape-sorter cube with a real hole ----------
def cube(im, d, x0):
    wood = (220, 168, 106)
    top = GROUND - TOPS[1]
    see_xy = (x0 + 19, top + 19); im._see = im.getpixel(see_xy)
    block(d, x0, top, x0 + 40, GROUND, wood, 2)
    for gy, gx in ((top + 6, 6), (top + 33, 4)):
        d.line([x0 + gx, gy, x0 + 30, gy], fill=shade(wood, -22))
    d.arc([x0 + 26, top + 26, x0 + 34, top + 34], 180, 300, fill=shade(wood, -28))  # a knot
    cx, cy, r = x0 + 19, top + 19, 10
    d.ellipse([cx - r - 1, cy - r - 1, cx + r + 1, cy + r + 1], fill=shade(wood, 30))  # bevelled rim
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(120, 80, 48), outline=OUT)       # inner wall, shaded
    d.chord([cx - r + 1, cy - r + 1, cx + r - 1, cy + r - 1], 0, 180, fill=(176, 124, 76))   # lower wall catches light
    see = im._see                                                         # the wall behind the cube
    d.ellipse([cx - r + 3, cy - r + 2, cx + r - 2, cy + r - 3], fill=see)                # through to the back
    d.arc([cx - r + 3, cy - r + 2, cx + r - 2, cy + r - 3], 180, 300, fill=(120, 80, 48))
    d.arc([cx - r - 1, cy - r - 1, cx + r + 1, cy + r + 1], 200, 340, fill=shade(wood, -45))
    return x0 + 2, x0 + 37, x0 + 41


# ---------- 3. jar of marbles, piled loose ----------
def jar(im, d, x0):
    top = GROUND - TOPS[2]
    w = 40
    glass_in = (214, 232, 238)
    d.rounded_rectangle([x0, top + 7, x0 + w, GROUND], 6, fill=glass_in, outline=OUT)
    rnd = random.Random(7)
    cols = [(230, 80, 80), (90, 160, 230), (250, 200, 70), (110, 190, 110), (200, 110, 220), (250, 140, 60), (240, 240, 245)]
    balls = []
    level = GROUND - 2
    while level > top + 22:                     # loose rows, jittered, overlapping
        x = x0 + 3 + rnd.randint(0, 3)
        while x < x0 + w - 5:
            r = rnd.choice((3, 3, 4, 4, 5))
            balls.append((x + r, level - r + rnd.randint(-1, 1), r, rnd.choice(cols), rnd.random() < 0.45))
            x += 2 * r - rnd.randint(1, 3)
        level -= rnd.randint(5, 7)
    # back layer first, dimmer, then front
    for back in (True, False):
        for bx, by, r, col, is_back in balls:
            if is_back != back: continue
            c = shade(col, -45) if back else col
            if bx + r > x0 + w - 2: bx = x0 + w - 2 - r
            d.ellipse([bx - r, by - r, bx + r, by + r], fill=c, outline=shade(c, -70))
            if not back:
                d.point([bx - r // 2, by - r // 2], fill=(255, 255, 255))
                if r > 3: d.arc([bx - r + 1, by - r + 1, bx + r - 1, by + r - 1], 20, 80, fill=shade(c, -35))
    # glass: shine strips and the edge again on top
    d.rectangle([x0 + 4, top + 12, x0 + 5, GROUND - 6], fill=(255, 255, 255))
    d.rectangle([x0 + 8, top + 12, x0 + 8, top + 20], fill=(255, 255, 255))
    d.rectangle([x0 + w - 4, top + 12, x0 + w - 2, GROUND - 4], fill=(170, 196, 206))
    d.rounded_rectangle([x0, top + 7, x0 + w, GROUND], 6, outline=OUT)
    d.rectangle([x0 + 3, top + 5, x0 + w - 3, top + 8], fill=glass_in, outline=OUT)       # neck
    block(d, x0 + 1, top, x0 + w - 1, top + 5, (196, 196, 210), 1)                         # lid
    for x in range(x0 + 4, x0 + w - 3, 3):
        d.line([x, top + 2, x, top + 4], fill=(150, 150, 168))
    return x0 + 2, x0 + w - 2, x0 + w + 1


# ---------- 4. three books on their sides, spines out, and a cassette ----------
BOOKS = [  # colour, title, title colour, length, thickness, x shift
    ((44, 52, 96), "VOL 1", (232, 196, 100), 74, 24, 0),
    ((44, 52, 96), "VOL 2", (232, 196, 100), 74, 24, 4),
    ((104, 30, 40), "DRACULA", (232, 196, 100), 76, 24, -2),
]


def book(im, d, x0, y1, col, title, tcol, ln, th):
    y0 = y1 - th
    pages_w = 8
    # page block on the right end, covers sticking out a pixel top and bottom
    d.rectangle([x0 + ln - pages_w, y0 + 3, x0 + ln - 1, y1 - 3], fill=CREAM, outline=OUT)
    for py in range(y0 + 5, y1 - 4, 2):
        d.line([x0 + ln - pages_w + 1, py, x0 + ln - 2, py], fill=(222, 210, 186))
    for cy0 in (y0, y1 - 3):                                     # front and back covers reach past the pages
        d.rectangle([x0 + ln - pages_w - 2, cy0, x0 + ln + 1, cy0 + 3], fill=shade(col, -18), outline=OUT)
    # spine, rounded a little
    d.rounded_rectangle([x0, y0, x0 + ln - pages_w + 1, y1], 2, fill=col, outline=OUT)
    d.line([x0 + 2, y0 + 1, x0 + ln - pages_w - 2, y0 + 1], fill=shade(col, 35))
    d.line([x0 + 2, y1 - 2, x0 + ln - pages_w - 2, y1 - 2], fill=shade(col, -30))
    for bx in (x0 + 6, x0 + 9, x0 + ln - pages_w - 9, x0 + ln - pages_w - 6):   # gold bands
        d.line([bx, y0 + 2, bx, y1 - 3], fill=shade(tcol, -30))
    tw = len(title) * 6 - 1
    label(im, x0 + (ln - pages_w - tw) // 2, y0 + (th - 7) // 2, title, tcol)


def books(im, d, x0):
    y = GROUND
    for col, title, tcol, ln, th, dx in BOOKS:
        book(im, d, x0 + dx, y, col, title, tcol, ln, th)
        y -= th
    return x0 + 4, x0 + 64, x0 + 80


# ---------- 5. wind-up tin robot ----------
def robot(im, d, x0):
    tin, dark = (150, 196, 214), (60, 50, 70)
    top = GROUND - TOPS[4]
    # feet and legs
    for lx in (x0 + 8, x0 + 24):
        block(d, lx - 2, GROUND - 5, lx + 10, GROUND, shade(tin, -40), 1)
        block(d, lx, GROUND - 22, lx + 8, GROUND - 5, shade(tin, -15))
        for ry in (GROUND - 18, GROUND - 12):
            d.line([lx + 1, ry, lx + 6, ry], fill=shade(tin, -45))
    # body with a chest dial and rivets
    block(d, x0 + 2, GROUND - 54, x0 + 40, GROUND - 22, tin, 3)
    for rx in (x0 + 5, x0 + 36):
        for ry in (GROUND - 50, GROUND - 27):
            d.point([rx, ry], fill=shade(tin, -60))
    d.rectangle([x0 + 9, GROUND - 47, x0 + 31, GROUND - 32], fill=(250, 220, 120), outline=OUT)
    for i, c in enumerate([(220, 90, 80), (110, 190, 110), (90, 150, 230)]):
        d.rectangle([x0 + 12 + i * 6, GROUND - 43, x0 + 15 + i * 6, GROUND - 36], fill=c, outline=OUT)
    d.rectangle([x0 + 10, GROUND - 30, x0 + 30, GROUND - 28], fill=shade(tin, -40))   # grille
    # wind-up key on its side (behind the body), and two arms with claw hands
    d.rectangle([x0 - 6, GROUND - 42, x0 + 2, GROUND - 40], fill=(214, 180, 90), outline=OUT)
    for sx in (-1, 1):
        ax = x0 - 5 if sx < 0 else x0 + 40
        block(d, ax, GROUND - 52, ax + 7, GROUND - 34, shade(tin, -20), 2)
        d.rectangle([ax, GROUND - 34, ax + 7, GROUND - 29], fill=dark, outline=OUT)          # claw
        d.rectangle([ax + 3, GROUND - 31, ax + 4, GROUND - 29], fill=OUT)
    # neck and head
    d.rectangle([x0 + 15, GROUND - 58, x0 + 27, GROUND - 54], fill=shade(tin, -40), outline=OUT)
    block(d, x0 + 1, top, x0 + 41, GROUND - 58, tin, 4)
    for ex in (x0 + 12, x0 + 30):
        d.ellipse([ex - 5, top + 7, ex + 5, top + 17], fill=(255, 250, 230), outline=OUT)
        d.ellipse([ex - 2, top + 10, ex + 2, top + 14], fill=OUT)
    d.rectangle([x0 + 11, top + 21, x0 + 31, top + 25], fill=dark, outline=OUT)
    for tx in range(x0 + 14, x0 + 30, 4):
        d.line([tx, top + 22, tx, top + 24], fill=(220, 220, 230))
    for sx, ex in ((x0 - 3, x0 + 1), (x0 + 41, x0 + 45)):   # ear bolts
        d.rectangle([sx, top + 9, ex, top + 16], fill=(214, 180, 90), outline=OUT)
    # antenna on the side, so the top stays flat
    d.line([x0 + 38, top, x0 + 44, top - 8], fill=OUT)
    d.ellipse([x0 + 42, top - 12, x0 + 48, top - 6], fill=(230, 80, 80), outline=OUT)
    return x0 + 3, x0 + 39, x0 + 46


# ---------- 6. alphabet blocks ----------
def abc(im, d, x0, y1, letter, face, side, ink):
    s = 26
    d.polygon([(x0 + s, y1 - s), (x0 + s + 6, y1 - s - 4), (x0 + s + 6, y1 - 4), (x0 + s, y1)], fill=side, outline=OUT)
    d.polygon([(x0, y1 - s), (x0 + 6, y1 - s - 4), (x0 + s + 6, y1 - s - 4), (x0 + s, y1 - s)], fill=shade(face, 25), outline=OUT)
    d.rectangle([x0, y1 - s, x0 + s, y1], fill=face, outline=OUT)
    d.rectangle([x0 + 3, y1 - s + 3, x0 + s - 3, y1 - 3], outline=shade(face, -40))   # raised border
    d.line([x0 + 4, y1 - s + 4, x0 + s - 4, y1 - s + 4], fill=shade(face, 30))
    t = Image.new("RGBA", (6, 8)); text(ImageDraw.Draw(t), 0, 0, letter, ink)
    t = t.resize((10, 14), Image.NEAREST) if False else t.resize((12, 16), Image.NEAREST)
    sh = Image.new("RGBA", t.size, (0, 0, 0, 0)); sh.paste(shade(ink, -80) + (255,), (0, 0), t)
    im.alpha_composite(sh, (x0 + 8, y1 - s + 6))
    im.alpha_composite(t, (x0 + 7, y1 - s + 5))


def main():
    im = Image.new("RGBA", (560, 240))
    bg = Image.new("RGBA", (320, 240)); desk(ImageDraw.Draw(bg))
    im.paste(bg, (0, 0)); im.paste(bg, (240, 0))
    d = ImageDraw.Draw(im)
    # the can at the left, for size
    C.can(im, 30, (120, 80, 160), (255, 214, 90), (30, 0), 0, C.rise_band)
    x = 70
    stands = []
    for fn in (truck, cube, jar, books):
        l, r, edge = fn(im, d, x); stands.append((l + r) // 2); x = edge + 4
    # blocks behind the right end, then the robot in front of them
    abc(im, d, x + 36, GROUND, "A", (240, 96, 84), (190, 64, 60), (255, 246, 220))
    abc(im, d, x + 40, GROUND - 27, "B", (90, 150, 220), (60, 100, 170), (255, 220, 100))
    l, r, edge = robot(im, d, x + 2); stands.append((l + r) // 2)
    hero = a.standing()
    for i in (0, 2, 4):
        im.alpha_composite(hero, (stands[i] - a.CX, GROUND - TOPS[i] - a.G - 1))
    out = im.crop((0, 70, 540, 240))
    out.resize((out.width * 2, out.height * 2), Image.NEAREST).save(os.path.join(HERE, "pile.png"))


main()
