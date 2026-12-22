"""CRT monitor for the desk overworld, three shape options.

Drawn in half-size pixels (one pixel here is 2x2 on the 640x480 screen), like the character.
Run: python3 design/theme/crt.py   (needs Pillow)
Writes crt_options.png: each option in the first screen of the hub, character standing in front.
The numbers on the note are drawn by the game at run time; here they are the real card's numbers.
"""
import os, re, sys
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, "design", "character"))

GROUND = 404 // 2          # in half pixels
W, H = 320, 240
OUT = (30, 22, 32)          # the one dark outline, the same as OUTLINE in src/style.h

# ---- pixel font from src/font.c ----
GLYPHS = {}
src = open(os.path.join(ROOT, "src", "font.c")).read()
for ch, rows in re.findall(r'/\* (.)\s*\*/ "([^"]+)"', src):
    GLYPHS[ch] = rows.split("|")


def text(d, x, y, s, col):
    for ch in s:
        g = GLYPHS.get(ch) or ["..."] * 7
        for j, row in enumerate(g):
            for i, c in enumerate(row):
                if c == "#":
                    d.point((x + i, y + j), fill=col)
        x += len(g[0]) + 1
    return x


def shade(c, k):
    return tuple(max(0, min(255, v + k)) for v in c)


def box(d, x0, y0, x1, y1, fill, r=0, outline=OUT):
    if r:
        d.rounded_rectangle([x0, y0, x1, y1], r, fill=fill, outline=outline)
    else:
        d.rectangle([x0, y0, x1, y1], fill=fill, outline=outline)


# ---- parts shared by every option ----
PAPER, PAPER_LINE, PENCIL, RED = (255, 250, 232), (190, 214, 236), (70, 64, 96), (224, 70, 64)
TAPE = (250, 236, 170)


def note(d, x0, y0):
    """Lined paper, slightly crooked, one strip of tape in the middle of the top edge."""
    w, h = 62, 58
    # crooked: shift the right edge down 2 px with a polygon
    pts = [(x0, y0), (x0 + w, y0 + 2), (x0 + w, y0 + h + 2), (x0, y0 + h)]
    d.polygon(pts, fill=PAPER, outline=OUT)
    for k in range(4):
        yy = y0 + 16 + k * 10
        d.line([(x0 + 2, yy), (x0 + w - 2, yy + 1)], fill=PAPER_LINE)
    text(d, x0 + 13, y0 + 6, "CHORES", PENCIL)
    d.line([(x0 + 10, y0 + 10), (x0 + 50, y0 + 8)], fill=RED)       # crossed out
    d.line([(x0 + 10, y0 + 11), (x0 + 50, y0 + 9)], fill=RED)
    # the old sign's numbers, with doodled icons
    rows = [("5,442", "cart"), ("12", "tv"), ("66", "check"), ("284h", "clock")]
    for k, (s, icon) in enumerate(rows):
        yy = y0 + 18 + k * 10
        ix = x0 + 6
        if icon == "cart":
            d.rectangle([ix, yy + 1, ix + 5, yy + 7], outline=PENCIL)
            d.line([(ix + 1, yy + 2), (ix + 4, yy + 2)], fill=PENCIL)
        elif icon == "tv":
            d.rectangle([ix, yy + 2, ix + 6, yy + 7], outline=PENCIL)
            d.line([(ix + 2, yy), (ix + 3, yy + 2), (ix + 5, yy)], fill=PENCIL)
        elif icon == "check":
            d.line([(ix, yy + 4), (ix + 2, yy + 6), (ix + 6, yy + 1)], fill=PENCIL)
        else:
            d.ellipse([ix, yy + 1, ix + 6, yy + 7], outline=PENCIL)
            d.line([(ix + 3, yy + 2), (ix + 3, yy + 4), (ix + 5, yy + 4)], fill=PENCIL)
        text(d, ix + 10, yy + 1, s, PENCIL)
    # tape: a see-through strip across the top middle, a little tilted
    tx = x0 + w // 2
    d.polygon([(tx - 9, y0 - 4), (tx + 9, y0 - 3), (tx + 9, y0 + 4), (tx - 9, y0 + 3)], fill=TAPE)
    d.line([(tx - 9, y0 - 4), (tx - 9, y0 + 3)], fill=shade(TAPE, -40))
    d.line([(tx + 9, y0 - 3), (tx + 9, y0 + 4)], fill=shade(TAPE, -40))


