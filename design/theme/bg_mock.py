"""All the background layers behind the signed-off foreground art, the whole hub wide.

Run: python3 design/theme/bg_mock.py   (needs Pillow)
Writes bg_mock_wide.png (everything, laid flat) and bg_mock_screens.png (four game screens
with the real scroll speeds).
"""
import os
from PIL import Image, ImageDraw
from bg_common import (ROOT, GROUND, W, H, HERE, canvas, fade, put_crt, put_hero, bare_desk, place,
                       stack_rows, label, scale_for_screen, CREAM, SHEET_BG)
import bg_props as P
import bg_outside as O
import bg_wall as Wl
import can as C
import chest
import collection
import cart as K
import crt

# the pile and the cartridge functions live in scripts that draw on import; load only their functions
theme = os.path.join(ROOT, "design", "theme")


def load(name, stop):
    src = open(os.path.join(theme, name)).read()
    ns = {"__name__": "part", "__file__": os.path.join(theme, name)}
    exec(compile(src[:src.index(stop)], name, "exec"), ns)
    return ns


PILE = load("pile.py", "\nmain()")
PULL = load("pull.py", "\ndef scene(")

SPEED_WALL, SPEED_PROPS, SPEED_NEAR, SPEED_FAR = 0.12, 0.13, 0.03, 0.01
RACKS = (("GB", "GBC", "GBA", "FC", "SFC", "MD"), ("GG", "SEGACD", "NEOGEO", "NDS", "PICO", "PORTS"))


