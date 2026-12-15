"""Low-fi mock-up of the desk overworld's background layers.
Run: python3 design/theme/desk_bg_mock.py   (needs Pillow)
Writes desk_bg_screen1.png, desk_bg_screen2.png (all layers) desk_bg_layers.png (one layer each) and
desk_bg_props.png.
"""
import os
from PIL import Image, ImageDraw
import desk_layout as L
from desk_layout import GROUND, OUT, HERE, font

ALL = ("outside", "wall", "props")
PERIOD_WALL = 1400           # two windows, then they repeat
PERIOD_PROPS = 2200            # the whole strip; nothing in it repeats
WINDOWS = [(40, 60, 310, 290), (760, 60, 1030, 290)]   # x0, top, x1, bottom in wall space; same size


def outside(c, d, ox, oy, w, h, parts=("sky", "near")):
    """Sky (0.02) and trees and rooftops (0.1), drawn on a window-sized picture."""
    bands = [(130, 204, 250), (150, 214, 250), (170, 224, 252), (192, 233, 253), (214, 242, 255)]
    for i, col in enumerate(bands if "sky" in parts else []):
        d.rectangle([0, i * h / 5, w, (i + 1) * h / 5 + 1], fill=col)

    def X(x, f):
        return c.X(x, f) - ox

    def Y(y):
        return c.Y(y) - oy

    def box(x0, y0, x1, y1, f, fill):
        d.rectangle([X(x0, f), Y(y0), X(x0, f) + (x1 - x0) * c.s, Y(y1)], fill=fill)

    for k in range(-1, 6) if "sky" in parts else []:
        x = k * 900 + 200
        d.ellipse([X(x, .02), Y(60), X(x, .02) + 44 * c.s, Y(104)], fill=(255, 232, 130))   # sun
    for k in range(-2, 30) if "sky" in parts else []:
        x, y = k * 210 + 30, 90 + (k % 3) * 34
        for dx, dy, wd, ht in [(0, 10, 76, 20), (14, 0, 36, 24), (42, 6, 26, 20)]:
            d.ellipse([X(x, .02) + dx * c.s, Y(y + dy), X(x, .02) + (dx + wd) * c.s, Y(y + dy + ht)], fill=(255, 255, 255))
    if "sky" in parts:
        kite_and_plane(c, d, X, Y)
    if "near" in parts:
        near(c, d, X, Y, box, w, h)


def kite_and_plane(c, d, X, Y):
    kx, ky = X(520, .04), Y(120)
    d.polygon([(kx, ky - 28 * c.s), (kx + 20 * c.s, ky), (kx, ky + 30 * c.s), (kx - 20 * c.s, ky)], fill=(240, 100, 110))
    d.line([kx, ky + 30 * c.s, kx - 30 * c.s, Y(280)], fill=(255, 255, 255), width=1)
    px, py = X(70, .04), Y(72)
    d.polygon([(px, py), (px + 46 * c.s, py + 6 * c.s), (px, py + 12 * c.s)], fill=(255, 255, 255))
    d.polygon([(px + 14 * c.s, py + 5 * c.s), (px + 26 * c.s, py - 10 * c.s), (px + 30 * c.s, py + 6 * c.s)], fill=(236, 100, 96))


def near(c, d, X, Y, box, w, h):
    for k in range(-2, 40):
        x = k * 150
        if k % 3 == 1:
            box(x, 236, x + 74, 310, .1, [(255, 214, 170), (250, 236, 200), (206, 224, 250)][k % 2])
            d.polygon([(X(x, .1) - 8 * c.s, Y(238)), (X(x, .1) + 37 * c.s, Y(204)), (X(x, .1) + 82 * c.s, Y(238))], fill=(226, 120, 104))
            box(x + 16, 250, x + 32, 268, .1, (150, 200, 236))
        else:
            box(x + 30, 250, x + 40, 310, .1, (160, 120, 96))
            d.ellipse([X(x, .1), Y(214), X(x, .1) + 74 * c.s, Y(272)], fill=(124, 194, 132) if k % 2 else (150, 208, 140))
    d.rectangle([0, Y(266), w, h], fill=(166, 214, 140))


