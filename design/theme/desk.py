"""Mock-up of the overworld background: a bright desk in front of a window.
Draws at 320x240 and doubles to 640x480 (same 2x2 grid as the game).
Run: python3 design/theme/desk.py   (needs Pillow). Writes design/theme/desk.png
"""
import os
from PIL import Image, ImageDraw

W, H = 320, 240
im = Image.new("RGB", (W, H), (255, 244, 224))
d = ImageDraw.Draw(im)

def R(x0, y0, x1, y1, c):
    d.rectangle([x0, y0, x1 - 1, y1 - 1], fill=c)

def px(x, y, c):
    d.point((x, y), fill=c)

OUT = (74, 48, 72)  # one dark outline colour

def box(x0, y0, x1, y1, c, top=None, outline=True):
    if outline:
        R(x0 - 1, y0 - 1, x1 + 1, y1 + 1, OUT)
    R(x0, y0, x1, y1, c)
    if top:
        R(x0, y0, x1, y0 + 1, top)

# ---- wall (warm cream with a soft stripe) ----
R(0, 0, W, 160, (255, 236, 205))
for x in range(0, W, 16):
    R(x, 0, x + 8, 160, (255, 240, 213))

# ---- window ----
wx0, wy0, wx1, wy1 = 90, 8, 250, 112
R(wx0 - 5, wy0 - 5, wx1 + 5, wy1 + 5, OUT)
R(wx0 - 4, wy0 - 4, wx1 + 4, wy1 + 4, (255, 255, 255))
# sky in bands
bands = [(120, 205, 255), (140, 214, 255), (160, 222, 255), (182, 232, 255), (205, 240, 255)]
bh = (wy1 - wy0) // len(bands) + 1
for i, c in enumerate(bands):
    R(wx0, wy0 + i * bh, wx1, min(wy1, wy0 + (i + 1) * bh), c)
# sun
R(220, 18, 236, 34, (255, 244, 170)); R(222, 20, 234, 32, (255, 226, 110))
# clouds
def cloud(x, y):
    for dx, dy, w, h in [(0, 4, 26, 6), (4, 1, 14, 5), (14, 0, 12, 6)]:
        R(x + dx, y + dy, x + dx + w, y + dy + h, (255, 255, 255))
    R(x, y + 8, x + 26, y + 10, (226, 240, 255))
