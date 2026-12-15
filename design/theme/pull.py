"""Going into a console: he turns his back, double-jumps with the flip and is pulled into the cartridge top.

Half-size pixels. Run: python3 design/theme/pull.py   (needs Pillow)
Writes pull.gif (40 ms a frame) and pull_still.png.
The console on top of each cartridge is a placeholder; the game draws its real console there.
"""
import os
from PIL import Image, ImageDraw
from crt import HERE, ROOT, GROUND, W, H, OUT, text, shade, desk, PAPER
import cart as K

os.chdir(os.path.join(ROOT, "design", "character"))
import anim as a, anim4 as A4

GLOW = [(255, 236, 170), (255, 222, 130)]
NAMES = ["GB", "SEGACD", "MD", "GBA", "NEOGEO", "FC"]
WANT = [20, 34, 22, 26, 36, 24]   # the size each one would like; never below what its name needs   # Onion's short folder labels, as on the doors today
WALL_FRAC = 0.6                                   # walls a bit over half the tallest cartridge
PICK = 3


def layout():
    pad, wall = 8, 6
    x = 40; xs, walls = [], [x - pad // 2 - wall // 2]
    for w, *_ in K.SLIM:
        xs.append(x); x += w + pad + wall; walls.append(x - pad // 2 - wall // 2 - 1)
    return xs, walls


def side_name(im, x0, bot, w, col, name):
    """The name turned to read bottom to top, low on the cartridge."""
    t = Image.new("RGBA", (len(name) * 6, 8)); td = ImageDraw.Draw(t)
    ink = (40, 30, 50) if sum(col) > 420 else PAPER
    text(td, 0, 0, name, ink)
    t = t.transpose(Image.ROTATE_90)
    im.alpha_composite(t, (x0 + w // 2 - 3, bot - 6 - t.height))


ICON_MAX = 16      # the icon's short side (across the cartridge) never gets bigger than this
ICON_PAD = 4       # space between the icon and each side of the cartridge
NAME_MAX = 6       # longest short label, e.g. SEGACD or NEOGEO: 6 letters = 35 px
TEX_MIN = 8        # at least this much texture shows above the icon


def name_len(n):
    return n * 6 - 1


def icon_box(x0, top, w, name):
    """The sideways console: just above the space for this cartridge's own name."""
    bot = top + w * 3
    s = min(ICON_MAX, w - 2 * ICON_PAD)
    long_ = s * 3 // 2
    cx = x0 + w // 2
    y1 = bot - 4 - name_len(len(name)) - 4
    return (cx - s // 2, y1 - long_, cx - s // 2 + s, y1)


def needed_height(w, name):
    s = min(ICON_MAX, w - 2 * ICON_PAD)
    return 10 + TEX_MIN + 4 + s * 3 // 2 + 4 + name_len(len(name)) + 4


def min_w(name):
    """Narrowest cartridge that keeps the 1:3 shape and fits the icon, texture and this name."""
    return next(w for w in range(12, 80) if w * 3 >= needed_height(w, name))


K.SLIM = [(max(want, min_w(n)),) + tuple(sl[1:]) for want, n, sl in zip(WANT, NAMES, K.SLIM)]


def console(im, box):
    """Placeholder console drawn lying down, then turned like the name."""
    bw, bh = box[3] - box[1], box[2] - box[0]          # drawn landscape, turned upright
    t = Image.new("RGBA", (bw + 1, bh + 1)); td = ImageDraw.Draw(t)
    td.rectangle([0, 0, bw, bh], fill=(150, 150, 172), outline=OUT)
    td.rectangle([3, 3, bw - 3 - bw // 4, bh - 3], fill=(70, 84, 104))
    td.ellipse([bw - 2 - bw // 5, bh // 2 - 2, bw - 2, bh // 2 + 2], fill=(220, 90, 90))
    im.alpha_composite(t.transpose(Image.ROTATE_90), (box[0], box[1]))


def scene(pose="front", h=0, glow=3, suck=0, wipe=0, spin=None):
    im = Image.new("RGBA", (W, H)); d = ImageDraw.Draw(im)
    desk(d)
    xs, walls = layout()
    wall_h = int(max(w for w, *_ in K.SLIM) * 3 * WALL_FRAC)
    hx0, hx1 = walls[0] - 4, walls[-1] + 4
    K.cubbies(d, hx0, hx1, walls, wall_h, wall_h)
    bot = K.GROUND - K.BASE - 1
    w = K.SLIM[PICK][0]
    cx = xs[PICK] + w // 2
    top = bot - w * 3
    if glow:
        for r, c in zip((glow + 3, glow), GLOW):
            d.rounded_rectangle([xs[PICK] - r, top - 12 - r, xs[PICK] + w + r, bot], 5, fill=c)
    for i, (xx, s) in enumerate(zip(xs, K.SLIM)):
        ib = icon_box(xx, bot - s[0] * 3, s[0], NAMES[i])
        K.slim(d, xx, bot, *s, bg=(255, 238, 208), tex_end=ib[1] - 4)
        side_name(im, xx, bot, s[0], s[1], NAMES[i])
        console(im, ib); d = ImageDraw.Draw(im)
    K.fronts(d, hx0, hx1, walls, wall_h)
    if pose == "front":
        im.alpha_composite(a.standing(), (cx - a.CX, GROUND - a.G - 1))
    elif spin is not None:     # the double-jump flip: quarter turns of the tuck, with the swoosh
        c = (cx, GROUND - 1 - h)
        im.alpha_composite(A4.SPIN[spin % 4], (c[0] - 40, c[1] - 40))
        A4.swoosh(spin % 4)(ImageDraw.Draw(im), c[0], c[1])
    elif not suck:
        im.alpha_composite(A4.back(), (cx - a.CX, GROUND - a.G - 1 - h))
    else:   # thin and tall, feet first into the console spot on top; hidden below it
        spr = A4.back(); spr = spr.crop(spr.getbbox())
        sw, sh = max(3, int(spr.width * (1 - suck))), int(spr.height * (1 + suck))
        spr = spr.resize((sw, sh), Image.NEAREST)
        mouth = top
        y0 = mouth - sh + int(sh * suck)
        spr = spr.crop((0, 0, sw, max(1, mouth - y0)))
        im.alpha_composite(spr, (cx - sw // 2, y0))
        d = ImageDraw.Draw(im)
        for k in (-1, 1):
            d.line([(cx + k * 14, mouth - 16), (cx + k * 6, mouth - 6)], fill=GLOW[1])
            d.line([(cx + k * 18, mouth - 4), (cx + k * 9, mouth - 2)], fill=GLOW[1])
    if wipe:
        m = Image.new("L", (W, H), 255)
        b = icon_box(xs[PICK], top, w, NAMES[PICK]); iy = (b[1] + b[3]) // 2
        ImageDraw.Draw(m).ellipse([cx - wipe, iy - wipe, cx + wipe, iy + wipe], fill=0)
        im.paste((30, 22, 32, 255), (0, 0), m)
    return im.resize((W * 2, H * 2), Image.NEAREST)


seq = [scene()] * 8                                         # standing, before Up
seq += [scene("back", glow=4)]                              # turns his back
CH = K.SLIM[PICK][0] * 3 + 8      # jump heights follow the picked cartridge
for h in (CH * 3 // 10, CH * 6 // 10, CH * 85 // 100):                                      # first jump
    seq.append(scene("back", h=h, glow=5))
for n, h in enumerate(CH + k for k in (36, 50, 58, 60, 56, 48, 36, 22)):   # double jump: two flips
    seq.append(scene("back", h=h, glow=6, spin=n))
for s_ in (0.25, 0.5, 0.75, 0.9):                          # pulled in at the console spot
    seq.append(scene("back", glow=7, suck=s_))
for r in (140, 90, 50, 20, 1):                              # wipe closes on the console
    seq.append(scene("back", glow=7, suck=0.95, wipe=r))
seq += [seq[-1]] * 8
pal = [f.convert("P", palette=Image.ADAPTIVE) for f in seq]
pal[0].save(os.path.join(HERE, "pull.gif"), save_all=True, append_images=pal[1:], duration=40, loop=0)
sheet = Image.new("RGB", (640 * 4 + 24, 480), (40, 30, 40))
for i, f in enumerate([seq[0], seq[12], seq[18], seq[22]]):
    sheet.paste(f, (i * 648, 0))
sheet.save(os.path.join(HERE, "pull_frames.png"))
print("wrote pull.gif, pull_frames.png; widths:", [w for w, *_ in K.SLIM], "min for 2/3/6 letters:", min_w("GB"), min_w("GBA"), min_w("SEGACD"))
