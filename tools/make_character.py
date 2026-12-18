#!/usr/bin/env python3
"""Turns the character drawings in design/character/ into src/sprites.c.

Run it after changing the art: python3 tools/make_character.py
It needs Pillow. The game itself only needs the file it writes, which is
committed, so neither build needs Python or Pillow.
"""
import os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ART = os.path.join(ROOT, "design", "character")
os.chdir(ART)
sys.path.insert(0, ART)
sys.dont_write_bytecode = True

import anim as a, anim2 as b, anim3 as c, anim4 as m, teeter as t
from PIL import Image, ImageDraw

# The game draws its own shadow and dust.
a.puff = lambda *args: None
c.shadow = lambda *args: None

FACE = None          # the face to draw in place of the normal one
front_head, side_head = a.head, c.head

def front(x, top, bw=17, bh=18, eyes="normal", capdy=0):
    return front_head(x, top, bw, bh, FACE if FACE and eyes == "normal" else eyes, capdy)

def side(x, top, eyes="normal", capdy=0, bh=18):
    eyes = FACE if FACE and eyes == "normal" else eyes
    if eyes not in ("happy", "heart"):
        return side_head(x, top, eyes, capdy, bh)
    im = side_head(x, top, "normal", capdy, bh)
    from PIL import ImageDraw
    d = ImageDraw.Draw(im)
    ey = top + 5
    d.rectangle([x + 3, ey, x + 11, ey + 3], fill=a.SCR)
    for e in (x + 3, x + 8):
        if eyes == "happy":
            d.line([(e, ey + 2), (e + 1, ey + 1), (e + 2, ey + 2)], fill=a.W)
        else:
            for j, row in enumerate(("#.#.", "###", ".#.")):
                for i, ch in enumerate(row[:3]):
                    if ch == "#":
                        d.point((e + i, ey + j), fill=(255, 106, 154, 255))
    return im

a.head, c.head = front, side

def air(bw, bh, legs, arms, eyes="normal", capdy=0):
    return a.air(0, bw, bh, legs, arms, eyes, capdy)

GLOW = (255, 190, 104, 255)

def bake(sprite, h=0, tint=0, fx=(), fx_y=None):
    """A move's picture with its height, doorway light and effects built in."""
    im = a.new()
    im.alpha_composite(sprite, (0, -h)) if h else im.alpha_composite(sprite)
    d = ImageDraw.Draw(im)
    for f in fx:
        f(d, a.CX, a.G - h if fx_y is None else fx_y)
    if tint:    # done when the colours are listed, so it works on any colour
        assert not fx
        im.info["tint"] = tint
    return im

def pin(cap):
    return m.front(15, 21, 7, ((-1, -6), (1, -6)), "happy", (0, cap), spread=4, knee=4)

PUMPS = [(0, 9, 20, "happy", (0, 0), (0, 0), m.burst(22, 1)),
         (0, 6, 18, "happy", (3, 0), (0, -2), m.burst(25, 3)),
         (0, 6, 18, "happy", (3, 0), (0, -3), m.burst(28, 2)),
         (0, 8, 19, "happy", (0, 0), (0, -4), m.burst(31, 1)),
         (0, 3, 15, "blink", (0, 0), (0, 0), ())]