# ================= foreground, the signed-off art =================
def rack(im, x0, names):
    """A cartridge holder with six consoles, drawn as pull.py draws it. Returns its right edge."""
    wants = [20, 34, 22, 26, 36, 24]
    looks = [s[1:] for s in PULL["K"].SLIM]
    carts = [(max(w, PULL["min_w"](n)),) + tuple(l) for w, n, l in zip(wants, names, looks)]
    pad, wall = 8, 6
    x = x0
    xs, walls = [], [x - pad // 2 - wall // 2]
    for w, *_ in carts:
        xs.append(x)
        x += w + pad + wall
        walls.append(x - pad // 2 - wall // 2 - 1)
    d = ImageDraw.Draw(im)
    wall_h = int(max(c[0] for c in carts) * 3 * 0.6)
    K.cubbies(d, walls[0] - 4, walls[-1] + 4, walls, wall_h, wall_h)
    bot = GROUND - K.BASE - 1
    for xx, c, n in zip(xs, carts, names):
        ib = PULL["icon_box"](xx, bot - c[0] * 3, c[0], n)
        K.slim(d, xx, bot, *c, bg=(0, 0, 0, 0), tex_end=ib[1] - 4)
        PULL["side_name"](im, xx, bot, c[0], c[1], n)
        PULL["console"](im, ib)
        d = ImageDraw.Draw(im)
    K.fronts(d, walls[0] - 4, walls[-1] + 4, walls, wall_h)
    return walls[-1] + 4


def foreground():
    """Transparent apart from the art. Returns (image, spots the character can stand)."""
    im = Image.new("RGBA", (1700, H))
    crt_right = put_crt(im, -61)
    can_x = 150
    C.can(im, can_x, (120, 80, 160), (255, 214, 90), (30, 0), 0, C.rise_band)
    C.die(ImageDraw.Draw(im), can_x, GROUND - 64 - 13 - 46)
    chest.chest_c(im, ImageDraw.Draw(im), 201, False)
    d = ImageDraw.Draw(im)
    x = 290
    stands = []
    for fn in ("truck", "cube", "jar", "books"):
        l, r, edge = PILE[fn](im, d, x)
        stands.append((l + r) // 2)
        x = edge + 4
    PILE["abc"](im, d, x + 36, GROUND, "A", (240, 96, 84), (190, 64, 60), (255, 246, 220))
    PILE["abc"](im, d, x + 40, GROUND - 27, "B", (90, 150, 220), (60, 100, 170), (255, 220, 100))
    l, r, edge = PILE["robot"](im, d, x + 2)
    note_x = x + 110
    collection.opt_a(im, ImageDraw.Draw(im), note_x)
    end = rack(im, note_x + 140, RACKS[0])
    end = rack(im, end + 64, RACKS[1])
    return im, end + 95                                 # the desk ends 190 game px past the last


def desk_under(w, end):
    """Desk top only (no wall), stopping at the end of the desk."""
    im = bare_desk(w)
    im.paste((0, 0, 0, 0), (0, 0, w, GROUND))
    im.paste((0, 0, 0, 0), (end, 0, w, H))
    return im


def wall_base(w):
    im = Image.new("RGBA", (w, H), CREAM + (255,))
    return im


# ================= the flat view =================
def wide(fg, end, front=True):
    im = wall_base(end + 40)
    Wl.paper(im, "plain")
    Wl.window(im, 120, "C", outside=Wl.view(100))
    Wl.window(im, end - 300, "C", outside=Wl.view(180), plant=False)
    im.alpha_composite(Wl.poster("B"), (end // 2 - 40, 44))
    # three piles; later things stand in front of earlier ones
    piles = [(175, (("lamp", 0), ("globe", 100), ("books", 196), ("clock", 330))),
             (end // 2 - 190, (("comics", 0), ("dino", 116), ("cars", 210))),
             (end - 600, (("bag", 0), ("mitt", 104), ("homework", 214), ("cassette", 372)))]
    for x0, things in piles:
        for name, dx in things:
            place(im, P.faded(name), x0 + dx)
    im.alpha_composite(desk_under(im.width, end))
    if front:
        im.alpha_composite(fg.crop((0, 0, im.width, H)))
        put_hero(im, 136)
    return im


# ================= real screens =================
# 0.13 leaves room for about 480 half px of desk across the whole hub: these are the things
# that fit, taken from the front of the guide's adding order.
IN_GAME = (("bag", 70), ("homework", 232), ("mitt", 178), ("cassette", 300))


def screen(fg, end, cam, hero_x, tag):
    im = wall_base(W)
    Wl.paper(im, "plain")
    far, near = O.far("A"), O.near("A")
    for wx, plant in ((120, True), (340, False)):
        sx = wx - round(cam * SPEED_WALL)
        if sx >= W or sx + Wl.WIN_W <= -20:
            continue
        v = Image.new("RGBA", (Wl.WIN_W, Wl.WIN_H))
        for strip, f in ((far, SPEED_FAR), (near, SPEED_NEAR)):
            c = max(0, sx + round(cam * f))
            v.alpha_composite(strip.crop((c, Wl.WIN_TOP, c + Wl.WIN_W, Wl.WIN_TOP + Wl.WIN_H)))
        pad = 60                                        # room to draw a window that is partly off
        big = Image.new("RGBA", (W + 2 * pad, H))
        big.paste(im, (pad, 0))
        Wl.window(big, sx + pad, "C", outside=v, plant=plant)
        im = big.crop((pad, 0, pad + W, H))
    px = 270 - round(cam * SPEED_WALL)
    big = Image.new("RGBA", (W + 200, H))
    big.alpha_composite(Wl.poster("B"), (px + 100, 44))
    im.alpha_composite(big.crop((100, 0, 100 + W, H)))
    shift = round(cam * SPEED_PROPS)
    strip = Image.new("RGBA", (700, H))
    for name, x in IN_GAME:
        place(strip, P.faded(name), x)
    im.alpha_composite(strip.crop((shift, 0, shift + W, H)))
    im.alpha_composite(desk_under(W, end - cam))
    im.alpha_composite(fg.crop((cam, 0, cam + W, H)))
    put_hero(im, hero_x)
    label(im, 4, H - 10, tag)
    return im


def main():
    fg, end = foreground()
    flat = wide(fg, end)
    scale_for_screen(flat.crop((0, 8, flat.width, 232)).convert("RGB")).save(os.path.join(HERE, "bg_mock_wide.png"))
    print("wrote bg_mock_wide.png", flat.width * 2, "px wide")
    # the same picture cut in two, easier to look over
    half = flat.width // 2
    rows = [flat.crop((0, 8, half, 232)), flat.crop((half, 8, half * 2, 232))]
    stack_rows(rows, "bg_mock_wide_2rows.png")
    bare = wide(fg, end, front=False)
    stack_rows([bare.crop((0, 8, half, 232)), bare.crop((half, 8, half * 2, 232))], "bg_mock_behind_2rows.png")
    cam_max = end - W
    cams = [0, cam_max // 3, cam_max * 2 // 3, cam_max]
    heroes = [136, 100, 150, 150]
    shots = [screen(fg, end, c, hx, "%d OF 4" % (i + 1)) for i, (c, hx) in enumerate(zip(cams, heroes))]
    sheet = Image.new("RGB", (W * 2 + 4, H * 2 + 4), SHEET_BG)
    for i, s in enumerate(shots):
        sheet.paste(s, ((i % 2) * (W + 4), (i // 2) * (H + 4)))
    scale_for_screen(sheet).save(os.path.join(HERE, "bg_mock_screens.png"))
    print("wrote bg_mock_screens.png; hub", end * 2, "game px; desk visible",
          W + round(cam_max * SPEED_PROPS), "half px")
    total = {n: P.faded(n).width for n in P.MAKERS}
    print("prop widths", total, sum(total.values()))


if __name__ == "__main__":
    main()
