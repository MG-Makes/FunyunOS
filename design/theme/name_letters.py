"""Mock-ups of the name on the backpack: python3 design/theme/name_letters.py
Writes name_letters_options.png (each style with 4 to 8 letter names) and
name_letters_in_game.png (each style on a real screen). Half-pixel units: 1 = 2x2."""
import re, os
from PIL import Image, ImageDraw
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = HERE + '/../..'
CREAM = (253, 246, 229, 255); TEAL = (130, 180, 171, 255); DEEP = (47, 84, 92, 255)
ROOM = 80  # NAME_ROOM / 2

# ---- the game's 5x7 font, read from src/font.c
F5 = {}
for i, m in enumerate(re.findall(r'\*/ "([^"]*)"', open(ROOT + '/src/font.c').read())):
    F5[chr(32 + i)] = m.split('|')

# ---- new block letters, 10 rows: bar, bar, gap, gap, bar, bar, gap, gap, bar, bar
# columns: 2 stroke, 4 inside, 2 stroke (M and W: a 2 wide stroke in the middle too)
B = {
'A': '.######. ######## ##....## ##....## ######## ######## ##....## ##....## ##....## ##....##',
'B': '#######. ######## ##....## ##....## #######. #######. ##....## ##....## ######## #######.',
'C': '.######. ######## ##....## ##...... ##...... ##...... ##...... ##....## ######## .######.',
'D': '#######. ######## ##....## ##....## ##....## ##....## ##....## ##....## ######## #######.',
'E': '######## ######## ##...... ##...... ######.. ######.. ##...... ##...... ######## ########',
'F': '######## ######## ##...... ##...... ######.. ######.. ##...... ##...... ##...... ##......',
'G': '.######. ######## ##...... ##...... ##..#### ##..#### ##....## ##....## ######## .######.',
'H': '##....## ##....## ##....## ##....## ######## ######## ##....## ##....## ##....## ##....##',
'I': '## ## ## ## ## ## ## ## ## ##',
'J': '......## ......## ......## ......## ......## ......## ##....## ##....## ######## .######.',
'K': '##....## ##...### ##..###. ##.###.. #####... #####... ##.###.. ##..###. ##...### ##....##',
'L': '##...... ##...... ##...... ##...... ##...... ##...... ##...... ##...... ######## ########',
'M': '##......## ###....### ####..#### ########## ##.####.## ##..##..## ##......## ##......## ##......## ##......##',
'N': '##....## ###...## ####..## ####..## ##.##.## ##.##.## ##..#### ##..#### ##...### ##....##',
'O': '.######. ######## ##....## ##....## ##....## ##....## ##....## ##....## ######## .######.',
'P': '#######. ######## ##....## ##....## ######## #######. ##...... ##...... ##...... ##......',
'Q': '.######. ######## ##....## ##....## ##....## ##....## ##.##.## ##..#### ######## .####.##',
'R': '#######. ######## ##....## ##....## ######## #######. ##.###.. ##..###. ##...### ##....##',
'S': '.####### ######## ##...... ##...... #######. .####### ......## ......## ######## #######.',
'T': '######## ######## ...##... ...##... ...##... ...##... ...##... ...##... ...##... ...##...',
'U': '##....## ##....## ##....## ##....## ##....## ##....## ##....## ##....## ######## .######.',
'V': '##....## ##....## ##....## ##....## ##....## ##....## ###..### .##..##. .######. ...##...',
'W': '##......## ##......## ##......## ##......## ##..##..## ##.####.## ########## ####..#### ###....### ##......##',
'X': '##....## ##....## ###..### .######. ..####.. ..####.. .######. ###..### ##....## ##....##',
'Y': '##....## ##....## ###..### .######. ..####.. ...##... ...##... ...##... ...##... ...##...',
'Z': '######## ######## .....### ....###. ...###.. ..###... .###.... ###..... ######## ########',
}
# size: stroke columns, inside columns, bar rows, gap rows, space between letters
SIZES = [((2, 2), 2, (1, 2), 3, 4), ((2, 2), 2, (1, 2), 3, 3), ((1, 2), 1.5, (1, 2), 3, 3),
         ((1, 2), 1.5, (1, 2), 3, 2), ((1, 2), 1, (1, 2), 3, 2), ((1, 1), 1, (1, 1), 3, 2), ((1, 1), 1, (1, 1), 3, 1)]

def spans(n, size):
    st, inn = size[0], size[1]
    if n == 2: return [st[0], st[1]]
    w = [st[0], st[1]] + [0] * (n - 4) + [st[1], st[0]]
    mid = n - 4
    pat = {1: [1] * mid, 2: [2] * mid, 1.5: [1, 2, 2, 1] if mid == 4 else [1, 1, 2, 2, 1, 1]}[inn]
    w[2:n - 2] = pat
    return w

def block(name, sizes=SIZES):
    """set of lit half-pixels, width, height"""
    for size in sizes:
        a, b = size[2]
        # 18 rows (36 px) at every size: the room between the zip pull and what stands in front
        rows = [a, b, 3, 2 if a + b == 3 else 3, b, a, *((2, 2) if a + b == 3 else (3, 3)), b, a]
        px, x = set(), 0
        for ch in name:
            g = B[ch].split(); w = spans(len(g[0]), size); y = 0
            for r, line in enumerate(g):
                cx = x
                for c, v in enumerate(line):
                    if v == '#': px |= {(cx + i, y + j) for i in range(w[c]) for j in range(rows[r])}
                    cx += w[c]
                y += rows[r]
            x += sum(w) + size[4]
        if x - size[4] <= ROOM: break
    return px, x - size[4], y