# name, whether it takes the happy and heart faces, the frames
ANIMS = [
    ("STAND", True, [lambda: a.standing(), lambda: a.standing(bob=1)]),
    ("BLINK", False, [lambda: a.standing(eyes="blink")]),
    ("WAVE", False, [lambda: a.standing(eyes="happy", wave=1), lambda: a.standing(eyes="happy", wave=2)]),
    ("WALK", True, [lambda n=n: c.stride(n / 12, False) for n in range(12)]),
    ("RUN", True, [lambda n=n: c.stride(n / 12, True) for n in range(12)]),
    ("FAST", False, [lambda n=n: c.fast(n) for n in range(4)]),
    ("SKID", False, [lambda: c.stop(0), lambda: c.stop(1)]),
    ("REBOUND", True, [lambda: c.stop(2)]),
    ("TAKEOFF", True, [lambda: air(15, 20, 9, "up")]),
    ("RISE", True, [lambda: air(16, 19, 8, "up")]),
    ("APEX", True, [lambda: air(17, 18, 4, "out", "happy", -1)]),
    ("FALL", True, [lambda: air(16, 19, 8, "up", "normal", -4)]),
    ("SQUASH", False, [lambda: air(21, 14, 3, "out", "blink", 1), lambda: air(19, 16, 5, "out", "blink")]),
    ("SPRING", True, [lambda: air(16, 19, 8, "back", "happy", -2)]),
    # the moves drawn in anim4.py (see design/CHARACTER_GUIDE.md)
    ("SPIN", False, [lambda n=n: bake(m.SPIN[n], 6, fx=(m.swoosh(n),), fx_y=40 - 6) for n in range(4)]),
    ("UNTUCK", False, [lambda: air(18, 17, 5, "out", "happy", 0), lambda: air(17, 18, 4, "out", "happy", -1)]),
    ("DOORIN", False, [lambda i=i: bake(m.back(st), h, t) for i, (st, h, t) in enumerate(
        ((0, 0, 0), (0, 0, 0), (0, 0, 0), (1, 1, .04), (2, 2, .08), (1, 3, .12), (2, 4, .17), (1, 5, .22), (2, 6, .28)))]),
    ("DOOROUT", False, [lambda i=i: bake(m.stepping(st), h, t) for i, (st, h, t) in enumerate(
        ((0, 6, .8), (1, 5, .55), (2, 3, .3), (1, 1, .1), (0, 0, 0)))]),
    ("PIPE", False, [lambda cap=cap: pin(cap) for cap in (0, -1, -2, -3, -4, -6, -7)]),
    ("CELEBRATE", False, [lambda: air(19, 16, 5, "out", "happy")] +
        [lambda q=q: bake(m.pump(q[0], q[1], q[2], q[3], q[4], q[5]), fx=q[6]) for q in PUMPS]),
    ("DROPIN", False, [lambda i=i: bake(m.flail(i % 2), fx=(m.lines_up(i),)) for i in range(6)]),
    ("PUNCH", False, [lambda: m.punch(0),
                      lambda: bake(m.punch(0, 6, 17, "blink"), fx=(m.star(-18, -38, 3), m.star(12, -36, 2)))]),
    ("DROPTHRU", False, [lambda: m.front(16, 19, 7, ((-5, -1), (5, -1)), "normal", (0, -3), feet=(2, 2)),
                         lambda: m.front(15, 20, 9, ((-4, -5), (4, -5)), "normal", (0, -5))]),
    ("CAPTIP", False, [lambda: m.tip(0), lambda: m.tip(1), lambda: m.tip(2, "happy"),
                       lambda: m.tip(3, "happy"), lambda: m.tip(3, "happy", 1)]),
    # at the end of the desk, drawn in teeter.py (moved down to stand like STAND does)
    ("WOBBLE", False, [lambda n=n: bake(t.WOBBLE[n], -1) for n in range(4)]),
    ("PANIC", False, [lambda n=n: bake(t.PANIC[n], -1) for n in range(4)]),
]
FACES = [None, "happy", "heart"]

palette, runs, frames, anims = [], [], [], []

# the colours the player can change, by the role the game gives them
ROLES = ["FIXED", "SHELL", "SHELL_SHADE", "SHELL_SIDE", "CAP", "CAP_DARK", "BADGE"]
KEYS = {a.SHELL: ("SHELL", a.W), a.SHELL_SH: ("SHELL_SHADE", a.SH), b.SIDE: ("SHELL_SIDE", b.SIDE),
        a.RED: ("CAP", a.RED), a.DK: ("CAP_DARK", a.DK), a.BADGE: ("BADGE", a.W)}

