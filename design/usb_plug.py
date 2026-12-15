"""Mock-ups of a pixel USB-A male plug to replace the warp pipes.

Draws on a grid where 1 pixel = 2 screen pixels (the game's 2x2 snap), then
scales up. Writes design/usb_plug_colours.png. Run: python3 design/usb_plug.py
Needs Pillow. The character is cut out of design/usb_pipes.png for scale.
"""
from PIL import Image, ImageDraw, ImageFont
import os

HERE = os.path.dirname(os.path.abspath(__file__))
SCALE = 5

def hx(n): return ((n >> 16) & 255, (n >> 8) & 255, n & 255)
OUT = hx(0x1E1620)
SKY, GRASS, DIRT, DIRT_D = (142, 200, 236), (93, 170, 86), hx(0x8A6A4A), hx(0x73573C)
SIL, SIL_L, SIL_D = hx(0xC6CEDC), hx(0xEEF2FA), hx(0x98A2B8)
HOLE, HOLE_LIT, HOLE_LIT2 = hx(0x2A2838), hx(0x5CF0C8), hx(0xC8FFF0)
BODY, BODY_L, BODY_D, BODY_H = hx(0x4A5470), hx(0x667290), hx(0x343A56), hx(0x8592B0)
CAB, CAB_L = hx(0x3A4160), hx(0x566082)
GOLD = hx(0xF2C14E)
CREAM, CREAM_D, INK = hx(0xFBECC8), hx(0xE4C990), hx(0x2A2838)

def mix(a, b, k): return tuple(round(a[i] + (b[i] - a[i]) * k) for i in range(3))
def lighter(c, k): return mix(c, hx(0xFFF6D0), k)
def darker(c, k): return mix(c, hx(0x241848), k)

COLOURS = [("Red", 0xD8504A), ("Orange", 0xEE8A3A), ("Yellow", 0xE8C23A), ("Green", 0x58B45A),
           ("Teal", 0x38B4AC), ("Blue", 0x4A80DC), ("Purple", 0x8858CC), ("Pink", 0xE466A6)]

FONT = {  # 5x7
    "A": ["01110", "10001", "10001", "11111", "10001", "10001", "10001"],
    "F": ["11111", "10000", "11110", "10000", "10000", "10000", "10000"],
    "G": ["01110", "10001", "10000", "10111", "10001", "10001", "01110"],
    "L": ["10000", "10000", "10000", "10000", "10000", "10000", "11111"],
    "B": ["11110", "10001", "10001", "11110", "10001", "10001", "11110"],
    "C": ["01110", "10001", "10000", "10000", "10000", "10001", "01110"],
    "K": ["10001", "10010", "10100", "11000", "10100", "10010", "10001"],
    "M": ["10001", "11011", "10101", "10101", "10001", "10001", "10001"],
    "R": ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
    "S": ["01111", "10000", "10000", "01110", "00001", "00001", "11110"],
    "Z": ["11111", "00001", "00010", "00100", "01000", "10000", "11111"],
    "-": ["00000", "00000", "00000", "01110", "00000", "00000", "00000"],
}


class Canvas:
    def __init__(self, w, h, bg):
        self.im = Image.new("RGB", (w, h), bg)
        self.d = ImageDraw.Draw(self.im)

    def r(self, x, y, w, h, c):
        self.d.rectangle([x, y, x + w - 1, y + h - 1], fill=c)

    def keep(self, pts):
        return [(x, y, self.im.getpixel((x, y))) for x, y in pts]

    def restore(self, saved):
        for x, y, c in saved:
            self.im.putpixel((x, y), c)

    def text(self, s, x, y, c):
        for ch in s:
            for j, row in enumerate(FONT[ch]):
                for i, v in enumerate(row):
                    if v == "1":
                        self.im.putpixel((x + i, y + j), c)
            x += 6 if ch != "-" else 6