def now(name):  # src/desk.c, in real pixels
    def width(S, dot, gap): return sum((len(F5[c][0]) - 1) * S + dot + gap for c in name) - gap
    S, dot, gap = (3, 6, 3) if len(name) <= 8 else (2, 4, 2)
    if width(S, dot, gap) > 160: gap = 2
    if width(S, dot, gap) > 160: S, dot, gap = 2, 2, 2
    out, x = [], 0
    for ch in name:
        for r, line in enumerate(F5[ch]):
            for c, v in enumerate(line):
                if v == '#': out.append((x + c * S, r * 4, dot, 4))
        x += (len(F5[ch][0]) - 1) * S + dot + gap
    return out, x - gap, 28

R = (0, 3, 5, 8, 10, 13, 15, 18)  # 7 font rows over 18
def plain(name):  # the same font, not doubled sideways
    n = sum(len(F5[c][0]) for c in name)
    for s, h, g in ((3, 3, 3), (2, 3, 2), (2, 3, 1), (1, 2, 2), (1, 2, 1)):
        if n * s + g * (len(name) - 1) <= ROOM: break
    px, x = set(), 0
    for ch in name:
        for r, line in enumerate(F5[ch]):
            for c, v in enumerate(line):
                if v == '#': px |= {(x + c * s + i, R[r] + j) for i in range(s) for j in range(R[r + 1] - R[r])}
        x += len(F5[ch][0]) * s + g
    return px, x - g, 18

def dots(im, px, ox, oy, col):
    d = ImageDraw.Draw(im)
    for x, y in px: d.rectangle([ox + 2 * x, oy + 2 * y, ox + 2 * x + 1, oy + 2 * y + 1], fill=col)

def draw(im, style, name, cx, cy, bottom):
    """cx, cy: where the game centres the name now. bottom: lowest row letters may use."""
    if style == 'now':
        rs, w, h = now(name); x, y = (cx - w // 2) & ~1, (cy - h // 2) & ~1
        for a, b, c, e in rs: ImageDraw.Draw(im).rectangle([x + a, y + b, x + a + c - 1, y + b + e - 1], fill=CREAM)
        return
    px, w, h = plain(name) if style == 'plain' else block(name)
    x = (cx - w) & ~1; y = bottom - 2 * h
    if style == 'shadow':
        dots(im, {(a + i, b + j) for a, b in px for i in (-1, 0, 1) for j in (-1, 0, 1, 2)}, x, y, DEEP)
    if style == 'patch':
        d = ImageDraw.Draw(im); m = 6
        d.rectangle([x - m, y - m + 2, x + 2 * w + m - 1, y + 2 * h + m - 3], fill=CREAM)
        d.rectangle([x - m + 2, y - m, x + 2 * w + m - 3, y + 2 * h + m - 1], fill=CREAM)
    dots(im, px, x, y, DEEP if style in ('patch', 'dark') else CREAM)

STYLES = [('now', '1. Now'), ('plain', '2. Same font, not thickened'), ('block', '3. New block letters'),
          ('shadow', '4. Block, dark edge'), ('dark', '5. Block, dark thread'), ('patch', '6. Block on a patch')]
NAMES = ['MATT', 'EMILY', 'CHARLIE', 'WILLIAMS']

def label(im, s, x, y, col=(40, 30, 50, 255)):
    for ch in s:
        for r, line in enumerate(F5[ch]):
            for c, v in enumerate(line):
                if v == '#': ImageDraw.Draw(im).rectangle([x + 2 * c, y + 2 * r, x + 2 * c + 1, y + 2 * r + 1], fill=col)
        x += 2 * len(F5[ch][0]) + 2

def main():
    bag = Image.open(ROOT + '/web/desk/bag.png').convert('RGBA').crop((50, 50, 270, 196))
    W, H = 228, 154
    sheet = Image.new('RGBA', (W * len(NAMES) + 8, (H + 24) * len(STYLES) + 8), (255, 238, 208, 255))
    for r, (st, title) in enumerate(STYLES):
        label(sheet, title, 10, r * (H + 24) + 10)
        for c, n in enumerate(NAMES):
            t = Image.new('RGBA', bag.size, (255, 238, 208, 255)); t.alpha_composite(bag)
            draw(t, st, n, 100, 104, 120)
            sheet.paste(t, (c * W + 8, r * (H + 24) + 30))
    sheet.save(HERE + '/name_letters_options.png')
    # two real screens with the name painted out; what stands in front of the bag stays in front
    shot = Image.open(HERE + '/name_letters_base.png').convert('RGBA'); w, h = shot.size
    BAG = {TEAL, (128, 162, 159, 255), (127, 153, 154, 255), (167, 199, 184, 255)}
    out = Image.new('RGBA', (2 * (w + 10) + 10, 3 * (h + 30) + 5), (40, 30, 50, 255))
    for i, (st, title) in enumerate(STYLES):
        s = shot.copy()
        for cx in (115, 345): draw(s, st, 'MATT', cx, 158, 174)
        for q in range(w * h):
            at = (q % w, q // w)
            if shot.getpixel(at) not in BAG: s.putpixel(at, shot.getpixel(at))
        x, y = 10 + (i % 2) * (w + 10), 8 + (i // 2) * (h + 30)
        out.paste(s, (x, y + 20)); label(out, title, x, y, CREAM)
    out.save(HERE + '/name_letters_in_game.png')
main()