def colour(p, tint):
    """An entry is a role, how far into the doorway light it is (0 to 255)
    and how it looks in the colours the character was drawn in."""
    role, look = KEYS.get(p, ("FIXED", p))
    t = round(tint * 255)
    rgb = tuple((c * (255 - t) + g * t) // 255 for c, g in zip(look[:3], GLOW[:3]))
    entry = (ROLES.index(role), t, rgb)
    if entry not in palette:
        palette.append(entry)
    return palette.index(entry)

for name, mooded, draw in ANIMS:
    start = len(frames)
    for face in (FACES if mooded else [None]):
        FACE = face
        for f in draw:
            im = f()
            first = len(runs)
            px = im.load()
            for y in range(im.height):
                x = 0
                while x < im.width:
                    p = px[x, y]
                    if p[3] < 128:
                        x += 1
                        continue
                    end = x
                    while end < im.width and px[end, y] == p:
                        end += 1
                    # feet stand on row G: that row ends at the floor line
                    runs.append((x - a.CX, y - a.G - 1, end - x, colour(p, im.info.get("tint", 0))))
                    x = end
            frames.append((first, len(runs) - first))
    anims.append((name, start, len(draw), 3 if mooded else 1))

with open(os.path.join(ROOT, "src", "sprites.h"), "w") as h:
    h.write("/* Made by tools/make_character.py. Don't edit by hand. */\n"
            "#ifndef FUNYUN_SPRITES_H\n#define FUNYUN_SPRITES_H\n\n"
            "#include <stdint.h>\n\n#include \"platform.h\"\n\n")
    h.write("enum { %s };\n\n" % ", ".join("ANIM_" + n for n, *_ in anims))
    h.write("/* A row of same-coloured pixels, in half-size pixels from between the feet. */\n"
            "typedef struct { int8_t x, y; uint8_t len, colour; } SpriteRun;\n"
            "typedef struct { uint32_t first, count; } SpriteFrame;\n"
            "/* faces: 3 if there are normal, happy and heart versions, else 1. */\n"
            "typedef struct { uint16_t first, frames, faces; } SpriteAnim;\n\n"
            "/* Which palette entries the player's colours replace. tint: how far into\n"
            " * the doorway light (SPRITE_GLOW), 0 to 255. */\n"
            "enum { %s };\n"
            "typedef struct { uint8_t role, tint; } SpriteRole;\n"
            "#define SPRITE_COLOURS %d\n"
            "#define SPRITE_GLOW 0x%02X%02X%02X\n\n" % ((", ".join("ROLE_" + r for r in ROLES), len(palette)) + GLOW[:3]) +
            "extern const Color sprite_palette[];\n"
            "extern const SpriteRole sprite_roles[];\n"
            "extern const SpriteRun sprite_runs[];\n"
            "extern const SpriteFrame sprite_frames[];\n"
            "extern const SpriteAnim sprite_anims[];\n\n#endif\n")
with open(os.path.join(ROOT, "src", "sprites.c"), "w") as s:
    s.write("/* Made by tools/make_character.py. Don't edit by hand. */\n#include \"sprites.h\"\n\n")
    s.write("const Color sprite_palette[] = {\n    %s\n};\n\n" % ", ".join("0x%02X%02X%02X" % c for _, _, c in palette))
    s.write("const SpriteRole sprite_roles[] = {\n    %s\n};\n\n" % ", ".join("{%d,%d}" % e[:2] for e in palette))
    for decl, items in (("SpriteRun sprite_runs", ["{%d,%d,%d,%d}" % r for r in runs]),
                        ("SpriteFrame sprite_frames", ["{%d,%d}" % f for f in frames]),
                        ("SpriteAnim sprite_anims", ["{%d,%d,%d}" % x[1:] for x in anims])):
        s.write("const %s[] = {\n" % decl)
        for i in range(0, len(items), 8):
            s.write("    " + ", ".join(items[i:i + 8]) + ",\n")
        s.write("};\n\n")
print(len(frames), "frames,", len(runs), "runs,", len(palette), "colours;",
      "rows", min(r[1] for r in runs), "to", max(r[1] for r in runs),
      "widest frame", max(f[1] for f in frames), "runs")