def plug(cv, cx, gy, col, label):
    """Face-on USB-A plug. cx: centre, gy: ground row, col: cable colour."""
    body, body_l, body_d, body_h = col, lighter(col, 0.28), darker(col, 0.32), lighter(col, 0.55)
    cab, cab_l = darker(col, 0.12), lighter(col, 0.3)
    y0 = gy - 35
    sh = 12
    ot = y0 + sh - 1

    corners = cv.keep([(cx - 17, y0), (cx + 16, y0)])
    cv.r(cx - 17, y0, 34, sh, OUT)
    cv.restore(corners)
    cv.r(cx - 16, y0 + 1, 32, sh - 2, SIL)
    cv.r(cx - 16, y0 + 1, 32, 2, SIL_L)
    cv.r(cx + 12, y0 + 3, 4, sh - 4, SIL_D)
    cv.r(cx - 16, ot - 1, 32, 1, SIL_D)
    for hx_ in (cx - 11, cx + 6):
        cv.r(hx_, y0 + 4, 5, 4, HOLE)
    cv.r(cx - 1, y0 + 9, 3, 1, HOLE)

    bx, bw = cx - 20, 40
    corners = cv.keep([(bx, ot), (bx + bw - 1, ot), (bx, ot + 14), (bx + bw - 1, ot + 14)])
    cv.r(bx, ot, bw, 15, OUT)
    cv.restore(corners)
    cv.r(bx + 1, ot + 1, bw - 2, 13, body)
    cv.r(bx + 1, ot + 1, 4, 13, body_l)
    cv.r(bx + 1, ot + 1, bw - 2, 1, body_h)
    cv.r(bx + bw - 8, ot + 2, 7, 12, body_d)
    cv.r(bx + 1, ot + 13, bw - 2, 1, body_d)
    px = cx - 14
    cv.r(px, ot + 2, 28, 11, OUT)
    cv.r(px + 1, ot + 3, 26, 9, CREAM)
    cv.r(px + 1, ot + 11, 26, 1, CREAM_D)
    cv.text(label, cx - (len(label) * 6 - 1) // 2, ot + 4, INK)

    cable_top = gy - 4
    n = cable_top - (ot + 15)
    cv.r(cx - 8, ot + 14, 16, cable_top - (ot + 14) + 1, OUT)
    cv.r(cx - 7, ot + 15, 14, n, body)
    cv.r(cx - 7, ot + 15, 3, n, body_l)
    cv.r(cx + 3, ot + 15, 4, n, body_d)
    cv.r(cx - 4, cable_top, 8, 4, OUT)
    cv.r(cx - 3, cable_top, 6, 4, cab)
    cv.r(cx - 3, cable_top, 1, 4, cab_l)


def pair(col, a_label, b_label):
    W, H, gy = 104, 46, 39
    cv = Canvas(W, H, SKY)
    cv.r(0, gy, W, H - gy, GRASS)
    cv.r(0, gy, W, 1, OUT)
    cv.r(0, gy + 3, W, H - gy - 3, DIRT)
    plug(cv, 26, gy, col, a_label)
    plug(cv, 78, gy, col, b_label)
    return cv.im


def main():
    scale, cols = 4, 2
    cells = [pair(hx(c), "A-F", "BACK") for _, c in COLOURS]
    w, h = cells[0].size
    pad, head, gap = 24, 34, 16
    rows = (len(cells) + cols - 1) // cols
    W = pad * 2 + cols * w * scale + (cols - 1) * gap
    Hh = pad + rows * (h * scale + head + gap)
    out = Image.new("RGB", (W, Hh), (30, 26, 36))
    d = ImageDraw.Draw(out)
    try:
        font = ImageFont.truetype("/System/Library/Fonts/Helvetica.ttc", 22)
    except Exception:
        font = ImageFont.load_default()
    for i, ((name, c), im) in enumerate(zip(COLOURS, cells)):
        x = pad + (i % cols) * (w * scale + gap)
        y = pad // 2 + (i // cols) * (h * scale + head + gap)
        d.rectangle([x, y + 6, x + 18, y + 24], fill=hx(c), outline=(240, 232, 216))
        d.text((x + 28, y + 4), name, fill=(240, 232, 216), font=font)
        out.paste(im.resize((w * scale, h * scale), Image.NEAREST), (x, y + head))
    out.save(os.path.join(HERE, "usb_plug_colours.png"))
    print("wrote", out.size)


main()