cloud(104, 22); cloud(160, 46); cloud(196, 14)
# hills and trees
for x in range(wx0, wx1):
    h1 = 22 + int(8 * ((x // 20) % 2)) + (x % 20 < 10) * 2
    R(x, wy1 - h1 - 14, x + 1, wy1, (150, 214, 150))
for x in range(wx0, wx1):
    R(x, wy1 - 12 - (6 if (x // 12) % 2 else 2), x + 1, wy1, (112, 190, 120))
for tx in (110, 142, 196, 232):
    R(tx, wy1 - 26, tx + 10, wy1 - 12, (86, 164, 100))
    R(tx + 4, wy1 - 12, tx + 6, wy1, (150, 100, 80))
# frame bars
R(wx0 + 78, wy0, wx0 + 82, wy1, (255, 255, 255))
R(wx0, wy0 + 50, wx1, wy0 + 54, (255, 255, 255))
R(wx0 - 8, wy1 + 4, wx1 + 8, wy1 + 9, OUT)
R(wx0 - 8, wy1 + 4, wx1 + 8, wy1 + 8, (255, 255, 255))
# curtains
for side, x0 in ((0, 52), (1, 258)):
    R(x0, 0, x0 + 32, 118, (255, 150, 150))
    for k in range(0, 32, 8):
        R(x0 + k, 0, x0 + k + 3, 118, (255, 176, 170))
    R(x0, 116, x0 + 32, 118, (240, 120, 130))
R(40, 0, 280, 4, (240, 190, 110))  # rod

# string lights (warm, still there from the shelf mock-up)
for x in range(8, W, 20):
    y = 8 + int(5 * abs(((x // 20) % 2) - 0.5) * 2)
    px(x, y, (255, 214, 120)); px(x, y + 1, (255, 190, 90))
R(0, 7, 40, 8, (226, 180, 130)); R(290, 7, W, 8, (226, 180, 130))

# poster on the wall (left): a plain pixel star, no real characters
box(14, 34, 46, 78, (255, 255, 255), outline=True)
R(18, 38, 42, 74, (126, 204, 255))
R(18, 62, 42, 74, (130, 214, 120))
for (sx, sy) in [(30, 44), (29, 48), (31, 48), (27, 50), (33, 50), (30, 52)]:
    pass
R(28, 46, 33, 52, (255, 224, 90)); R(25, 48, 36, 51, (255, 224, 90))
R(15, 60, 31, 61, (255, 255, 255))

# shelf with a few game cases on the right
R(262, 100, 318, 104, (206, 142, 84)); R(262, 100, 318, 101, (232, 176, 112))
cols = [(100, 190, 120), (90, 160, 230), (240, 110, 90), (255, 204, 80), (170, 120, 220), (255, 150, 90)]
for i, c in enumerate(cols):
    R(264 + i * 8, 80 + (i % 2) * 2, 270 + i * 8, 100, c)
    R(264 + i * 8, 80 + (i % 2) * 2, 270 + i * 8, 82 + (i % 2) * 2, (255, 255, 255))

# ---- desk ----
DESK_TOP = 148
wood = (222, 156, 96); wood_l = (246, 190, 124); wood_d = (176, 112, 72)
R(0, DESK_TOP, W, H, wood)
R(0, DESK_TOP, W, DESK_TOP + 3, wood_l)
R(0, DESK_TOP + 3, W, DESK_TOP + 4, wood_d)
for y in (166, 188, 210):
    for x in range(0, W, 3):
        if (x // 3 + y) % 5: px(x, y, wood_d if y != 188 else (232, 170, 108))
for x in (60, 180, 270):
    R(x, DESK_TOP + 4, x + 14, DESK_TOP + 5, (236, 172, 108))
R(0, 222, W, 226, wood_l); R(0, 226, W, H, (150, 94, 68)); R(0, 226, W, 227, wood_d)
# sun patch from the window on the desk
for i in range(14):
    x0 = 104 + i * 2 - 0;
    R(110 - i, 166 + i, 222 + i * 2 // 1, 167 + i, (255, 214, 150)) if i < 0 else None
d.polygon([(112, 152), (226, 152), (258, 226), (92, 226)], fill=(255, 208, 140))
# re-draw desk grain over the patch lightly
for y in (166, 188, 210):
    for x in range(100, 250, 3):
        if (x // 3 + y) % 5 == 0: px(x, y, (240, 176, 110))

# ---- CRT monitor (left) ----
cx, cy = 20, 96
box(cx, cy, cx + 78, cy + 56, (240, 228, 200), top=(255, 248, 228))
R(cx + 6, cy + 6, cx + 72, cy + 48, (92, 80, 96))                       # bezel
R(cx + 8, cy + 8, cx + 70, cy + 46, (120, 214, 255))                    # screen
R(cx + 8, cy + 8, cx + 70, cy + 24, (150, 226, 255))
R(cx + 8, cy + 36, cx + 70, cy + 46, (110, 200, 110))                   # ground
for i in range(0, 62, 8):
    R(cx + 8 + i, cy + 36, cx + 12 + i, cy + 38, (144, 224, 130))
R(cx + 14, cy + 14, cx + 28, cy + 19, (255, 255, 255))                  # cloud
R(cx + 18, cy + 12, cx + 26, cy + 15, (255, 255, 255))
R(cx + 48, cy + 24, cx + 56, cy + 36, (190, 120, 80))                   # block
R(cx + 48, cy + 24, cx + 56, cy + 26, (230, 160, 100))
R(cx + 30, cy + 28, cx + 36, cy + 36, (255, 255, 255))                  # white handheld (our hero)
R(cx + 30, cy + 25, cx + 36, cy + 27, (230, 60, 70))
R(cx + 31, cy + 29, cx + 35, cy + 32, (80, 90, 110))
R(cx + 8, cy + 8, cx + 70, cy + 10, (255, 255, 255))                    # glare
R(cx + 10, cy + 12, cx + 12, cy + 24, (255, 255, 255))
R(cx + 6, cy + 50, cx + 20, cy + 52, (200, 190, 160))                   # vents
for i in range(5): R(cx + 52 + i * 3, cy + 50, cx + 53 + i * 3, cy + 53, (190, 178, 150))
R(cx + 66, cy + 50, cx + 70, cy + 53, (120, 220, 130))                  # power light
box(cx + 22, cy + 58, cx + 56, cy + 64, (226, 214, 184), top=(250, 240, 214))   # stand
box(cx + 12, cy + 64, cx + 66, cy + 68, (214, 202, 172), top=(244, 234, 208))
# keyboard
box(cx + 4, cy + 74, cx + 76, cy + 84, (240, 228, 200), top=(255, 248, 228))
for r in range(2):
    for i in range(14):
        R(cx + 7 + i * 5, cy + 76 + r * 4, cx + 10 + i * 5, cy + 78 + r * 4, (190, 180, 160))
R(cx + 24, cy + 80, cx + 56, cy + 82, (190, 180, 160))

# ---- console + controller (centre-left, on the desk) ----
kx, ky = 112, 160
box(kx, ky, kx + 54, ky + 12, (206, 210, 226), top=(232, 236, 248))        # generic grey box
R(kx + 4, ky + 4, kx + 30, ky + 6, (150, 156, 184))                         # slot
R(kx + 38, ky + 4, kx + 40, ky + 6, (120, 220, 130))                        # led
R(kx + 44, ky + 4, kx + 50, ky + 6, (255, 120, 110))
R(kx + 4, ky + 12, kx + 10, ky + 14, OUT); R(kx + 44, ky + 12, kx + 50, ky + 14, OUT)  # feet
# cartridge sticking out the top
box(kx + 8, ky - 12, kx + 26, ky, (255, 214, 90), top=(255, 238, 150))
R(kx + 11, ky - 9, kx + 23, ky - 3, (255, 255, 255)); R(kx + 15, ky - 8, kx + 19, ky - 5, (240, 90, 100))
# controller
cx2, cy2 = 128, 190
box(cx2, cy2, cx2 + 40, cy2 + 14, (206, 210, 226), top=(232, 236, 248))
R(cx2 + 5, cy2 + 6, cx2 + 13, cy2 + 8, OUT); R(cx2 + 8, cy2 + 3, cx2 + 10, cy2 + 11, OUT)
R(cx2 + 28, cy2 + 5, cx2 + 32, cy2 + 9, (240, 90, 100)); R(cx2 + 33, cy2 + 3, cx2 + 37, cy2 + 7, (90, 160, 240))
R(cx2 + 17, cy2 + 8, cx2 + 23, cy2 + 9, (150, 156, 184))
# cable curling off to the left
for i in range(28):
    px(cx2 - 1 - i, cy2 + 8 + int(2.5 * ((i // 4) % 2)), OUT)
    px(cx2 - 1 - i, cy2 + 9 + int(2.5 * ((i // 4) % 2)), OUT)

# ---- juice box with a straw ----
jx, jy = 188, 150
box(jx, jy, jx + 26, jy + 40, (255, 168, 60), top=(255, 206, 110))
R(jx + 26, jy + 3, jx + 32, jy + 40, (224, 130, 40)); R(jx + 26, jy + 3, jx + 32, jy + 5, (255, 190, 90))
R(jx + 2, jy + 12, jx + 24, jy + 30, (255, 240, 200))
R(jx + 8, jy + 16, jx + 18, jy + 26, (255, 140, 40))            # orange slice-ish
R(jx + 10, jy + 18, jx + 16, jy + 24, (255, 190, 90))
R(jx + 12, jy + 16, jx + 13, jy + 26, (255, 240, 200))
R(jx + 2, jy + 32, jx + 24, jy + 34, (255, 240, 200))
# straw
R(jx + 20, jy - 18, jx + 22, jy, (255, 255, 255)); R(jx + 20, jy - 14, jx + 22, jy - 12, (240, 90, 100))
R(jx + 20, jy - 10, jx + 22, jy - 8, (240, 90, 100)); R(jx + 20, jy - 6, jx + 22, jy - 4, (240, 90, 100))
R(jx + 14, jy - 20, jx + 22, jy - 18, (255, 255, 255))
R(jx + 14, jy - 20, jx + 16, jy - 16, (255, 255, 255))

# ---- pop can ----
px0, py0 = 232, 154
R(px0 - 1, py0 - 1, px0 + 25, py0 + 37, OUT)
R(px0, py0, px0 + 24, py0 + 36, (236, 70, 80))
R(px0, py0, px0 + 5, py0 + 36, (252, 120, 124)); R(px0 + 19, py0, px0 + 24, py0 + 36, (196, 48, 64))
R(px0 + 1, py0 - 3, px0 + 23, py0, (210, 214, 226)); R(px0 + 5, py0 - 3, px0 + 19, py0 - 2, (240, 244, 252))
R(px0, py0 + 34, px0 + 24, py0 + 37, (210, 214, 226))
R(px0 + 3, py0 + 12, px0 + 21, py0 + 24, (255, 255, 255))
# POP letters, 3 wide x 5 tall
def letters(x, y, s, c):
    glyph = {"P": ["xxx", "x.x", "xxx", "x..", "x.."], "O": ["xxx", "x.x", "x.x", "x.x", "xxx"]}
    for ch in s:
        for r, row in enumerate(glyph[ch]):
            for k, v in enumerate(row):
                if v == "x": px(x + k, y + r, c)
        x += 4
letters(px0 + 6, py0 + 15, "POP", (236, 70, 80))
R(px0 + 3, py0 + 8, px0 + 21, py0 + 9, (60, 90, 190)); R(px0 + 3, py0 + 26, px0 + 21, py0 + 27, (60, 90, 190))

# ---- jacks (centre-right on the desk) ----
def jack(x, y, c=(214, 220, 236)):
    for dx, dy in [(-6, 0), (6, 0), (0, -6), (0, 6), (-4, -4), (4, 4), (-4, 4), (4, -4)]:
        R(x + dx // 1 - 1 + (0), y + dy - 1, x + dx + 2, y + dy + 1, OUT)
    R(x - 6, y, x + 7, y + 1, c); R(x, y - 6, x + 1, y + 7, c)
    R(x - 4, y - 4, x - 3, y - 3, c); R(x + 4, y - 4, x + 5, y - 3, c)
    R(x - 4, y + 4, x - 3, y + 5, c); R(x + 4, y + 4, x + 5, y + 5, c)
    for dx, dy in [(-6, 0), (6, 0), (0, -6), (0, 6), (-4, -4), (4, 4), (-4, 4), (4, -4)]:
        R(x + dx - 1, y + dy - 1, x + dx + 1, y + dy + 1, (255, 255, 255))
    R(x - 1, y - 1, x + 2, y + 2, c)
for (x, y) in [(272, 168), (288, 176), (276, 186)]:
    jack(x, y)
# jacks ball
R(299, 189, 306, 197, OUT); R(300, 190, 305, 196, (80, 160, 250)); R(301, 191, 303, 193, (190, 226, 255))
# yo-yo with string
yx, yy = 260, 204
R(yx - 11, yy - 11, yx + 12, yy + 12, OUT)
d.ellipse([yx - 10, yy - 10, yx + 10, yy + 10], fill=(255, 210, 70))
d.ellipse([yx - 6, yy - 6, yx + 6, yy + 6], fill=(240, 90, 100))
d.ellipse([yx - 2, yy - 2, yx + 2, yy + 2], fill=(255, 255, 255))
R(yx - 8, yy - 8, yx - 5, yy - 6, (255, 244, 170))
for i in range(30):
    px(yx + 8 + i, yy + 6 + int(3 * ((i // 5) % 2)) - i // 10, (255, 255, 255))
    px(yx + 8 + i, yy + 7 + int(3 * ((i // 5) % 2)) - i // 10, (206, 190, 170))

# ---- a few sparkles in the sunlight ----
for (x, y) in [(150, 120), (204, 130), (126, 138), (232, 100), (96, 124)]:
    px(x, y, (255, 255, 255)); px(x - 1, y, (255, 244, 190)); px(x + 1, y, (255, 244, 190))
    px(x, y - 1, (255, 244, 190)); px(x, y + 1, (255, 244, 190))

out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "desk.png")
im.resize((W * 2, H * 2), Image.NEAREST).save(out)
print("wrote", out)
