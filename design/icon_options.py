"""Mock-ups for the app icon Onion shows. Run: python3 design/icon_options.py
(needs Pillow). Writes design/icon_options.png. Each icon is 72 x 72."""
import os, re
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = open(os.path.join(ROOT, "src/sprites.c")).read()
INK, BODY, TOP, SIDE = (30, 22, 32), (244, 242, 238), (255, 255, 255), (212, 208, 228)
SCREEN, WHITE, PAD, BTN, BLUSH = (42, 42, 54), (255, 255, 255), (106, 100, 120), (192, 72, 90), (255, 138, 168)


def table(name):
    body = SRC.split(name, 1)[1].split("= {", 1)[1].split("};", 1)[0]
    return [tuple(int(v) for v in m.split(",") if v.strip()) for m in re.findall(r"\{([^{}]*)\}", body)]


PAL = [tuple(int(h, 16).to_bytes(3, "big")) for h in
       re.findall(r"0x([0-9A-F]{6})", SRC.split("sprite_palette", 1)[1].split("};", 1)[0])]
RUNS, FRAMES, ANIMS = table("sprite_runs[]"), table("sprite_frames[]"), table("sprite_anims[]")
NAMES = re.search(r"enum \{(.*?)\}", open(os.path.join(ROOT, "src/sprites.h")).read()).group(1).split(", ")


def sprite(anim, frame=0, face=1):
    """A character drawing from the game, in half-size pixels, cut to size."""
    first, count, faces = ANIMS[[n.strip() for n in NAMES].index(anim)]
    start, n = FRAMES[first + (face if faces == 3 else 0) * count + frame % count]
    im = Image.new("RGBA", (128, 128))
    d = ImageDraw.Draw(im)
    for x, y, length, colour in RUNS[start:start + n]:
        d.line([(64 + x, 100 + y), (64 + x + length - 1, 100 + y)], fill=PAL[colour] + (255,))
    return im.crop(im.getbbox())


def icon_from(im, scale, dy=0):
    big = im.resize((im.width * scale, im.height * scale), Image.NEAREST)
    out = Image.new("RGBA", (72, 72))
    out.alpha_composite(big.crop((max(0, (big.width - 72) // 2), 0, max(0, (big.width - 72) // 2) + min(72, big.width),
                                  min(72, big.height))), (max(0, (72 - big.width) // 2), max(0, (72 - big.height) // 2) + dy))
    return out


def smiling_handheld():
    """Today's icon with happy eyes, a smile and the red cap."""
    s = 4
    im = Image.new("RGBA", (72, 72))
    d = ImageDraw.Draw(im)

    def b(x, y, w, h, c):
        d.rectangle([x * s, y * s, (x + w) * s - 1, (y + h) * s - 1], fill=c)

    b(2, 1, 14, 17, INK)
    b(3, 2, 12, 15, BODY)
    b(13, 2, 2, 15, SIDE)
    b(4, 4, 10, 7, SCREEN)
    for ex in (5, 10):                      # ^ ^
        b(ex + 1, 5, 1, 1, WHITE)
        b(ex, 6, 1, 1, WHITE)
        b(ex + 2, 6, 1, 1, WHITE)
    b(7, 9, 4, 1, WHITE)                    # the smile
    b(6, 8, 1, 1, WHITE)
    b(11, 8, 1, 1, WHITE)
    b(4, 14, 3, 1, PAD)
    b(5, 13, 1, 3, PAD)
    b(11, 13, 2, 2, BTN)
    b(13, 15, 1, 1, BTN)
    b(3, 0, 10, 4, INK)                     # the cap, tipped to the left
    b(4, 1, 8, 2, (216, 62, 72))
    b(1, 2, 5, 2, INK)
    b(2, 2, 3, 1, (150, 36, 52))
    return im


def head():
    """Close up: cap and happy face."""
    s = sprite("ANIM_STAND")
    s = s.crop((0, 0, s.width, min(s.height, 24)))
    # keep the head and cap, not the tops of the gloves beside it
    d = ImageDraw.Draw(s)
    d.rectangle([0, 19, 3, s.height], fill=(0, 0, 0, 0))
    d.rectangle([s.width - 4, 19, s.width, s.height], fill=(0, 0, 0, 0))
    return icon_from(s.crop(s.getbbox()), 3)


def main():
    old = Image.open(os.path.join(ROOT, "device/App/FunyunOS/icon.png")).convert("RGBA")
    options = [("Now", old), ("A  smiling handheld", smiling_handheld()), ("B  close up", head()),
               ("C  whole guy", icon_from(sprite("ANIM_STAND"), 2)), ("D  waving", icon_from(sprite("ANIM_WAVE"), 2))]
    sheet = Image.new("RGB", (len(options) * 210, 284), (38, 32, 52))
    d = ImageDraw.Draw(sheet)
    font = ImageFont.load_default(size=16)
    for i, (name, im) in enumerate(options):
        big = im.resize((144, 144), Image.NEAREST)
        sheet.paste(big, (i * 210 + 33, 16), big)
        sheet.paste(im, (i * 210 + 69, 172), im)      # the size on the Miyoo
        d.text((i * 210 + 105, 272), name, font=font, fill=(255, 240, 214), anchor="ms")
    sheet.save(os.path.join(ROOT, "design", "icon_options.png"))


if __name__ == "__main__":
    main()