def wall(c, real_sky=True, hole=(190, 228, 250), paper=True):
    d = c.d
    if paper:
        d.rectangle([0, 0, c.im.width, c.Y(GROUND)], fill=(255, 238, 208))
    for k in range(-2, 80) if paper else []:                                   # wallpaper stripes
        x = k * 39
        c.rect(x, 0, x + 18, GROUND, (255, 243, 219), f=0.3)
    for t in range(1):
        base = 0
        for i, (x0, y0, x1, y1) in enumerate(WINDOWS):
            x0, x1 = x0 + base, x1 + base
            sx0, sx1 = int(c.X(x0, .3)), int(c.X(x1, .3))
            if sx1 < 0 or sx0 > c.im.width:
                continue
            c.rect(x0 - 12, y0 - 12, x1 + 12, y1 + 10, (255, 255, 255), f=.3)
            box = (max(0, sx0), int(c.Y(y0)), min(c.im.width, sx1), int(c.Y(y1)))
            if box[2] > box[0]:
                sub = Image.new("RGB", (box[2] - box[0], box[3] - box[1]), hole)
                if real_sky:
                    outside(c, ImageDraw.Draw(sub), box[0], box[1], sub.width, sub.height)
                c.im.paste(sub, box[:2])
            mid = (x0 + x1) // 2
            c.rect(mid - 4, y0, mid + 4, y1, (255, 255, 255), f=.3)
            c.rect(x0, y0 + 110, x1, y0 + 118, (255, 255, 255), f=.3)
            c.rect(x0 - 22, y1 + 6, x1 + 22, y1 + 20, (236, 214, 184), f=.3)          # sill
            if i == 0:                                                               # curtain on the tall one
                for cx in (x0 - 34, x1 + 6):
                    c.rect(cx, y0 - 16, cx + 28, y1 + 4, (255, 170, 160), f=.3)
                    c.rect(cx + 8, y0 - 16, cx + 14, y1 + 4, (255, 190, 180), f=.3)
        # a poster between the windows
        px = base + 500
        c.rect(px, 120, px + 58, 200, (255, 255, 255), f=.3)
        c.rect(px + 6, 126, px + 52, 194, (150, 206, 250), f=.3)
        c.rect(px + 6, 170, px + 52, 194, (150, 214, 140), f=.3)
        c.rect(px + 22, 136, px + 36, 150, (255, 220, 100), f=.3)


