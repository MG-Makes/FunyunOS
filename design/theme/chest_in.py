"""Going into the favorites chest: he turns, the lid pops open, he jumps, flips and is pulled in,
the lid shuts, and the wipe closes on the star. Same moves and timing as pull.py.

Half-size pixels. Run: python3 design/theme/chest_in.py   (needs Pillow)
Writes chest_in.gif (40 ms a frame) and chest_in_frames.png.
"""
import os
from PIL import Image, ImageDraw
from crt import HERE, ROOT, GROUND, W, H, desk
import chest as C

os.chdir(os.path.join(ROOT, "design", "character"))
import anim as a, anim4 as A4

X0 = 140                 # chest's left edge
CW = 58
CX = X0 + CW // 2
TOP = GROUND - 32        # top of the box, the mouth he goes into
GLOW = [(255, 236, 170), (255, 222, 130)]


def scene(pose="front", h=0, lid="closed", suck=0, wipe=0, spin=None):
    im = Image.new("RGBA", (W, H)); d = ImageDraw.Draw(im)
    desk(d)
    C.chest_c(im, d, X0, lid == "open")
    if pose == "front":
        im.alpha_composite(a.standing(), (CX - a.CX, GROUND - a.G - 1))
    elif pose == "none":
        pass
    elif spin is not None:
        c = (CX, GROUND - 1 - h)
        im.alpha_composite(A4.SPIN[spin % 4], (c[0] - 40, c[1] - 40))
        A4.swoosh(spin % 4)(ImageDraw.Draw(im), c[0], c[1])
    elif not suck:
        im.alpha_composite(A4.back(), (CX - a.CX, GROUND - a.G - 1 - h))
    else:
        spr = A4.back(); spr = spr.crop(spr.getbbox())
        sw, sh = max(3, int(spr.width * (1 - suck))), int(spr.height * (1 + suck))
        spr = spr.resize((sw, sh), Image.NEAREST)
        y0 = TOP - sh + int(sh * suck)
        spr = spr.crop((0, 0, sw, max(1, TOP - 2 - y0)))
        im.alpha_composite(spr, (CX - sw // 2, y0))
        d = ImageDraw.Draw(im)
        for k in (-1, 1):
            d.line([(CX + k * 14, TOP - 18), (CX + k * 6, TOP - 8)], fill=GLOW[1])
            d.line([(CX + k * 20, TOP - 6), (CX + k * 10, TOP - 4)], fill=GLOW[1])
    if wipe:
        m = Image.new("L", (W, H), 255)
        sy = TOP - 8                      # the star on the shut lid
        ImageDraw.Draw(m).ellipse([CX - wipe, sy - wipe, CX + wipe, sy + wipe], fill=0)
        im.paste((30, 22, 32, 255), (0, 0), m)
    return im.resize((W * 2, H * 2), Image.NEAREST)


# he is already standing in front of the chest, as with the cartridges
seq = [scene()] * 8
seq += [scene("back")]
seq += [scene("back", lid="open")] * 2                       # lid pops open
CH = 40
for h in (CH * 3 // 10, CH * 6 // 10, CH * 85 // 100):
    seq.append(scene("back", h=h, lid="open"))
for n, h in enumerate(CH + k for k in (36, 50, 58, 60, 56, 48, 36, 22)):
    seq.append(scene("back", h=h, lid="open", spin=n))
for s_ in (0.25, 0.5, 0.75, 0.9):
    seq.append(scene("back", lid="open", suck=s_))
seq += [scene("none", lid="closed")] * 2                     # lid slams shut
for r in (140, 90, 50, 20, 1):
    seq.append(scene("none", lid="closed", wipe=r))
seq += [seq[-1]] * 8
pal = [f.convert("P", palette=Image.ADAPTIVE) for f in seq]
pal[0].save(os.path.join(HERE, "chest_in.gif"), save_all=True, append_images=pal[1:], duration=40, loop=0)
sheet = Image.new("RGB", (640 * 4 + 24, 480), (40, 30, 40))
for i, k in enumerate([0, 10, 19, 26]):
    sheet.paste(seq[k], (i * 648, 0))
sheet.save(os.path.join(HERE, "chest_in_frames.png"))
print(len(seq), "frames")
