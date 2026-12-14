"""Draws device/App/FunyunOS/icon.png: the white handheld from the door home,
in the game's chunky style. Run: python3 tools/make_icon.py"""
from PIL import Image, ImageDraw

S = 4  # each block is 4x4 pixels; the icon is 18 x 18 blocks = 72 x 72
INK, BODY, TOP, SIDE = (30, 22, 32), (244, 242, 238), (255, 255, 255), (212, 208, 228)
SCREEN, EYE, PAD, BTN, BLUSH = (42, 42, 54), (255, 255, 255), (106, 100, 120), (192, 72, 90), (255, 138, 168)

img = Image.new("RGBA", (18 * S, 18 * S), (0, 0, 0, 0))
d = ImageDraw.Draw(img)

def b(x, y, w, h, c):
    d.rectangle([x * S, y * S, (x + w) * S - 1, (y + h) * S - 1], fill=c)

b(2, 0, 14, 18, INK)
b(3, 1, 12, 16, BODY)
b(3, 1, 12, 1, TOP)
b(13, 1, 2, 16, SIDE)
b(4, 3, 10, 7, SCREEN)
b(6, 5, 2, 3, EYE)
b(10, 5, 2, 3, EYE)
b(5, 8, 1, 1, BLUSH)
b(12, 8, 1, 1, BLUSH)
b(4, 13, 3, 1, PAD)
b(5, 12, 1, 3, PAD)
b(11, 12, 2, 2, BTN)
b(13, 14, 1, 1, BTN)
img.save("device/App/FunyunOS/icon.png")
