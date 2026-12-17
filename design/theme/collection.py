"""The "My Consoles / No touching!" sticky note, taped on an angle to a couple of blocks.

Half-size pixels. Like the CRT note, only the sheet turns; the writing and tape stay straight
and step up with it. Run: python3 design/theme/collection.py   (needs Pillow). Writes collection_options.png.
"""
import math, os
from PIL import Image, ImageDraw
from crt import HERE, ROOT, GROUND, OUT, text, shade, desk, PAPER, PAPER_LINE, PENCIL, RED, TAPE
from chest import label

os.chdir(os.path.join(ROOT, "design", "character"))
import anim as a

ANGLE = 1.5
NW, NH = 88, 26


def wood_block(d, x0, y1, w, h, col):
    y0 = y1 - h
    d.rectangle([x0, y0, x0 + w, y1], fill=col, outline=OUT)
    d.line([x0 + 1, y0 + 1, x0 + w - 1, y0 + 1], fill=shade(col, 30))
    d.rectangle([x0 + w - 3, y0 + 1, x0 + w - 1, y1 - 1], fill=shade(col, -35))
    for gy in range(y0 + 6, y1 - 2, 9):
        d.line([x0 + 3, gy, x0 + w - 6, gy + (1 if gy % 2 else 0)], fill=shade(col, -20))
    return y0


def sheet(d, x0, y0, paper=True, lift=lambda dx: 0):
    if paper:
        d.rectangle([x0, y0, x0 + NW, y0 + NH], fill=PAPER, outline=OUT)
        d.line([x0 + 1, y0 + NH - 1, x0 + NW - 1, y0 + NH - 1], fill=shade(PAPER, -18))
        for k in range(1):
            d.line([x0 + 2, y0 + 12 + k * 14, x0 + NW - 2, y0 + 12 + k * 14], fill=PAPER_LINE)
        d.line([x0 + 6, y0 + 1, x0 + 6, y0 + NH - 1], fill=(244, 170, 170))
        return
    L = lambda x: -lift(x - x0)
    text(d, x0 + 11, y0 + 4 + L(x0 + 30), "My Consoles", PENCIL)
    nx = x0 + 11; ny = y0 + 14 + L(x0 + 30)
    ex = text(d, nx, ny, "No touching!", RED)
    d.line([nx, ny + 9, ex - 2, ny + 9 + L(ex) - L(nx)], fill=RED)
    tx = x0 + NW // 2; ty = y0 + L(tx)
    d.rectangle([tx - 9, ty - 5, tx + 9, ty + 2], fill=TAPE)
    d.line([tx - 9, ty - 5, tx - 9, ty + 2], fill=shade(TAPE, -40))
    d.line([tx + 9, ty - 5, tx + 9, ty + 2], fill=shade(TAPE, -40))


def note(im, x0, y0, angle=ANGLE):
    M = 10
    tmp = Image.new("RGBA", (NW + 2 * M + 1, NH + 2 * M + 1))
    sheet(ImageDraw.Draw(tmp), M, M)
    im.alpha_composite(tmp.rotate(angle, resample=Image.NEAREST, center=(M, M)), (x0 - M, y0 - M))
    t = math.tan(math.radians(angle))
    sheet(ImageDraw.Draw(im), x0, y0, paper=False, lift=lambda dx: round(dx * t))


def small_sheet(d, x0, y0, w, h, word, paper=True, lift=lambda dx: 0, text_y=6, line_y=14, tape_top=5):
    """A short note with one word on it: the same paper, blue lines, red margin line,
    pencil and tape as the "My Consoles" note."""
    if paper:
        d.rectangle([x0, y0, x0 + w, y0 + h], fill=PAPER, outline=OUT)
        d.line([x0 + 1, y0 + h - 1, x0 + w - 1, y0 + h - 1], fill=shade(PAPER, -18))
        for ly in range(y0 + line_y, y0 + h - 1, 7):
            d.line([x0 + 2, ly, x0 + w - 2, ly], fill=PAPER_LINE)
        d.line([x0 + 4, y0 + 1, x0 + 4, y0 + h - 1], fill=(244, 170, 170))
        return
    L = lambda x: -lift(x - x0)
    text(d, x0 + 7, y0 + text_y + L(x0 + w // 2), word, PENCIL)
    tx = x0 + w // 2; ty = y0 + L(tx)
    d.rectangle([tx - 9, ty - tape_top, tx + 9, ty + 2], fill=TAPE)
    d.line([tx - 9, ty - tape_top, tx - 9, ty + 2], fill=shade(TAPE, -40))
    d.line([tx + 9, ty - tape_top, tx + 9, ty + 2], fill=shade(TAPE, -40))


def small_note(im, x0, y0, w, h, word, angle=ANGLE, **kw):
    M = 10
    tmp = Image.new("RGBA", (w + 2 * M + 1, h + 2 * M + 1))
    small_sheet(ImageDraw.Draw(tmp), M, M, w, h, word, **kw)
    im.alpha_composite(tmp.rotate(angle, resample=Image.NEAREST, center=(M, M)), (x0 - M, y0 - M))
    t = math.tan(math.radians(angle))
    small_sheet(ImageDraw.Draw(im), x0, y0, w, h, word, paper=False, lift=lambda dx: round(dx * t), **kw)


def opt_a(im, d, x):
    """Two blocks side by side, note across both."""
    wood_block(d, x, GROUND, 44, 40, (214, 160, 100))
    wood_block(d, x + 45, GROUND, 58, 46, (190, 136, 84))
    note(im, x + 6, GROUND - 38)


def opt_b(im, d, x):
    """Two blocks stacked, the top one shifted, note on the bottom one."""
    top0 = wood_block(d, x, GROUND, 94, 38, (214, 160, 100))
    wood_block(d, x + 20, top0, 46, 28, (190, 136, 84))
    note(im, x + 5, GROUND - 35)


def opt_c(im, d, x):
    """A long block on two small ones, note on the long one."""
    wood_block(d, x + 4, GROUND, 26, 22, (190, 136, 84))
    wood_block(d, x + 66, GROUND, 26, 22, (190, 136, 84))
    wood_block(d, x, GROUND - 22, 96, 40, (214, 160, 100))
    note(im, x + 6, GROUND - 57)


def main():
    from chest import chest_c
    PANEL = 190
    opts = [("A side by side", opt_a), ("B stacked", opt_b), ("C on two legs", opt_c)]
    im = Image.new("RGBA", (PANEL * 4, 240))
    bg = Image.new("RGBA", (320, 240)); desk(ImageDraw.Draw(bg))
    for x in range(0, im.width, 160): im.paste(bg, (x, 0))
    d = ImageDraw.Draw(im)
    hero = a.standing()
    for i, (lbl, fn) in enumerate(opts):
        x = i * PANEL
        im.alpha_composite(hero, (x + 26 - a.CX, GROUND - a.G - 1))
        fn(im, d, x + 56)
        label(im, x + 6, 222, lbl, (255, 240, 220))
    x = 3 * PANEL                                  # the chest, fixed
    chest_c(im, d, x + 20, False); chest_c(im, d, x + 100, True)
    label(im, x + 6, 222, "chest C, no gap", (255, 240, 220))
    out = im.crop((0, 130, im.width, 240))
    out.resize((out.width * 2, out.height * 2), Image.NEAREST).save(os.path.join(HERE, "collection_options.png"))


if __name__ == "__main__":
    main()
