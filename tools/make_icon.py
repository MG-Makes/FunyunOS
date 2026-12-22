"""Draws device/App/FunyunOS/icon.png: a close-up of the character's face and
red cap, taken from the game's own drawing in src/sprites.c.
src/appicon.c draws the same picture in the player's colours: change both.
Run: python3 tools/make_icon.py (needs Pillow)."""
import os, re
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SIZE, SCALE = 72, 3   # the icon Onion shows, and screen pixels per art pixel
ROWS = 24             # art rows from the tip of the cap to just under the screen


def read(path):
    with open(os.path.join(ROOT, path)) as f:
        return f.read()


SRC = read("src/sprites.c")


def table(name):
    body = SRC.split(name, 1)[1].split("= {", 1)[1].split("};", 1)[0]
    return [tuple(int(v) for v in m.split(",") if v.strip()) for m in re.findall(r"\{([^{}]*)\}", body)]


def standing_happy():
    """The standing drawing with the happy face, in art pixels, cut to size."""
    pal = [tuple(bytes.fromhex(h)) for h in
           re.findall(r"0x([0-9A-F]{6})", SRC.split("sprite_palette", 1)[1].split("};", 1)[0])]
    names = [n.strip() for n in re.search(r"enum \{(.*?)\}", read("src/sprites.h")).group(1).split(",")]
    first, count, faces = table("sprite_anims[]")[names.index("ANIM_STAND")]
    start, n = table("sprite_frames[]")[first + (count if faces == 3 else 0)]
    im = Image.new("RGBA", (128, 128))
    d = ImageDraw.Draw(im)
    for x, y, length, colour in table("sprite_runs[]")[start:start + n]:
        d.line([(64 + x, 100 + y), (64 + x + length - 1, 100 + y)], fill=pal[colour] + (255,))
    return im.crop(im.getbbox())


def main():
    s = standing_happy()
    s = s.crop((0, 0, s.width, ROWS))
    # The tops of the gloves reach up beside the head: keep only what's within
    # the head's own width on the lower rows. The head is measured at the screen.
    mid = [x for x in range(s.width) if s.getpixel((x, 14))[3]]
    d = ImageDraw.Draw(s)
    d.rectangle([0, 17, mid[0] - 1, ROWS], fill=(0, 0, 0, 0))
    d.rectangle([mid[-1] + 1, 17, s.width, ROWS], fill=(0, 0, 0, 0))
    s = s.crop(s.getbbox())
    big = s.resize((s.width * SCALE, s.height * SCALE), Image.NEAREST)
    icon = Image.new("RGBA", (SIZE, SIZE))
    icon.alpha_composite(big, ((SIZE - big.width) // 2, (SIZE - big.height) // 2))
    icon.save(os.path.join(ROOT, "device/App/FunyunOS/icon.png"))


if __name__ == "__main__":
    main()
