"""Low-fi layout mock-up of the desk overworld: where things go and how far apart.
Boxes only. World units are game pixels (screen 640x480, ground at y=404).
Run: python3 design/theme/desk_layout.py   (needs Pillow)
Writes desk_layout_overview.png, desk_layout_screen1.png, desk_layout_screen3.png, desk_layout_pile.png
"""
import os
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
GROUND = 404
FONT = "/System/Library/Fonts/Supplemental/Arial.ttf"
OUT = (74, 48, 72)

CONSOLES = ["GB", "GBC", "GBA", "FC", "SFC", "MD", "GG", "SEGACD", "NEOGEO", "NDS", "PICO", "PORTS"]
CART_COLORS = [(150, 190, 120), (200, 150, 230), (120, 160, 230), (190, 190, 200), (170, 170, 180),
               (60, 60, 80), (230, 120, 110), (235, 200, 90), (230, 140, 90), (100, 190, 200),
               (255, 150, 190), (130, 210, 160)]
CART_W = [92, 100, 112, 124, 104, 96, 88, 118, 130, 100, 90, 108]
CART_H = [150, 160, 170, 190, 180, 156, 146, 176, 200, 164, 140, 172]

# ---- world layout (x = centre unless noted) ----
START = 70
CRT = (-93, 187)          # starts off screen: the left third is cut off by the level edge
NOTE = (94, 184, 186, 262)  # taped note, top right of the monitor: x0, x1, bottom, top (height above desk)
POWER = 160               # power button = search, lower on the bezel
JUICE = 300               # within arm's reach of the CRT
FAV = 460
STACK_X0 = 580            # one pile, five standing places
CONSOLES_SIGN = 1460
FIRST_HOLDER = 1620       # left edge of the first cartridge holder
WORLD_W = 0


def font(s):
    return ImageFont.truetype(FONT, s)


class Canvas:
    def __init__(self, cam_x, w, h, scale, bg):
        self.cam, self.s, self.bg = cam_x, scale, bg
        self.im = Image.new("RGB", (int(w * scale), int(h * scale)), (255, 240, 214))
        self.d = ImageDraw.Draw(self.im)

    def X(self, x, f=1.0):
        return (x - self.cam * f) * self.s

    def Y(self, y):
        return y * self.s

    def rect(self, x0, y0, x1, y1, fill, f=1.0, outline=None, wide=2):
        self.d.rectangle([self.X(x0, f), self.Y(y0), self.X(x1, f), self.Y(y1)], fill=fill,
                         outline=outline, width=max(1, int(wide * self.s)) if outline else 0)

    def poly(self, pts, fill, f=1.0, outline=None):
        self.d.polygon([(self.X(x, f), self.Y(y)) for x, y in pts], fill=fill, outline=outline)

    def ell(self, x0, y0, x1, y1, fill, f=1.0, outline=None):
        self.d.ellipse([self.X(x0, f), self.Y(y0), self.X(x1, f), self.Y(y1)], fill=fill, outline=outline)

    def text(self, x, y, s, size=13, fill=OUT, f=1.0, anchor="la"):
        self.d.text((self.X(x, f), self.Y(y)), s, font=font(max(8, int(size * max(self.s, 0.6) / 1.0 if self.s >= 1 else size * 0.85))),
                    fill=fill, anchor=anchor)