def props(c, only=None):
    """A 9-year-old's desk, early 90s, sized like the CRT next to it (the CRT is 280 x 270).
    Three piles, each thing overlapping its neighbours. Soft colours, no outlines. Drawn once."""
    F = 0.25
    tr = [0, 0, 1.0]                    # the thing being drawn: its old left edge, new left edge, size
    tag = [None]                        # which separate picture it belongs to

    def skip():
        return only is not None and tag[0] != only

    def at(old_left, new_left, k):
        tr[0], tr[1], tr[2] = old_left, new_left, k

    def X(x):
        return tr[1] + (x - tr[0]) * tr[2]

    def H(h):
        return GROUND - h * tr[2]

    def R(x0, h0, x1, h1, col):          # heights above the desk
        if not skip():
            c.rect(X(x0), H(h1), X(x1), H(h0), col, f=F)

    def E(x0, h0, x1, h1, col):
        if not skip():
            c.ell(X(x0), H(h1), X(x1), H(h0), col, f=F)

    def P(pts, col):
        if not skip():
            c.poly([(X(x), H(h)) for x, h in pts], col, f=F)

    def arc(x0, h0, x1, h1, a0, a1, col, wd):
        if not skip():
            c.d.arc([c.X(X(x0), F), c.Y(H(h1)), c.X(X(x1), F), c.Y(H(h0))], a0, a1, fill=col, width=max(1, int(wd * tr[2] * c.s)))

    # ======== pile one: lamp, globe, books, alarm clock ========
    tag[0] = "lamp"
    at(550, 200, 1.7)
    R(560, 0, 620, 10, (150, 170, 200)); R(587, 10, 593, 150, (150, 170, 200))
    P([(550, 140), (630, 140), (614, 196), (566, 196)], (255, 214, 120))
    tag[0] = "globe"
    at(272, 262, 2.35)
    R(290, 0, 350, 8, (188, 142, 108)); R(316, 8, 324, 26, (188, 142, 108))
    E(278, 22, 362, 106, (130, 184, 240))
    E(292, 62, 322, 94, (150, 208, 160)); E(322, 40, 350, 68, (150, 208, 160)); E(302, 34, 316, 50, (150, 208, 160))
    arc(272, 16, 368, 112, 300, 120, (188, 142, 108), 5)
    tag[0] = "books"
    at(940, 466, 1.65)
    for k, (col, inset) in enumerate([((236, 130, 124), 0), ((140, 184, 240), 8), ((150, 208, 160), 3)]):
        R(940 + inset, k * 24, 1040 - inset, k * 24 + 22, col)
    tag[0] = "clock"
    at(478, 558, 1.9)
    red = (240, 130, 120)
    E(478, 48, 498, 66, (206, 210, 224)); E(510, 48, 530, 66, (206, 210, 224))
    R(486, 0, 492, 10, red); R(516, 0, 522, 10, red)
    E(478, 6, 530, 58, red); E(485, 13, 523, 51, (253, 251, 244))
    R(503, 32, 505, 46, (110, 104, 124)); R(504, 31, 516, 33, (110, 104, 124))

    # ======== pile two: comics, T. rex, toy cars ========
    tag[0] = "comics"
    at(800, 720, 1.5)
    for k, (col, dx) in enumerate([((240, 130, 120), 0), ((130, 180, 240), 10), ((255, 212, 110), 3)]):
        R(800 + dx, k * 9, 910 + dx, k * 9 + 8, col)
    P([(826, 26), (904, 30), (892, 132), (814, 128)], (252, 248, 240))
    P([(830, 34), (896, 37), (890, 100), (824, 97)], (170, 150, 216))
    P([(828, 106), (890, 109), (888, 122), (826, 119)], (240, 130, 120))
    E(848, 52, 874, 80, (255, 212, 110))
    tag[0] = "dino"
    at(1095, 858, 1.4)
    dino, belly = (140, 196, 120), (190, 220, 150)
    P([(1095, 18), (1138, 66), (1152, 36)], dino)
    E(1126, 30, 1186, 92, dino)
    P([(1150, 70), (1172, 128), (1194, 116), (1184, 56)], dino)
    P([(1164, 134), (1178, 150), (1214, 142), (1226, 128), (1190, 116), (1168, 118)], dino)
    P([(1188, 112), (1222, 116), (1214, 102), (1190, 100)], dino)
    for x in (1196, 1204, 1212):
        P([(x, 122), (x + 3, 115), (x + 6, 121)], (253, 251, 244))
    R(1188, 134, 1193, 139, (80, 80, 90))
    P([(1178, 76), (1198, 70), (1202, 60), (1195, 62), (1193, 66), (1178, 66)], dino)
    E(1140, 34, 1176, 66, belly)
    P([(1134, 48), (1164, 48), (1158, 6), (1176, 6), (1176, 0), (1140, 0), (1144, 28)], dino)
    P([(1170, 40), (1188, 40), (1190, 6), (1202, 6), (1202, 0), (1174, 0)], (122, 176, 106))
    tag[0] = "cars"
    at(1052, 776, 1.35)
    for x, col in [(1052, (236, 130, 124)), (1110, (130, 180, 240))]:
        R(x, 8, x + 48, 24, col); R(x + 11, 24, x + 36, 36, col); R(x + 16, 26, x + 31, 33, (220, 240, 252))
        E(x + 4, 0, x + 18, 14, (110, 104, 124)); E(x + 30, 0, x + 44, 14, (110, 104, 124))

    # ======== pile three: backpack, mitt, ball, homework, cassette player ========
    tag[0] = "bag"
    at(652, 1100, 1.85)
    bag, deep = (110, 176, 176), (86, 148, 152)
    R(660, 0, 770, 112, bag); E(660, 82, 770, 146, bag)
    R(676, 8, 754, 66, deep); R(682, 56, 748, 60, (255, 214, 120))
    R(704, 144, 726, 156, deep); R(652, 20, 660, 100, deep)
    tag[0] = "mitt"
    at(182, 1232, 2.1)
    leather, seam = (204, 140, 96), (172, 112, 76)
    E(196, 0, 292, 62, leather)
    for i, hh in enumerate([86, 94, 90, 78]):
        E(204 + i * 20, 34, 224 + i * 20, hh, leather)
        R(223 + i * 20, 46, 225 + i * 20, hh - 14, seam)
    E(182, 24, 214, 70, leather)
    E(216, 12, 272, 46, seam)
    at(300, 1462, 1.45)
    E(300, 0, 338, 38, (252, 250, 242))
    for k in range(5):
        R(308, 6 + k * 6, 312, 8 + k * 6, (232, 120, 120)); R(326, 6 + k * 6, 330, 8 + k * 6, (232, 120, 120))
    tag[0] = "homework"
    at(1184, 1400, 1.5)
    P([(1190, 2), (1282, 4), (1276, 16), (1184, 14)], (222, 230, 244))
    P([(1196, 14), (1290, 20), (1280, 34), (1188, 28)], (253, 251, 244))
    for k in range(3):
        R(1204, 18 + k * 4, 1270, 19 + k * 4, (160, 186, 226))
    P([(1214, 36), (1286, 46), (1285, 52), (1213, 42)], (250, 204, 90))
    P([(1286, 46), (1298, 51), (1285, 52)], (176, 128, 100))
    tag[0] = "cassette"
    at(1490, 1560, 1.4)
    R(1490, 0, 1562, 58, (130, 140, 186)); R(1498, 14, 1554, 44, (206, 210, 224))
    for x in (1504, 1532):
        E(x, 20, x + 18, 38, (110, 104, 124)); E(x + 6, 26, x + 12, 32, (253, 251, 244))
    for k, col in enumerate([(255, 212, 110), (206, 210, 224), (206, 210, 224)]):
        R(1500 + k * 16, 58, 1512 + k * 16, 64, col)
    arc(1566, 4, 1646, 92, 180, 360, (110, 104, 124), 6)
    E(1556, 16, 1584, 56, (240, 130, 120)); E(1628, 16, 1656, 56, (240, 130, 120))


