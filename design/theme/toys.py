"""Small toys that stand on the desk between the cartridge holders.

Half-size pixels, like the other foreground art. Each function draws one toy with its
left edge at x0, standing on the desk. export_game.py saves them as toy1.png to toy4.png.
"""
from crt import GROUND, OUT, shade


def duck(d, x0):
    yellow, orange = (250, 208, 70), (240, 130, 50)
    d.ellipse([x0, GROUND - 20, x0 + 34, GROUND], fill=yellow, outline=OUT)            # body
    d.polygon([(x0 + 2, GROUND - 14), (x0 - 4, GROUND - 24), (x0 + 10, GROUND - 17)], fill=yellow, outline=OUT)  # tail
    d.ellipse([x0 + 16, GROUND - 36, x0 + 36, GROUND - 16], fill=yellow, outline=OUT)  # head
    d.polygon([(x0 + 35, GROUND - 28), (x0 + 44, GROUND - 26), (x0 + 35, GROUND - 22)], fill=orange, outline=OUT)
    d.rectangle([x0 + 28, GROUND - 31, x0 + 30, GROUND - 28], fill=OUT)
    d.point((x0 + 28, GROUND - 31), fill=(255, 255, 255))
    d.arc([x0 + 6, GROUND - 17, x0 + 24, GROUND - 5], 20, 160, fill=shade(yellow, -55))  # wing
    d.arc([x0 + 19, GROUND - 34, x0 + 31, GROUND - 22], 180, 270, fill=shade(yellow, 45))


def jack(d, x0):
    """A jack-in-the-box, shut, with its crank."""
    red, blue, gold = (226, 92, 78), (80, 130, 210), (250, 204, 80)
    top = GROUND - 30
    d.rectangle([x0, top, x0 + 30, GROUND], fill=blue, outline=OUT)
    d.rectangle([x0 - 1, top - 4, x0 + 31, top], fill=red, outline=OUT)                # lid
    d.line([x0 + 1, top - 3, x0 + 29, top - 3], fill=shade(red, 35))
    d.polygon([(x0 + 15, top + 5), (x0 + 24, top + 15), (x0 + 15, top + 25), (x0 + 6, top + 15)], fill=gold, outline=OUT)
    d.line([x0 + 30, top + 15, x0 + 37, top + 15], fill=OUT, width=2)                   # crank
    d.line([x0 + 37, top + 8, x0 + 37, top + 15], fill=OUT, width=2)
    d.ellipse([x0 + 34, top + 4, x0 + 41, top + 11], fill=red, outline=OUT)


def rocket(d, x0):
    white, red, glass = (236, 236, 244), (226, 92, 78), (150, 210, 240)
    cx = x0 + 14
    d.polygon([(cx - 9, GROUND - 18), (cx - 16, GROUND), (cx - 6, GROUND - 6)], fill=red, outline=OUT)
    d.polygon([(cx + 9, GROUND - 18), (cx + 16, GROUND), (cx + 6, GROUND - 6)], fill=red, outline=OUT)
    d.ellipse([cx - 10, GROUND - 52, cx + 10, GROUND - 4], fill=white, outline=OUT)
    d.chord([cx - 10, GROUND - 52, cx + 10, GROUND - 4], 233, 307, fill=red, outline=OUT)
    d.ellipse([cx - 5, GROUND - 33, cx + 5, GROUND - 23], fill=glass, outline=OUT)
    d.point((cx - 2, GROUND - 31), fill=(255, 255, 255))
    d.line([cx + 6, GROUND - 36, cx + 6, GROUND - 14], fill=shade(white, -35))
    d.rectangle([cx - 4, GROUND - 5, cx + 4, GROUND - 2], fill=(120, 120, 140), outline=OUT)


def yoyo(d, x0):
    """A yo-yo resting on its edge with its string curled on the desk."""
    green, gold = (90, 180, 110), (250, 204, 80)
    d.line([x0 + 20, GROUND - 24, x0 + 32, GROUND - 14, x0 + 30, GROUND - 4, x0 + 40, GROUND - 1], fill=OUT)
    d.ellipse([x0 + 38, GROUND - 6, x0 + 44, GROUND], outline=OUT)                      # finger loop
    d.ellipse([x0, GROUND - 26, x0 + 26, GROUND], fill=green, outline=OUT)
    d.ellipse([x0 + 6, GROUND - 20, x0 + 20, GROUND - 6], fill=gold, outline=OUT)
    d.rectangle([x0 + 11, GROUND - 15, x0 + 15, GROUND - 11], fill=shade(gold, -60))
    d.arc([x0 + 2, GROUND - 24, x0 + 24, GROUND - 2], 180, 270, fill=shade(green, 50))


TOYS = (duck, jack, rocket, yoyo)