def power(d, cx, cy, style):
    """Search: a big round power button. A small green light next to it."""
    if style == "round":
        d.ellipse([cx - 9, cy - 9, cx + 9, cy + 9], fill=(200, 192, 170), outline=OUT)
        d.ellipse([cx - 7, cy - 7, cx + 7, cy + 7], fill=(255, 214, 110), outline=OUT)
        d.ellipse([cx - 5, cy - 6, cx + 3, cy - 2], fill=(255, 238, 170))
    else:  # chunky square key
        d.rectangle([cx - 9, cy - 8, cx + 9, cy + 9], fill=(200, 192, 170), outline=OUT)
        d.rectangle([cx - 7, cy - 8, cx + 7, cy + 5], fill=(255, 214, 110), outline=OUT)
        d.line([(cx - 5, cy - 6), (cx + 5, cy - 6)], fill=(255, 238, 170))
    # power symbol
    d.arc([cx - 4, cy - 4, cx + 4, cy + 4], 300, 240, fill=OUT)
    d.line([(cx, cy - 5), (cx, cy - 1)], fill=OUT)
    d.rectangle([cx + 12, cy - 1, cx + 14, cy + 1], fill=(110, 220, 120), outline=OUT)


def screen(d, x0, y0, x1, y1, r):
    """Glass: a dark blue-green, a soft glow in the middle, one white glare streak."""
    box(d, x0, y0, x1, y1, (54, 74, 92), r)
    d.rounded_rectangle([x0 + 4, y0 + 4, x1 - 4, y1 - 4], max(0, r - 2), fill=(66, 96, 112))
    d.rounded_rectangle([x0 + 12, y0 + 10, x1 - 14, y1 - 12], max(0, r - 4), fill=(78, 116, 128))
    for k in range(3):
        d.line([(x1 - 24 - k, y0 + 6), (x1 - 36 - k, y0 + 22)], fill=(170, 210, 216))
    d.line([(x1 - 40, y0 + 6), (x1 - 44, y0 + 12)], fill=(170, 210, 216))


BEIGE = (240, 228, 200)


def option_a(d, x0):
    """A: classic boxy beige monitor, flat front, a deep back seen from the right, vents."""
    x1, top = x0 + 140, GROUND - 128
    # back box (depth), lighter and behind
    d.polygon([(x1 - 6, top + 8), (x1 + 8, top + 16), (x1 + 8, GROUND - 10), (x1 - 6, GROUND - 4)],
              fill=shade(BEIGE, -34), outline=OUT)
    box(d, x0, top, x1, GROUND - 1, BEIGE, 4)
    d.line([(x0 + 3, top + 2), (x1 - 3, top + 2)], fill=shade(BEIGE, 14))
    d.line([(x0 + 3, GROUND - 3), (x1 - 3, GROUND - 3)], fill=shade(BEIGE, -22))
    screen(d, x0 + 10, top + 10, x1 - 34, GROUND - 40, 6)
    for k in range(4):                           # vents under the screen
        d.line([(x0 + 14 + k * 8, GROUND - 28), (x0 + 18 + k * 8, GROUND - 28)], fill=shade(BEIGE, -40))
    power(d, x1 - 18, GROUND - 22, "round")
    return x1, top