def background(c, layers=ALL):
    if "wall" in layers:
        wall(c, real_sky="outside" in layers)
    elif "outside" in layers:
        outside(c, c.d, 0, 0, c.im.width, int(c.Y(GROUND)))
    if "props" in layers:
        props(c)


def screen(cam, name, layers=ALL, play=True, scale=1.0):
    c = L.Canvas(cam, 640, 480, scale, True)
    background(c, layers)
    L.ground(c)
    if play:
        L.objects(c, True)
    if name:
        c.im.save(os.path.join(HERE, name))
    return c.im


def layers_sheet(cam=0):
    panels = [("5 + 4: sky, trees, rooftops", ("outside",), False), ("3: wall and windows", ("wall",), False),
              ("2: desk props", ("props",), False), ("all together, with the play plane", ALL, True)]
    sheet = Image.new("RGB", (650, 530), (60, 50, 70))
    for i, (title, layers, play) in enumerate(panels):
        im = screen(cam, None, layers, play, 0.5)
        x, y = (i % 2) * 330, (i // 2) * 270
        sheet.paste(im, (x, y + 24))
        ImageDraw.Draw(sheet).text((x + 6, y + 5), title, font=font(14), fill=(255, 255, 255))
    sheet.save(os.path.join(HERE, "desk_bg_layers.png"))


def props_strip():
    """The desk props on their own, one full repeat, so none are hidden."""
    c = L.Canvas(0, PERIOD_PROPS, 480, 1.0, True)
    background(c, ("props",))
    L.ground(c)
    c.im.crop((0, GROUND - 210, c.im.width, GROUND + 30)).save(os.path.join(HERE, "desk_bg_props.png"))


def far_sky(c):
    """Sky, sun, clouds, kite and plane, each placed by hand so nothing repeats."""
    w, h = SKY_W, GROUND
    bands = [(130, 204, 250), (150, 214, 250), (170, 224, 252), (192, 233, 253), (214, 242, 255)]
    for i, col in enumerate(bands):
        c.d.rectangle([0, i * h / 5, w, (i + 1) * h / 5 + 1], fill=col)
    c.d.ellipse([220, 66, 264, 110], fill=(255, 232, 130))
    for x, y, k in [(40, 140, 1.0), (330, 92, .8), (470, 170, 1.2), (640, 78, .9), (850, 150, 1.0)]:
        for dx, dy, wd, ht in [(0, 10, 76, 20), (14, 0, 36, 24), (42, 6, 26, 20)]:
            c.d.ellipse([x + dx * k, y + dy * k, x + (dx + wd) * k, y + (dy + ht) * k], fill=(255, 255, 255))
    kite_and_plane(c, c.d, lambda x, f: {520: 560, 70: 90}[x], lambda y: y)


def skyline(c):
    """Trees and rooftops, no two places alike."""
    roof = (226, 120, 104)
    for x, kind, wd, top, col in [
            (10, "tree", 80, 214, (124, 194, 132)), (110, "house", 74, 236, (255, 214, 170)), (200, "tree", 54, 232, (150, 208, 140)),
            (300, "tree", 96, 196, (124, 194, 132)), (420, "house", 110, 226, (206, 224, 250)), (548, "tree", 60, 224, (150, 208, 140)),
            (630, "house", 60, 246, (250, 236, 200)), (710, "tree", 76, 206, (124, 194, 132)), (800, "tree", 48, 240, (150, 208, 140)),
            (860, "house", 92, 218, (255, 200, 190)), (975, "tree", 100, 210, (150, 208, 140)), (1095, "house", 70, 238, (250, 236, 200))]:
        if kind == "house":
            c.d.rectangle([x, top, x + wd, 310], fill=col)
            c.d.polygon([(x - 8, top + 2), (x + wd / 2, top - 34), (x + wd + 8, top + 2)], fill=roof)
            c.d.rectangle([x + 16, top + 14, x + 32, top + 32], fill=(150, 200, 236))
        else:
            c.d.rectangle([x + wd / 2 - 5, top + 36, x + wd / 2 + 5, 310], fill=(160, 120, 96))
            c.d.ellipse([x, top, x + wd, top + 58], fill=col)
    c.d.rectangle([0, 266, NEAR_W, GROUND], fill=(166, 214, 140))


SKY_W, NEAR_W = 1000, 1200
GAME_DIR = os.path.join(HERE, "..", "..", "web", "desk")
KEY = (255, 0, 255)          # painted where a layer is see-through


def export():
    """The layers as repeating pictures for the game (web/desk/), in its 2x2 blocks."""
    os.makedirs(GAME_DIR, exist_ok=True)

    def canvas(w):
        c = L.Canvas(0, w, 480, 1.0, True)
        c.d.rectangle([0, 0, c.im.width, c.im.height], fill=KEY)
        return c

    def cut(c, w):
        im = c.im.crop((0, 0, w, GROUND)).resize((w // 2, GROUND // 2), Image.NEAREST)
        im = im.resize((w, GROUND // 2 * 2), Image.NEAREST).convert("RGBA")
        im.putdata([(0, 0, 0, 0) if p[:3] == KEY else p for p in im.getdata()])
        return im

    def save(c, w, name):
        cut(c, w).save(os.path.join(GAME_DIR, name))

    def trim(im, x0, x1, name):
        part = im.crop((x0, 0, x1, im.height))
        left, _, right, _ = part.getbbox()
        part.crop((left // 2 * 2, 0, (right + 1) // 2 * 2, part.height)).save(os.path.join(GAME_DIR, name))

    for draw, w, name in [(far_sky, SKY_W, "sky.png"), (skyline, NEAR_W, "near.png")]:
        c = canvas(w)
        draw(c)
        save(c, w, name)
    # windows, poster and desk piles are separate pictures: the game places them
    # according to how long the hub is
    c = canvas(PERIOD_WALL)
    wall(c, real_sky=False, hole=KEY, paper=False)
    wall_im = cut(c, PERIOD_WALL)
    for x0, x1, name in [(0, 420, "window1.png"), (440, 640, "poster.png"), (700, 1100, "window2.png")]:
        trim(wall_im, x0, x1, name)
    for name in ["globe", "lamp", "clock", "books", "comics", "cars", "dino",
                 "bag", "mitt", "homework", "cassette"]:        # each thing on its own
        c = canvas(PERIOD_PROPS)
        props(c, name)
        trim(cut(c, PERIOD_PROPS), 0, PERIOD_PROPS, name + ".png")
    for name in ("wall.png", "props.png", "pile1.png", "pile2.png", "pile3.png"):
        if os.path.exists(os.path.join(GAME_DIR, name)):
            os.remove(os.path.join(GAME_DIR, name))


if __name__ == "__main__":
    export()
    props_strip()
    print("wrote the game's layers in", GAME_DIR)