def background(c, width_world):
    d = c.d
    # 5 sky and 4 outside: only through the window holes, so draw them as window contents
    # 3 wall
    c.rect(c.cam - 10, 0, c.cam + 700, GROUND, (255, 236, 205), f=0) if False else None
    c.d.rectangle([0, 0, c.im.width, c.Y(GROUND)], fill=(255, 236, 205))
    # windows on the wall layer (0.3): two designs, repeating
    for i in range(-2, 40):
        wx = i * 760
        tall = i % 2 == 0
        x0, x1 = wx, wx + (230 if tall else 330)
        y0, y1 = (30, 300) if tall else (70, 270)
        sx0, sx1 = c.X(x0, 0.3), c.X(x1, 0.3)
        if sx1 < 0 or sx0 > c.im.width:
            continue
        c.rect(x0 - 8, y0 - 8, x1 + 8, y1 + 8, (255, 255, 255), f=0.3)
        c.rect(x0, y0, x1, y1, (170, 220, 250), f=0.3)
        # layer 4 (0.1) trees and layer 5 (0.02) clouds, clipped to the window by drawing then re-framing
        win = (int(max(0, sx0)), int(c.Y(y0)), int(min(c.im.width, sx1)), int(c.Y(y1)))
        if win[2] > win[0]:
            for k in range(-3, 30):
                cx = k * 140 + 40
                c.rect(cx, y1 - 70, cx + 60, y1 - 8, (120, 190, 130), f=0.1) if False else None
            sub = Image.new("RGB", (win[2] - win[0], win[3] - win[1]), (170, 220, 250))
            sd = ImageDraw.Draw(sub)
            ox, oy = win[0], win[1]
            for k in range(-4, 60):   # clouds (0.02)
                cx = k * 230 + 60
                sx = c.X(cx, 0.02) - ox
                sd.rounded_rectangle([sx, c.Y(60 + (k % 3) * 40) - oy, sx + 70 * c.s, c.Y(86 + (k % 3) * 40) - oy],
                                     radius=int(12 * c.s), fill=(255, 255, 255))
            for k in range(-4, 80):   # kite and plane, one each in the world
                if k == 3:
                    kx = c.X(k * 230 + 120, 0.04) - ox
                    sd.polygon([(kx, c.Y(100) - oy), (kx + 18 * c.s, c.Y(122) - oy), (kx, c.Y(146) - oy),
                                (kx - 18 * c.s, c.Y(122) - oy)], fill=(240, 100, 110))
                if k == 7:
                    px = c.X(k * 230 + 40, 0.04) - ox
                    sd.polygon([(px, c.Y(90) - oy), (px + 50 * c.s, c.Y(98) - oy), (px, c.Y(104) - oy)], fill=(255, 255, 255), outline=(120, 120, 140))
            for k in range(-4, 60):   # trees (0.1)
                tx = c.X(k * 120, 0.1) - ox
                sd.ellipse([tx, c.Y(y1 - 90) - oy, tx + 70 * c.s, c.Y(y1 - 10) - oy], fill=(120, 190, 130))
            sd.rectangle([0, c.Y(y1 - 30) - oy, sub.width, sub.height], fill=(150, 205, 140))
            c.im.paste(sub, (win[0], win[1]))
        c.rect(x0, y0, x1, y1, None, f=0.3, outline=(255, 255, 255), wide=8) if False else None
        mid = (x0 + x1) // 2
        c.rect(mid - 3, y0, mid + 3, y1, (255, 255, 255), f=0.3)
        c.rect(x0, (y0 + y1) // 2 - 3, x1, (y0 + y1) // 2 + 3, (255, 255, 255), f=0.3)
        if c.s >= 1:
            c.text(x0 + 6, y0 - 26, "wall + window (slow)", 12, (150, 120, 120), f=0.3)
    # wall decor between windows
    for i in range(-2, 40):
        px = i * 760 + 420
        if c.X(px, 0.3) < -200 or c.X(px, 0.3) > c.im.width + 200:
            continue
        c.rect(px, 90, px + 90, 190, (255, 255, 255), f=0.3)
        c.rect(px + 8, 98, px + 82, 182, (255, 214, 120), f=0.3)
    # 2 desk props (0.6): soft, no outlines
    props = [("console", 150, 80, 60, (214, 218, 232)), ("lamp", 70, 50, 180, (255, 224, 140)),
             ("books", 90, 100, 70, (200, 170, 230)), ("pop can", 50, 80, 110, (240, 130, 140)),
             ("yo-yo / jacks", 90, 60, 50, (250, 210, 120)), ("paints", 70, 80, 70, (170, 220, 200))]
    for i in range(-2, 60):
        name, w, _, h, col = props[i % len(props)]
        bx = i * 430 + 60
        if c.X(bx, 0.6) < -200 or c.X(bx, 0.6) > c.im.width + 200:
            continue
        c.rect(bx, GROUND - h, bx + w, GROUND, tuple(min(255, v + 6) for v in col), f=0.6)
        if c.s >= 1:
            c.text(bx + 4, GROUND - h + 4, name, 12, (120, 100, 120), f=0.6)


def ground(c):
    c.rect(c.cam - 10, GROUND, c.cam + 5000 if c.s < 1 else c.cam + 700, GROUND + 20, (246, 190, 124), f=1.0) if False else None
    c.d.rectangle([0, c.Y(GROUND), c.im.width, c.Y(GROUND + 20)], fill=(246, 190, 124))
    c.d.rectangle([0, c.Y(GROUND + 20), c.im.width, c.Y(480)], fill=(206, 140, 90))
    c.d.line([0, c.Y(GROUND), c.im.width, c.Y(GROUND)], fill=OUT, width=max(1, int(2 * c.s)))
    c.d.line([0, c.Y(GROUND + 20), c.im.width, c.Y(GROUND + 20)], fill=(150, 94, 68), width=max(1, int(2 * c.s)))


def label(c, x, y, s, size=13, fill=OUT, anchor="mm"):
    c.d.text((c.X(x), c.Y(y)), s, font=font(max(9, int(size * (1 if c.s >= 1 else 0.8)))), fill=fill, anchor=anchor)


def tilt_rect(c, cx, cy, w, h, deg, fill, outline=OUT):
    import math
    a = math.radians(deg)
    pts = []
    for dx, dy in [(-w / 2, -h / 2), (w / 2, -h / 2), (w / 2, h / 2), (-w / 2, h / 2)]:
        pts.append((cx + dx * math.cos(a) - dy * math.sin(a), cy + dx * math.sin(a) + dy * math.cos(a)))
    c.poly(pts, fill, outline=outline)


def shade(col, k):
    return tuple(max(0, min(255, int(v + k))) for v in col)


def slab(c, x0, x1, ybot, ytop, col, outline=OUT):
    """A box in the play plane. ybot/ytop are heights above the desk."""
    c.rect(x0, GROUND - ytop, x1, GROUND - ybot, col, outline=outline)
    c.rect(x0 + 2, GROUND - ytop + 2, x1 - 2, GROUND - ytop + 7, shade(col, 38))      # light top strip


WOOD = (226, 196, 150)
HOLE = (120, 86, 64)


def hole(c, cx, cy_h, r):
    c.ell(cx - r, GROUND - cy_h - r, cx + r, GROUND - cy_h + r, HOLE, outline=OUT)


def car(c, x0, x1, base_h, col):
    """A little toy car sitting on a surface at height base_h. Flat roof you can stand on."""
    c.rect(x0, GROUND - base_h - 22, x1, GROUND - base_h - 8, col, outline=OUT)                      # body
    c.rect(x0 + 34, GROUND - base_h - 32, x1 - 34, GROUND - base_h - 22, shade(col, 30), outline=OUT)  # cabin (roof is the step)
    c.rect(x0 + 40, GROUND - base_h - 29, x1 - 40, GROUND - base_h - 24, (190, 226, 250))
    for wx in (x0 + 22, x1 - 22):
        c.ell(wx - 8, GROUND - base_h - 16, wx + 8, GROUND - base_h, (60, 60, 80), outline=OUT)


def pile(c, X0, fine):
    """Recents: one heap of toys, books and blocks. Each step is fully held up from the desk;
    the steps are the tops of five different things. Things behind and beside are decoration."""
    STANDS = [(60, 32), (200, 62), (310, 94), (425, 126), (545, 158)]
    # ---- 1: a pickup truck facing right; you stand in the open bed ----
    red, blue = (236, 100, 96), (90, 150, 240)
    c.rect(X0 + 20, GROUND - 32, X0 + 100, GROUND - 14, red, outline=OUT)                         # bed (its rim is the step)
    c.rect(X0 + 22, GROUND - 30, X0 + 98, GROUND - 25, shade(red, 38))
    c.rect(X0 + 100, GROUND - 56, X0 + 138, GROUND - 14, blue, outline=OUT)                       # cab
    c.rect(X0 + 106, GROUND - 50, X0 + 132, GROUND - 34, (190, 226, 250), outline=OUT)           # window
    c.rect(X0 + 138, GROUND - 32, X0 + 152, GROUND - 14, blue, outline=OUT)                       # hood
    c.rect(X0 + 20, GROUND - 14, X0 + 152, GROUND - 8, (70, 70, 90), outline=OUT)                 # chassis
    for wx in (X0 + 44, X0 + 126):
        c.ell(wx - 13, GROUND - 26, wx + 13, GROUND, (70, 70, 90), outline=OUT)
        c.ell(wx - 5, GROUND - 18, wx + 5, GROUND - 8, (200, 200, 210))
    # ---- 2: a wooden cube with a round hole ----
    slab(c, X0 + 152, X0 + 250, 0, 62, WOOD)
    hole(c, X0 + 201, 31, 14)
    # ---- 3: a jar of marbles with a metal lid ----
    c.rect(X0 + 254, GROUND - 84, X0 + 368, GROUND, (206, 232, 244), outline=OUT)                    # glass
    c.rect(X0 + 258, GROUND - 82, X0 + 266, GROUND - 4, (240, 250, 255))                             # shine
    mcols = [(236, 100, 96), (90, 150, 240), (255, 214, 100), (120, 200, 130), (200, 130, 230), (255, 160, 80)]
    k = 0
    for row, yy in enumerate((12, 31, 50)):
        for col in range(5 if row % 2 == 0 else 4):
            mx = X0 + 274 + col * 22 + (11 if row % 2 else 0)
            c.ell(mx - 9, GROUND - yy - 9, mx + 9, GROUND - yy + 9, mcols[k % 6], outline=OUT)
            k += 1
    slab(c, X0 + 250, X0 + 372, 84, 94, (170, 176, 196))                                              # lid
    # ---- 4: a stack of small things, a little crooked ----
    slab(c, X0 + 372, X0 + 480, 0, 36, (236, 100, 96))
    tilt_rect(c, X0 + 427, GROUND - 50, 102, 28, -3, (90, 150, 240))
    tilt_rect(c, X0 + 424, GROUND - 77, 104, 26, 2, (120, 200, 130))
    slab(c, X0 + 378, X0 + 470, 90, 108, (255, 214, 100))
    slab(c, X0 + 382, X0 + 466, 108, 126, (170, 176, 196))
    c.rect(X0 + 396, GROUND - 120, X0 + 408, GROUND - 112, (90, 96, 120))
    c.rect(X0 + 440, GROUND - 120, X0 + 452, GROUND - 112, (90, 96, 120))
    # ---- 5: a robot; you stand on its head ----
    metal, trim = (150, 176, 206), (236, 100, 96)
    c.rect(X0 + 500, GROUND - 24, X0 + 540, GROUND, shade(metal, -30), outline=OUT)                   # legs
    c.rect(X0 + 552, GROUND - 24, X0 + 592, GROUND, shade(metal, -30), outline=OUT)
    c.rect(X0 + 494, GROUND - 8, X0 + 546, GROUND, trim, outline=OUT)                                 # feet
    c.rect(X0 + 546, GROUND - 8, X0 + 598, GROUND, trim, outline=OUT)
    c.rect(X0 + 482, GROUND - 106, X0 + 610, GROUND - 24, metal, outline=OUT)                         # torso
    c.rect(X0 + 484, GROUND - 104, X0 + 608, GROUND - 99, shade(metal, 36))
    c.rect(X0 + 504, GROUND - 92, X0 + 588, GROUND - 52, (60, 70, 100), outline=OUT)                  # chest panel
    for i, cc in enumerate([(255, 214, 100), (120, 200, 130), (236, 100, 96), (90, 150, 240)]):
        c.ell(X0 + 514 + i * 20, GROUND - 84, X0 + 526 + i * 20, GROUND - 72, cc, outline=None)
    c.rect(X0 + 514, GROUND - 62, X0 + 578, GROUND - 58, (150, 160, 190))
    c.rect(X0 + 530, GROUND - 118, X0 + 562, GROUND - 106, shade(metal, -40), outline=OUT)           # neck
    slab(c, X0 + 500, X0 + 592, 118, 158, metal)                                                      # head: the step
    c.rect(X0 + 516, GROUND - 146, X0 + 530, GROUND - 132, (255, 238, 150), outline=OUT)             # eyes
    c.rect(X0 + 562, GROUND - 146, X0 + 576, GROUND - 132, (255, 238, 150), outline=OUT)
    c.rect(X0 + 522, GROUND - 126, X0 + 570, GROUND - 122, (60, 70, 100))                            # mouth
    c.rect(X0 + 492, GROUND - 146, X0 + 500, GROUND - 130, trim, outline=OUT)                         # ear bolts
    c.rect(X0 + 592, GROUND - 146, X0 + 600, GROUND - 130, trim, outline=OUT)
    # ---- far right, beside the robot: two alphabet blocks (decoration, behind you) ----
    c.rect(X0 + 628, GROUND - 40, X0 + 672, GROUND, (255, 214, 100), outline=OUT)
    label(c, X0 + 650, GROUND - 20, "A", 14)
    tilt_rect(c, X0 + 648, GROUND - 58, 38, 38, 8, (236, 100, 96))
    label(c, X0 + 648, GROUND - 58, "B", 14)
    # tag and the five standing marks
    c.rect(X0 + 24, GROUND - 104, X0 + 96, GROUND - 78, (255, 255, 255), outline=OUT)
    label(c, X0 + 60, GROUND - 91, "Recent games", 10)
    for i, (sx, top) in enumerate(STANDS):
        c.poly([(X0 + sx - 7, GROUND - top - 12), (X0 + sx + 7, GROUND - top - 12), (X0 + sx, GROUND - top - 2)], (230, 60, 70), outline=OUT)
        label(c, X0 + sx, GROUND - top - 22, str(i + 1), 12)
    return [(X0 + sx, GROUND - top) for sx, top in STANDS]


def draw_holder_back(c, x0, x1):
    """The back of the shelf, behind the cartridges."""
    BACK = 84
    c.rect(x0, GROUND - BASE - BACK, x1, GROUND - BASE, (176, 124, 80), outline=OUT)
    for yy in (28, 56):
        c.rect(x0 + 2, GROUND - BASE - yy, x1 - 2, GROUND - BASE - yy + 2, (150, 102, 66))
    c.rect(x0 + 2, GROUND - BASE - BACK + 2, x1 - 2, GROUND - BASE - BACK + 5, (206, 150, 96))


CART_GAP = 36        # clear space between neighbouring cartridges (room for a door swinging open)
HOLDER_PAD = 28
TOY_ZONE = 210
GROUPS = [(0, 5, "rack"), (5, 8, "rack"), (8, 12, "rack")]   # up to 6 per holder


def cart_layout():
    """Returns cartridge centres, holders (x0, x1, kind) and toy positions."""
    x = FIRST_HOLDER
    centres, holders, toys = [None] * len(CONSOLES), [], []
    for gi, (a, b, kind) in enumerate(GROUPS):
        hx0 = x
        x += HOLDER_PAD
        for i in range(a, b):
            centres[i] = x + CART_W[i] // 2
            x += CART_W[i] + (CART_GAP if i < b - 1 else 0)
        x += HOLDER_PAD
        holders.append((hx0, x, kind))
        if gi < len(GROUPS) - 1:
            toys.append(x + TOY_ZONE // 2)
            x += TOY_ZONE
    return centres, holders, toys, x


BASE = 16            # thickness of the shelf board; cartridges stand on top of it
DIVIDER = 54         # dividers come up about a third of the way, with no front


def draw_holder(c, x0, x1, kind, centres):
    """An open shelf of slotted wood: a board and thin dividers, nothing in front."""
    c.rect(x0, GROUND - BASE, x1, GROUND, (206, 150, 96), outline=OUT)
    c.rect(x0 + 2, GROUND - BASE + 2, x1 - 2, GROUND - BASE + 5, (236, 184, 124))
    edges = [x0 + 4] + [(centres[i] + CART_W[i] // 2 + centres[i + 1] - CART_W[i + 1] // 2) // 2 for i in range(len(centres) - 1)] + [x1 - 4]
    for e in edges:
        c.rect(e - 4, GROUND - BASE - DIVIDER, e + 4, GROUND - BASE, (206, 150, 96), outline=OUT)
        c.rect(e - 2, GROUND - BASE - DIVIDER + 2, e + 2, GROUND - BASE - DIVIDER + 5, (236, 184, 124))


def draw_toys(c, toys):
    # low things that break up the row: drawn behind you, no collision
    x = toys[0]
    c.rect(x - 38, GROUND - 22, x + 38, GROUND - 8, (110, 180, 240), outline=OUT)
    c.rect(x - 16, GROUND - 38, x + 20, GROUND - 22, (140, 200, 250), outline=OUT)
    for wx in (x - 22, x + 22):
        c.ell(wx - 10, GROUND - 20, wx + 10, GROUND, (70, 70, 90), outline=OUT)
    label(c, x, GROUND - 52, "toy car", 11)
    x = toys[1]
    c.rect(x - 40, GROUND - 30, x - 10, GROUND, (255, 120, 110), outline=OUT)
    c.rect(x - 10, GROUND - 30, x + 20, GROUND, (120, 200, 130), outline=OUT)
    c.rect(x - 28, GROUND - 60, x + 2, GROUND - 30, (250, 210, 90), outline=OUT)
    c.ell(x + 26, GROUND - 40, x + 62, GROUND - 4, (240, 90, 100), outline=OUT)
    label(c, x + 4, GROUND - 74, "blocks, yo-yo", 11)


def objects(c, fine):
    # player at the start, in front of the note
    c.rect(START - 20, GROUND - 60, START + 20, GROUND, (255, 255, 255), outline=OUT)
    c.rect(START - 20, GROUND - 72, START + 20, GROUND - 56, (230, 60, 70), outline=OUT)
    label(c, START, GROUND - 90, "you start", 12)
    # CRT: starts off screen, about 2/3 visible
    c.rect(CRT[0], GROUND - 270, CRT[1], GROUND, (240, 228, 200), outline=OUT)
    c.rect(CRT[0] + 22, GROUND - 246, CRT[1] - 56, GROUND - 76, (150, 210, 240), outline=OUT)
    c.rect(CRT[1] - 52, GROUND - 246, CRT[1] - 2, GROUND - 76, (214, 202, 172), outline=OUT)
    label(c, 40, GROUND - 130, "CRT", 13)
    # taped note, top right of the monitor: CHORES crossed out, then the usual info
    nx0, nx1, ny0, ny1 = NOTE
    c.rect(nx0, GROUND - ny1, nx1, GROUND - ny0, (255, 252, 232), outline=OUT)
    tilt_rect(c, (nx0 + nx1) / 2 + 4, GROUND - ny1 + 1, 34, 11, -4, (255, 244, 170))              # one piece of tape, mid top
    label(c, (nx0 + nx1) / 2, GROUND - ny1 + 22, "CHORES", 12)
    c.d.line([c.X(nx0 + 12), c.Y(GROUND - ny1 + 22), c.X(nx1 - 12), c.Y(GROUND - ny1 + 22)], fill=(200, 60, 80), width=max(2, int(2 * c.s)))
    label(c, (nx0 + nx1) / 2, GROUND - ny1 + 42, "games", 10)
    label(c, (nx0 + nx1) / 2, GROUND - ny1 + 54, "consoles", 10)
    label(c, (nx0 + nx1) / 2, GROUND - ny1 + 66, "time played", 10)
    # power button = search, lower on the bezel: jump into it
    c.ell(POWER - 24, GROUND - 144, POWER + 24, GROUND - 96, (255, 236, 150), outline=OUT)
    label(c, POWER, GROUND - 120, "search", 11)
    label(c, POWER, GROUND - 82, "(power)", 10)
    # juice box (within arm's reach of the CRT) with the die floating above
    c.rect(JUICE - 45, GROUND - 100, JUICE + 45, GROUND, (255, 168, 60), outline=OUT)
    c.rect(JUICE + 45, GROUND - 92, JUICE + 58, GROUND, (224, 130, 40), outline=OUT)
    c.rect(JUICE + 18, GROUND - 130, JUICE + 24, GROUND - 100, (255, 255, 255), outline=OUT)
    label(c, JUICE, GROUND - 50, "juice box", 13)
    label(c, JUICE, GROUND - 34, "(squishes)", 11)
    c.rect(JUICE - 20, GROUND - 100 - 80 - 40, JUICE + 20, GROUND - 100 - 80, (255, 255, 255), outline=OUT)
    label(c, JUICE, GROUND - 100 - 80 - 20, "die", 12)
    # favorites: small glass container with a gold lid
    c.rect(FAV - 55, GROUND - 140, FAV + 55, GROUND, (210, 240, 250), outline=OUT)
    c.rect(FAV - 60, GROUND - 156, FAV + 60, GROUND - 138, (255, 204, 70), outline=OUT)
    label(c, FAV, GROUND - 72, "glass bug box", 12)
    label(c, FAV, GROUND - 56, "favorites", 12)
    label(c, FAV, GROUND - 147, "gold lid + star", 10)
    # recents pile
    pile(c, STACK_X0, fine)
    # consoles sign
    c.rect(CONSOLES_SIGN - 85, GROUND - 74, CONSOLES_SIGN + 85, GROUND - 28, (200, 150, 90), outline=OUT)
    label(c, CONSOLES_SIGN, GROUND - 51, "My collection", 13)
    # cartridges in holders, with toys between the groups
    centres, holders, toys, end = cart_layout()
    for (hx0, hx1, _k) in holders:
        draw_holder_back(c, hx0, hx1)
    for i, name in enumerate(CONSOLES):
        dx = centres[i]
        w, h, col = CART_W[i], CART_H[i], CART_COLORS[i]
        x0, x1 = dx - w // 2, dx + w // 2
        top = (GROUND - BASE) - h
        c.rect(x0, top, x1, (GROUND - BASE), col, outline=OUT)
        c.rect(x0, top, x0 + 14, top + 16, (255, 240, 214), outline=OUT)
        if i == 2:   # the whole front face swings open
            c.rect(x0 + 6, top + 20, x1 - 6, (GROUND - BASE) - 6, (255, 210, 122), outline=OUT)
            c.poly([(x0, top), (x0 - 30, top + 10), (x0 - 30, (GROUND - BASE) - 6), (x0, (GROUND - BASE))], shade(col, -35), outline=OUT)
            c.rect(x0 - 26, top + 34, x0 - 4, top + 54, (255, 255, 255), outline=OUT)
            if fine:
                label(c, dx, top + 90, "front opens", 11)
        else:
            c.rect(x0 + 8, top + 22, x1 - 8, top + 46, (255, 255, 255), outline=OUT)
            label(c, dx, top + 34, name, 11)
            c.rect(x0 + 8, top + 56, x1 - 8, top + 62, shade(col, -25))
            c.rect(x0 + 8, top + 68, x1 - 8, top + 74, shade(col, -25))
        c.rect(dx - 24, top - 28, dx + 24, top, (120, 120, 150), outline=OUT)
        if fine:
            label(c, dx, top - 14, "console", 10, (255, 255, 255))
    for (hx0, hx1, kind), (ga, gb, _k) in zip(holders, GROUPS):
        draw_holder(c, hx0, hx1, kind, centres[ga:gb])
    draw_toys(c, toys)


def tags(c):
    names = ["5 sky + clouds, kite, plane (0.02)", "4 trees, rooftops (0.1)", "3 wall, 2 windows (0.3)",
             "2 desk props: console, lamp, books, can... (0.6)", "1 play plane + desk top (1.0)"]
    for i, n in enumerate(names):
        c.d.rectangle([6, 6 + i * 20, 6 + 330, 24 + i * 20], fill=(255, 255, 255))
        c.d.text((10, 9 + i * 20), n, font=font(12), fill=OUT)


def screen(cam_x, name):
    c = Canvas(cam_x, 640, 480, 1.0, True)
    background(c, WORLD_W)
    ground(c)
    objects(c, True)
    tags(c)
    c.im.save(os.path.join(HERE, name))


def pile_closeup():
    s = 1.5
    c = Canvas(STACK_X0 - 40, 840, 480, s, False)
    ground(c)
    # the character, for scale, standing on step 3
    px, py = STACK_X0 + 310, GROUND - 94
    c.rect(px - 20, py - 64, px + 20, py, (255, 255, 255), outline=OUT)
    c.rect(px - 20, py - 76, px + 20, py - 60, (230, 60, 70), outline=OUT)
    pile(c, STACK_X0, True)
    c.d.text((8, 8), "Recents pile: one heap, five standing places (red marks), 32 px apart. Tilted things are not stood on.",
             font=font(13), fill=OUT)
    im = c.im.crop((0, int((GROUND - 270) * s), c.im.width, int((GROUND + 28) * s)))
    im.save(os.path.join(HERE, "desk_layout_pile.png"))


def overview():
    s = 0.46
    end = cart_layout()[3] + 80
    half = (end // 2 + 99) // 100 * 100
    rows = [(0, half), (half, half * 2)]
    row_h = int(480 * s) + 34
    img = Image.new("RGB", (int(half * s), row_h * 2 + 10), (255, 255, 255))
    for r, (x0, x1) in enumerate(rows):
        c = Canvas(x0, x1 - x0, 480, s, False)
        c.d.rectangle([0, 0, c.im.width, c.im.height], fill=(255, 236, 205))
        ground(c)
        objects(c, False)
        ry = c.Y(480) - 8
        c.d.line([c.X(x0 + 20), ry, c.X(x0 + 660), ry], fill=(200, 60, 80), width=3)
        c.d.text((c.X(x0 + 20), ry - 14), "one screen = 640", font=font(12), fill=(200, 60, 80))
        for t in range(x0 - x0 % 500 + 500, x1, 500):
            c.d.line([c.X(t), c.Y(GROUND + 20), c.X(t), c.Y(GROUND + 34)], fill=OUT, width=1)
            c.d.text((c.X(t) + 2, c.Y(GROUND + 36)), str(t), font=font(11), fill=OUT)
        img.paste(c.im, (0, r * row_h + 5))
    img.save(os.path.join(HERE, "desk_layout_overview.png"))
    print("level length about", end)


if __name__ == "__main__":
    overview()
    screen(0, "desk_layout_screen1.png")
    screen(1300, "desk_layout_screen3.png")
    pile_closeup()
    print("wrote images in", HERE)