def option_b(d, x0):
    """B: rounder, chunkier TV-like monitor, bulging glass in a thick rounded bezel, on a low foot."""
    x1, top = x0 + 142, GROUND - 124
    box(d, x0 + 20, GROUND - 8, x1 - 20, GROUND - 1, shade(BEIGE, -30), 2)   # foot
    box(d, x0, top, x1, GROUND - 8, BEIGE, 14)
    d.arc([x0 + 2, top + 2, x0 + 30, top + 30], 180, 270, fill=shade(BEIGE, 14))
    d.line([(x0 + 14, top + 2), (x1 - 14, top + 2)], fill=shade(BEIGE, 14))
    screen(d, x0 + 10, top + 10, x1 - 12, GROUND - 40, 14)
    power(d, x1 - 20, GROUND - 23, "round")
    for k in range(3):
        d.line([(x0 + 14, GROUND - 28 + k * 4), (x0 + 34, GROUND - 28 + k * 4)], fill=shade(BEIGE, -40))
    return x1, top


def option_c(d, x0):
    """C: monitor on a tilt-and-swivel stand, a bit slimmer, square key power button."""
    x1, top = x0 + 138, GROUND - 132
    box(d, x0 + 34, GROUND - 6, x1 - 34, GROUND - 1, shade(BEIGE, -30), 2)   # stand base
    box(d, x0 + 54, GROUND - 16, x1 - 54, GROUND - 6, shade(BEIGE, -20))     # neck
    box(d, x0, top, x1, GROUND - 16, BEIGE, 6)
    d.line([(x0 + 4, top + 2), (x1 - 4, top + 2)], fill=shade(BEIGE, 14))
    screen(d, x0 + 10, top + 10, x1 - 10, GROUND - 46, 8)
    d.rectangle([x0 + 10, GROUND - 38, x1 - 40, GROUND - 26], fill=shade(BEIGE, -12))  # a recessed strip
    power(d, x1 - 22, GROUND - 32, "square")
    return x1, top


def desk(d):
    d.rectangle([0, 0, W, GROUND], fill=(255, 238, 208))
    d.rectangle([0, GROUND, W, GROUND + 10], fill=(246, 190, 124))
    d.rectangle([0, GROUND + 10, W, H], fill=(206, 140, 90))
    d.line([(0, GROUND), (W, GROUND)], fill=OUT)
    d.line([(0, GROUND + 10), (W, GROUND + 10)], fill=(150, 94, 68))


