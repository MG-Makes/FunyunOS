"""Mock-ups of more stylized SD cards for the games. Run: python3 design/sd_options.py
(needs Pillow and the fake card). Writes design/sd_options.png."""
import glob, os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = (26, 20, 36)
NAVY, GOLD, GOLD_HI, CREAM = (62, 76, 134), (255, 200, 60), (255, 228, 140), (255, 240, 214)


def shade(c, k):
    return tuple(int(v * (1 - k) + t * k) for v, t in zip(c, (40, 24, 90)))


def cut_shape(x0, y0, x1, y1, cut):
    """A card: rounded-off left corners, the top right corner cut."""
    return [(x0 + 1, y0), (x1 - cut, y0), (x1, y0 + cut), (x1, y1 - 1), (x1 - 1, y1), (x0 + 1, y1),
            (x0, y1 - 1), (x0, y0 + 1)]


def card(d, box, cut, fill, line=OUT):
    d.polygon(cut_shape(*box, cut), fill=fill, outline=line)


def art_in(art, w, h):
    a = art.copy()
    s = max(w / a.width, h / a.height)
    a = a.resize((max(w, round(a.width * s)), max(h, round(a.height * s))), Image.BOX)
    l, t = (a.width - w) // 2, (a.height - h) // 2
    return a.crop((l, t, l + w, t + h))


# All sizes are in half-size pixels (doubled at the end), about the size the game uses now.
def today(im, d, x, y, art, on):
    body = GOLD if on else NAVY
    card(d, (x, y, x + 37, y + 56), 6, body)
    for k in range(4):
        d.rectangle([x + 3 + k * 6, y + 2, x + 5 + k * 6, y + 5], fill=GOLD_HI, outline=OUT)
    im.paste(art_in(art, 30, 42), (x + 4, y + 10))
    d.rectangle([x + 3, y + 9, x + 34, y + 52], outline=OUT)


def all_art(im, d, x, y, art, on):
    """A: the box art is the card. Its own corner is cut, three gold ticks on top."""
    w, h = 36, 50
    if on:
        card(d, (x - 2, y - 2 + 6, x + w + 2, y + h + 2 + 6), 11, GOLD)
    m = Image.new("L", (w + 1, h + 1), 0)
    ImageDraw.Draw(m).polygon(cut_shape(0, 0, w, h, 10), fill=255)
    im.paste(art_in(art, w + 1, h + 1), (x, y + 6), m)
    d.polygon(cut_shape(x, y + 6, x + w, y + 6 + h, 10), outline=OUT)
    for k in range(3):
        d.rectangle([x + 4 + k * 7, y + 6, x + 7 + k * 7, y + 11], fill=GOLD, outline=OUT)


def offset(im, d, x, y, art, on):
    """B: a flat colour card peeking out behind the art."""
    card(d, (x + 7, y, x + 42, y + 48), 9, GOLD if on else (110, 134, 222))
    d.rectangle([x + 10, y + 2, x + 12, y + 3], fill=CREAM)
    d.rectangle([x + 15, y + 2, x + 17, y + 3], fill=CREAM)
    im.paste(art_in(art, 33, 45), (x + 1, y + 9))
    d.rectangle([x, y + 8, x + 34, y + 54], outline=OUT)


def big_contacts(im, d, x, y, art, on):
    """C: toy-like. A chunky rounded body and three fat gold pins."""
    body = GOLD if on else (232, 98, 108)
    card(d, (x, y + 5, x + 40, y + 58), 9, body)
    for k in range(3):
        d.rounded_rectangle([x + 4 + k * 9, y, x + 10 + k * 9, y + 11], 3, fill=GOLD_HI, outline=OUT)
    d.line([x + 3, y + 54, x + 37, y + 54], fill=shade(body, 0.3), width=2)
    im.paste(art_in(art, 32, 36), (x + 4, y + 15))
    d.rounded_rectangle([x + 3, y + 14, x + 37, y + 52], 2, outline=OUT)


def outline_only(im, d, x, y, art, on):
    """D: just a line in the card's shape, floating around the art, like an icon."""
    line = GOLD if on else CREAM
    d.line(cut_shape(x, y, x + 40, y + 58, 11) + [(x + 1, y)], fill=OUT, width=4)
    d.line(cut_shape(x, y, x + 40, y + 58, 11) + [(x + 1, y)], fill=line, width=2)
    for k in range(3):
        d.rectangle([x + 6 + k * 7, y + 4, x + 8 + k * 7, y + 9], fill=line)
    im.paste(art_in(art, 30, 40), (x + 5, y + 13))
    d.rectangle([x + 4, y + 12, x + 35, y + 53], outline=OUT)


def main():
    names = sorted(glob.glob(os.path.join(ROOT, "test/sdcard/Roms/*/Imgs/*.png")))
    arts = [Image.open(names[i]).convert("RGB") for i in (3, 200, 420, 640)]
    options = [("NOW", today), ("A  art is the card", all_art), ("B  card behind", offset),
               ("C  chunky toy", big_contacts), ("D  icon outline", outline_only)]
    row = 82
    im = Image.new("RGB", (320, row * len(options)))
    d = ImageDraw.Draw(im)
    labels = []
    for r, (name, fn) in enumerate(options):
        top = r * row
        d.rectangle([0, top, 319, top + row - 1], fill=(132, 188, 236))
        d.rectangle([0, top + 72, 319, top + row - 1], fill=(96, 176, 84))
        d.line([0, top + 72, 319, top + 72], fill=OUT)
        for i, art in enumerate(arts):
            on = i == 2
            x, y = 100 + i * 54, top + (4 if on else 10)
            d.ellipse([x + 6, top + 70, x + 34, top + 74], fill=(62, 128, 80))
            fn(im, d, x, y, art, on)
        labels.append((12, top * 2 + 66, name))
    big = im.resize((im.width * 2, im.height * 2), Image.NEAREST)
    bd = ImageDraw.Draw(big)
    font = ImageFont.load_default(size=20)
    for x, y, name in labels:
        bd.text((x, y), name, font=font, fill=(255, 255, 255), stroke_width=3, stroke_fill=OUT)
    big.save(os.path.join(ROOT, "design", "sd_options.png"))


if __name__ == "__main__":
    main()