def frame(draw_crt, label):
    im = Image.new("RGBA", (W, H))
    d = ImageDraw.Draw(im)
    desk(d)
    # wall props hint (window) so the CRT reads against the real background
    try:
        bg = Image.open(os.path.join(ROOT, "web", "desk", "window1.png")).convert("RGBA")
        bg = bg.resize((bg.width // 2, bg.height // 2), Image.NEAREST)
        im.alpha_composite(bg, (60, 10))
    except Exception:
        pass
    x0 = -93 // 2                  # starts off the left edge, about 2/3 visible
    x1, top = draw_crt(d, x0)
    note(d, x1 - 50, top - 6)
    # the character, standing on the desk right of the CRT
    import anim as a
    ch = a.standing()
    im.alpha_composite(ch, (x1 + 30 - a.CX, GROUND - a.G - 1))
    text(d, 4, H - 10, label, (255, 250, 232))
    return im.resize((W * 2, H * 2), Image.NEAREST)


def round1():
    os.chdir(os.path.join(ROOT, "design", "character"))
    opts = [(option_a, "A  boxy, deep back"), (option_b, "B  round TV-like"), (option_c, "C  on a stand")]
    shots = [frame(f, s) for f, s in opts]
    sheet = Image.new("RGB", (640 * 3 + 16, 480), (40, 30, 40))
    for i, s in enumerate(shots):
        sheet.paste(s, (i * 648, 0))
    sheet.save(os.path.join(HERE, "crt_options.png"))
    print("wrote crt_options.png")


# ================= round 2: option B, bigger, on textbooks =================

def hexc(v):
    return ((v >> 16) & 255, (v >> 8) & 255, v & 255)

OUTL, CREAMC, INKC = hexc(0x1E1620), hexc(0xFFF4E0), hexc(0x3A2418)
GOLDC, GOLDL, WOODD = hexc(0xF2C230), hexc(0xFFE58A), hexc(0x8C5228)

# the sign's icons, copied from ICONS in src/style.c (drawn at 1 half pixel = 2 game px)
ICONS = {
    "games": ([".#######..", ".#aaaaa#..", ".#abbba##.", ".#abbbaa#.", ".#abbbaa#.", ".#aaaaaa#.",
               ".#aaaaaa#.", ".#acacac#.", ".########."], [hexc(0xB8B4C4), GOLDC, hexc(0x6E6878)]),
    "consoles": (["..######..", ".#aaaaaa#.", ".#bbbbbb#.", ".#bbbbbb#.", ".#aaaaaa#.", ".#acaaaa#.",
                  ".#cccada#.", ".#acaaaa#.", ".#aaaaaa#.", "..######.."],
                 [hexc(0x9A98B0), hexc(0x3FB0E8), OUTL, hexc(0xE04432)]),
    "played": ([".##########.", "#aaaaaaaaaa#", "#aacaaaadaa#", "#acccaadaea#", "#aacaaaaeaa#",
                "#aaaa##aaaa#", ".####..####."], [hexc(0x6E68D8), None, OUTL, hexc(0xFF6A6A), hexc(0x6ADF6A)]),
    "time": (["...####...", ".##aaaa##.", ".#aaacaa#.", "#aaaacaaa#", "#aaaacaaa#", "#aaaaccca#",
              "#aaaaaaaa#", ".#aaaaaa#.", ".##aaaa##.", "...####..."], [CREAMC, None, OUTL]),
    "trophy": (["##########", "#aabaaaaa#", "#aabaaaaa#", ".#abaaaa#.", ".#aaaaaa#.", "..#aaaa#..",
                "...#aa#...", "...#aa#...", "..#cccc#..", "..######.."], [GOLDC, GOLDL, WOODD]),
}


def icon(d, name, x, cy):
    rows, cols = ICONS[name]
    y0 = cy - len(rows) // 2
    for r, row in enumerate(rows):
        for k, ch in enumerate(row):
            if ch == "#":
                c = OUTL
            elif ch in "abcde":
                c = cols["abcde".index(ch)]
            else:
                continue
            d.point((x + k, y0 + r), fill=c)
    return max(len(r) for r in rows)


def note2(d, x0, y0, most="Pocket Racer DX", paper=True, ink=True, lift=lambda x: 0):
    """Rectangular note: CHORES crossed out, GOALS written beside it, then the big sign's
    stats two to a row with the sign's icons, then the most played game with the trophy.
    paper: the sheet and its lines. ink: writing, icons and tape, each moved up by lift(x)
    so it follows a turned sheet while its own pixels stay straight."""
    w, h = 116, 57
    if paper:
        d.rectangle([x0, y0, x0 + w, y0 + h], fill=PAPER, outline=OUT)
        d.line([(x0 + 1, y0 + h - 1), (x0 + w - 1, y0 + h - 1)], fill=shade(PAPER, -18))
        for k in range(4):
            d.line([(x0 + 2, y0 + 15 + k * 12), (x0 + w - 2, y0 + 15 + k * 12)], fill=PAPER_LINE)
        d.line([(x0 + 10, y0 + 1), (x0 + 10, y0 + h - 1)], fill=(244, 170, 170))   # margin line
    if not ink:
        return
    L = lambda x: -lift(x - x0)
    y = y0 + 6 + L(x0 + 30)
    ex = text(d, x0 + 13, y, "CHORES", PENCIL)
    d.line([(x0 + 12, y + 3), (ex, y + 2)], fill=RED)
    d.line([(x0 + 12, y + 4), (ex, y + 3)], fill=RED)
    gx = x0 + w // 2 + 14
    gy = y0 + 4 + L(gx + 14)
    text(d, gx, gy, "GOALS", RED)
    d.line([(gx, gy + 8), (gx + 28, gy + 8)], fill=RED)
    stats = [("games", "5,442", ""), ("consoles", "12", ""), ("played", "66", "1%"), ("time", "284h", "")]
    for i, (ic, s_, extra) in enumerate(stats):
        cx = x0 + 14 + (i % 2) * 50
        cy = y0 + 22 + (i // 2) * 12 + L(cx + 20)
        iw = icon(d, ic, cx, cy)
        tx = text(d, cx + iw + 3, cy - 3, s_, PENCIL)
        if extra:
            text(d, tx + 2, cy - 3, extra, (150, 140, 170))
    cy = y0 + 47 + L(x0 + 40)
    iw = icon(d, "trophy", x0 + 14, cy)
    text(d, x0 + 14 + iw + 3, cy - 3, most, PENCIL)
    tx = x0 + w // 2
    ty = y0 + L(tx)
    d.rectangle([tx - 10, ty - 3, tx + 10, ty + 4], fill=TAPE)
    d.line([(tx - 10, ty - 3), (tx - 10, ty + 4)], fill=shade(TAPE, -40))
    d.line([(tx + 10, ty - 3), (tx + 10, ty + 4)], fill=shade(TAPE, -40))


NOTE_ANGLE = 1.5    # degrees, right side up


def note_tilted(im, x0, y0):
    """Only the sheet turns. The writing, icons and tape stay straight and step up
    with the sheet. (x0, y0) is where the sheet's top-left corner lands."""
    import math
    M = 12
    tmp = Image.new("RGBA", (116 + 2 * M + 1, 57 + 2 * M + 1))
    note2(ImageDraw.Draw(tmp), M, M, ink=False)
    rot = tmp.rotate(NOTE_ANGLE, resample=Image.NEAREST, center=(M, M))
    im.alpha_composite(rot, (x0 - M, y0 - M))
    t = math.tan(math.radians(NOTE_ANGLE))
    note2(ImageDraw.Draw(im), x0, y0, paper=False, lift=lambda dx: round(dx * t))


BOOKS = [((90, 140, 220), 0, 22), ((236, 110, 90), 6, 18), ((120, 190, 120), -4, 20)]  # colour, x shift, thickness/2... see books()


def books(d, x0, x1, plan):
    """A stack of textbooks seen from the spine side, slightly uneven. Returns the top y."""
    y = GROUND
    for col, dx, th in plan:
        top = y - th
        d.rectangle([x0 + dx, top, x1 + dx, y - 1], fill=col, outline=OUT)
        d.line([(x0 + dx + 1, top + 1), (x1 + dx - 1, top + 1)], fill=shade(col, 40))
        # pages on the right end: the covers stick out above and below them, and
        # there's no colour past the pages
        r = x1 + dx
        d.rectangle([r - 7, top + 2, r - 3, y - 3], fill=PAPER)
        for k in range(1, th // 3):
            d.point((r - 5, top + 2 + k * 3), fill=shade(PAPER, -40))
        d.line([(r - 2, top + 2), (r - 2, y - 3)], fill=OUT)
        d.rectangle([r - 1, top + 2, r, y - 3], fill=(0, 0, 0, 0))
        d.line([(r - 1, top + 2), (r, top + 2)], fill=OUT)
        d.line([(r - 1, y - 3), (r, y - 3)], fill=OUT)
        # two bands on the spine
        d.line([(x0 + dx + 14, top + 2), (x0 + dx + 14, y - 3)], fill=shade(col, -40))
        d.line([(x0 + dx + 18, top + 2), (x0 + dx + 18, y - 3)], fill=shade(col, -40))
        d.rectangle([x0 + dx + 40, top + th // 2 - 1, x0 + dx + 80, top + th // 2], fill=shade(col, 60))
        y = top
    return y


GLOW_T = 0.0   # 0..1, the pulse


def search_button(d, cx, cy, t, led=True):
    """Search: a round button with a magnifying glass, like the Miyoo's own search.
    It pulses: a soft halo grows and fades, and the face brightens."""
    halo = [(252, 232, 172), (248, 238, 206)]   # softer than before
    if True:
        d.ellipse([cx - 12, cy - 12, cx + 12, cy + 12], fill=halo[1])   # a thin halo
        d.ellipse([cx - 11, cy - 11, cx + 11, cy + 11], fill=halo[0])
    face = (255, 226, 120)
    d.ellipse([cx - 9, cy - 9, cx + 9, cy + 9], fill=(200, 192, 170), outline=OUT)
    d.ellipse([cx - 7, cy - 7, cx + 7, cy + 7], fill=face, outline=OUT)
    # magnifying glass: ring up-left, handle down-right
    d.ellipse([cx - 4, cy - 4, cx + 1, cy + 1], fill=OUT)
    d.rectangle([cx - 2, cy - 2, cx - 1, cy - 1], fill=(190, 230, 250))
    d.point((cx - 2, cy - 2), fill=(255, 255, 255))
    d.line([(cx + 1, cy + 1), (cx + 3, cy + 3)], fill=OUT, width=2)
    if led:
        d.rectangle([cx + 12, cy - 1, cx + 14, cy + 1], fill=(110, 220, 120), outline=OUT)
    twinkle(d, cx, cy, TWINKLE_I)


TWINKLE_I = 0


GEAR = ("....###....",
        ".##.###.##.",
        ".#########.",
        "..#######..",
        "####...####",
        "####...####",
        "####...####",
        "..#######..",
        ".#########.",
        ".##.###.##.",
        "....###....")


def name_button(d, cx, cy):
    """Setup: the same button with a gear."""
    d.ellipse([cx - 12, cy - 12, cx + 12, cy + 12], fill=(248, 238, 206))
    d.ellipse([cx - 11, cy - 11, cx + 11, cy + 11], fill=(252, 232, 172))
    d.ellipse([cx - 9, cy - 9, cx + 9, cy + 9], fill=(200, 192, 170), outline=OUT)
    d.ellipse([cx - 7, cy - 7, cx + 7, cy + 7], fill=(255, 226, 120), outline=OUT)
    for j, row in enumerate(GEAR):
        for i, c in enumerate(row):
            if c == "#": d.point((cx - 5 + i, cy - 5 + j), fill=OUT)


# sparkles around the button: (dx, dy, first frame); each lives 6 frames: small, big, big, small
SPARKS = [(-15, -12, 0), (14, -14, 5), (17, 9, 10), (-13, 13, 14)]


def twinkle(d, cx, cy, i):
    for dx, dy, f0 in SPARKS:
        age = (i - f0) % 20
        if age >= 6:
            continue
        size = [1, 2, 3, 3, 2, 1][age]
        x, y, c = cx + dx, cy + dy, (240, 170, 40)
        d.line([(x - size, y), (x + size, y)], fill=c)
        d.line([(x, y - size), (x, y + size)], fill=c)
        if size >= 2:
            d.point((x, y), fill=(255, 255, 255))


def crt_b(d, x0, base, k):
    """Option B scaled by k, its foot standing at y=base."""
    w, h = int(142 * k) // 2 * 2, int(124 * k) // 2 * 2
    x1, top = x0 + w, base - h
    box(d, x0 + int(20 * k), base - 8, x1 - int(20 * k), base - 1, shade(BEIGE, -30), 2)
    box(d, x0, top, x1, base - 8, BEIGE, 16)
    d.line([(x0 + 16, top + 2), (x1 - 16, top + 2)], fill=shade(BEIGE, 14))
    d.line([(x0 + 16, base - 11), (x1 - 16, base - 11)], fill=shade(BEIGE, -24))
    screen(d, x0 + 12, top + 12, x1 - 14, base - 44, 16)
    name_button(d, x1 - 48, base - 25)
    search_button(d, x1 - 24, base - 25, GLOW_T)
    for j in range(3):
        d.line([(x0 + 16, base - 30 + j * 4), (x0 + 40, base - 30 + j * 4)], fill=shade(BEIGE, -40))
    return x1, top


def frame2(k, plan, label):
    im = Image.new("RGBA", (W, H))
    d = ImageDraw.Draw(im)
    desk(d)
    bg = Image.open(os.path.join(ROOT, "web", "desk", "window1.png")).convert("RGBA")
    im.alpha_composite(bg.resize((bg.width // 2, bg.height // 2), Image.NEAREST), (80, 10))
    w = int(142 * k) // 2 * 2
    x0 = -(w // 3)                                  # about 2/3 visible
    top_books = books(d, x0 - 6, x0 + w + 4, plan)
    x1, top = crt_b(d, x0, top_books, k)
    note_tilted(im, x1 - 72, top + 9)
    import anim as a
    im.alpha_composite(a.standing(), (x1 + 34 - a.CX, GROUND - a.G - 1))
    text(d, 4, H - 10, label, (255, 250, 232))
    return im.resize((W * 2, H * 2), Image.NEAREST)


def round2():
    os.chdir(os.path.join(ROOT, "design", "character"))
    three = [((90, 140, 220), 0, 14), ((236, 110, 90), 6, 12), ((120, 190, 120), -2, 12)]
    two = [((90, 140, 220), 0, 16), ((236, 110, 90), 6, 14)]
    shots = [frame2(1.2, three, "B1  x1.2, three books"), frame2(1.3, two, "B2  x1.3, two books")]
    sheet = Image.new("RGB", (640 * 2 + 8, 480), (40, 30, 40))
    for i, s in enumerate(shots):
        sheet.paste(s, (i * 648, 0))
    sheet.save(os.path.join(HERE, "crt_b.png"))
    print("wrote crt_b.png")


def round3():
    """B2 picked. The search button pulses: a GIF and a close-up sheet."""
    global GLOW_T
    import math
    os.chdir(os.path.join(ROOT, "design", "character"))
    two = [((90, 140, 220), 0, 16), ((236, 110, 90), 6, 14)]
    frames = []
    global TWINKLE_I
    for i in range(20):
        TWINKLE_I = i
        frames.append(frame2(1.3, two, "B2  search glows and twinkles").convert("RGB"))
    frames[0].save(os.path.join(HERE, "crt_twinkle.gif"), save_all=True, append_images=frames[1:],
                   duration=75, loop=0)
    close = Image.new("RGB", (4 * 200 + 24, 200), (40, 30, 40))
    for j, i in enumerate((2, 7, 12, 16)):
        close.paste(frames[i].crop((150, 243, 250, 343)).resize((200, 200), Image.NEAREST), (j * 208, 0))
    close.save(os.path.join(HERE, "crt_twinkle_close.png"))
    frames[2].save(os.path.join(HERE, "crt_still.png"))
    print("wrote crt_twinkle.gif, crt_twinkle_close.png")


def main():
    round3()


def whole():
    """The whole CRT asset with its note, nothing cut off, on plain desk, at game size."""
    global TWINKLE_I
    TWINKLE_I = 2
    os.chdir(os.path.join(ROOT, "design", "character"))
    two = [((90, 140, 220), 0, 16), ((236, 110, 90), 6, 14)]
    im = Image.new("RGBA", (W, H))
    d = ImageDraw.Draw(im)
    desk(d)
    k = 1.3
    w = int(142 * k) // 2 * 2
    x0 = 20
    x1, top = crt_b(d, x0, books(d, x0 - 6, x0 + w + 4, two), k)
    note_tilted(im, x1 - 72, top + 9)
    import anim as a
    im.alpha_composite(a.standing(), (x1 + 34 - a.CX, GROUND - a.G - 1))
    im.resize((W * 2, H * 2), Image.NEAREST).save(os.path.join(HERE, "crt_whole.png"))
    print("wrote crt_whole.png")


if __name__ == "__main__":
    main()
    whole()
