#include "style.h"

#include <math.h>

#include <stdio.h>
#include <string.h>

#include "character.h"

Color mix(Color a, Color b, float t)
{
    int r = (int)(((a >> 16) & 0xff) * (1 - t) + ((b >> 16) & 0xff) * t);
    int g = (int)(((a >> 8) & 0xff) * (1 - t) + ((b >> 8) & 0xff) * t);
    int bl = (int)((a & 0xff) * (1 - t) + (b & 0xff) * t);
    return (Color)((r << 16) | (g << 8) | bl);
}

/* Shading leans toward colour instead of white and black: highlights toward
 * a warm cream, shadows toward a deep blue-purple, the way pixel artists
 * shift hue along a ramp. Mixing with plain black makes greens and browns
 * muddy. */
#define LIGHT_TINT 0xFFF6D0
#define SHADE_TINT 0x241848
Color lighter(Color c, float k) { return mix(c, LIGHT_TINT, k); }
Color darker(Color c, float k) { return mix(c, SHADE_TINT, k); }

void box(int x, int y, int w, int h, int r, Color fill)
{
    fill_round_rect(x - 2, y - 2, w + 4, h + 4, r + 2, OUTLINE);
    fill_round_rect(x, y, w, h, r, darker(fill, 0.22f));
    fill_round_rect(x, y, w, h - 3, r, fill);
    int inset = r > 3 ? r - 1 : 2;
    if (w > 2 * inset + 2) draw_rect(x + inset, y + 2, w - 2 * inset, 2, lighter(fill, 0.35f));
}

void panel(int x, int y, int w, int h, bool lit)
{
    fill_round_rect(x - 2, y - 2, w + 4, h + 4, 7, lit ? GOLD : OUTLINE);
    fill_round_rect(x, y, w, h, 5, PANEL);
    if (w > 12) draw_rect(x + 5, y + 2, w - 10, 2, PANEL_LIGHT);
}

/* A small wooden board: the one style for labels on things in the world
 * (doors, pipes, search, the die), matching the wooden signs. Lit (you're
 * at it): a gold edge. */
static void board(int x, int y, int w, int h, bool lit)
{
    if (lit) fill_round_rect(x - 4, y - 4, w + 8, h + 8, 7, GOLD);
    box(x, y, w, h, 4, WOOD);
}

int plate(const char *s, FontSize size, int cx, int y, bool lit)
{
    Text *t = text_render(s, size, lit ? GOLD_LIGHT : CREAM);
    if (!t) return 0;
    int w = text_w(t), h = text_h(t);
    board(cx - w / 2 - 8, y, w + 16, h + 4, lit);
    /* the letters (7 rows, then 2 for descenders) sit a little above the middle
     * of the surface, so start 2 px down to centre them on the board */
    draw_text(t, cx - w / 2, y + 2);
    text_free(t);
    return h + 8;
}

/* The longest start of s, cut at a space, that fits max_w; "" if none. */
static int fit_words(const char *s, FontSize size, int max_w)
{
    int best = 0;
    char buf[256];
    for (int i = 1; s[i - 1] && i < (int)sizeof buf; i++) {
        if (s[i] != ' ' && s[i] != 0) continue;
        snprintf(buf, sizeof buf, "%.*s", i, s);
        Text *t = text_render(buf, size, CREAM);
        bool ok = t && text_w(t) <= max_w;
        text_free(t);
        if (!ok) break;
        best = i;
    }
    return best;
}

int plate_fit(const char *s, FontSize size, int cx, int y, int max_w, bool lit)
{
    Color c = lit ? GOLD_LIGHT : CREAM;
    Text *one = text_render(s, size, c);
    if (one && text_w(one) <= max_w - 12) {
        text_free(one);
        return plate(s, size, cx, y, lit);
    }
    text_free(one);
    /* two lines: as much as fits on the first, the rest (cut with "...") on the second */
    char a[256], b[256];
    int n = fit_words(s, size, max_w - 12);
    if (n == 0) n = (int)strlen(s) / 2;
    snprintf(a, sizeof a, "%.*s", n, s);
    const char *rest = s + n;
    while (*rest == ' ') rest++;
    snprintf(b, sizeof b, "%s", rest);
    Text *t2 = text_render(b, size, c);
    while (t2 && text_w(t2) > max_w - 12 && strlen(b) > 4) {
        size_t len = strlen(b) - 4;
        while (len > 1 && b[len - 1] == ' ') len--;
        b[len] = 0;
        strcat(b, "...");
        text_free(t2);
        t2 = text_render(b, size, c);
    }
    Text *t1 = text_render(a, size, c);
    if (!t1 || !t2) { text_free(t1); text_free(t2); return 0; }
    int w = text_w(t1) > text_w(t2) ? text_w(t1) : text_w(t2), lh = text_h(t1) - 4;
    int h = lh * 2 + 4;
    y -= lh; /* grows upward, so it stays clear of what's on top of the door */
    board(cx - w / 2 - 8, y, w + 16, h + 4, lit);
    draw_text(t1, cx - text_w(t1) / 2, y + 2);
    draw_text(t2, cx - text_w(t2) / 2, y + 2 + lh);
    text_free(t1);
    text_free(t2);
    return h + 8;
}

int button_icon(const char *name, int x, int cy)
{
    int dir = !strcmp(name, "UP") ? 0 : !strcmp(name, "DOWN") ? 1 : !strcmp(name, "LEFT") ? 2
            : !strcmp(name, "RIGHT") ? 3 : -1;
    if (dir >= 0) {
        /* a d-pad with one arm lit: light grey on a dark outline, so it
         * stands out on the plum panels */
        int c = x + 10;
        draw_rect(c - 10, cy - 4, 21, 9, OUTLINE);
        draw_rect(c - 4, cy - 10, 9, 21, OUTLINE);
        draw_rect(c - 8, cy - 2, 17, 5, 0xB8AECB);
        draw_rect(c - 2, cy - 8, 5, 17, 0xB8AECB);
        if (dir == 0) { draw_rect(c - 2, cy - 8, 5, 6, GOLD); }
        if (dir == 1) { draw_rect(c - 2, cy + 3, 5, 6, GOLD); }
        if (dir == 2) { draw_rect(c - 8, cy - 2, 6, 5, GOLD); }
        if (dir == 3) { draw_rect(c + 3, cy - 2, 6, 5, GOLD); }
        return 22;
    }
    Text *t = text_render(name, FONT_SMALL, CREAM);
    int tw = text_w(t), th = text_h(t);
    bool round = strlen(name) == 1;
    int w = round ? 22 : tw + 10, h = 22;
    /* a light ring, like the d-pad, so buttons stand out on plum panels */
    if (round) {
        fill_ellipse(x + 11, cy, 12, 12, OUTLINE);
        fill_ellipse(x + 11, cy, 10, 10, 0xB8AECB);
        fill_ellipse(x + 11, cy, 8, 8, PANEL_LIGHT);
    } else {
        fill_round_rect(x - 1, cy - h / 2 - 1, w + 2, h + 2, 8, OUTLINE);
        fill_round_rect(x + 1, cy - h / 2 + 1, w - 2, h - 2, 7, 0xB8AECB);
        fill_round_rect(x + 3, cy - h / 2 + 3, w - 6, h - 6, 5, PANEL_LIGHT);
    }
    draw_text(t, x + w / 2 - tw / 2, cy - th / 2 + 2);
    text_free(t);
    return w;
}

static float hint_drop;

void head_icon(HeadIcon icon, int dy)
{
    if (icon == HEAD_SETUP) { /* the gear on the monitor's button */
        static const char *const GEAR[11] = {"....###....", ".##.###.##.", ".#########.", "..#######..", "####...####", "####...####",
                                             "####...####", "..#######..", ".#########.", ".##.###.##.", "....###...."};
        for (int r = 0; r < 11; r++)
            for (int c = 0; c < 11; c++)
                if (GEAR[r][c] == '#') draw_rect(28 + c * 2, 20 + dy + r * 2, 2, 2, ORANGE);
    } else if (icon == HEAD_WELCOME) {
        icon_draw(ICON_STAR, 24, 31 + dy, 4);
    } else if (icon == HEAD_NAME) {
        fill_ellipse(38, 24 + dy, 6, 6, ORANGE);
        fill_round_rect(28, 32 + dy, 20, 12, 6, ORANGE);
    } else {
        fill_ellipse(38, 29 + dy, 10, 10, OUTLINE);
        fill_ellipse(38, 29 + dy, 8, 8, ORANGE);
        fill_ellipse(38, 29 + dy, 5, 5, GLASS);
        for (int i = 0; i < 6; i++) draw_rect(44 + i, 35 + dy + i, 4, 4, OUTLINE);
    }
}

void hint_bar_drop(float k) { hint_drop = k; }

void hint_bar(const char *const *pairs)
{
    int y = SCREEN_H - 30 + (int)(32 * hint_drop);
    hint_drop = 0;
    if (y >= SCREEN_H) return;
    draw_rect(0, y, SCREEN_W, 30, PANEL);
    draw_rect(0, y, SCREEN_W, 2, OUTLINE);
    /* the gap between pairs shrinks (down to 4 px) until everything fits */
    int total = 10, n = 0;
    for (int i = 0; pairs[i] && pairs[i + 1]; i += 2, n++) {
        const char *b = pairs[i];
        bool pad = !strcmp(b, "UP") || !strcmp(b, "DOWN") || strlen(b) == 1;
        Text *tb = text_render(b, FONT_SMALL, CREAM), *tl = text_render(pairs[i + 1], FONT_SMALL, CREAM);
        total += (pad ? 22 : text_w(tb) + 10) + 4 + text_w(tl);
        text_free(tb);
        text_free(tl);
    }
    int gap = n > 0 ? (SCREEN_W - 10 - total) / n : 14;
    if (gap > 14) gap = 14;
    if (gap < 4) gap = 4;
    int x = 10;
    for (int i = 0; pairs[i] && pairs[i + 1]; i += 2) {
        x += button_icon(pairs[i], x, y + 16) + 4;
        Text *t = text_render(pairs[i + 1], FONT_SMALL, CREAM);
        draw_text(t, x, y + 16 - text_h(t) / 2 + 2);
        x += text_w(t) + gap;
        text_free(t);
    }
}

/* ---- icons ---------------------------------------------------------------- */

/* '#' outline, '.' nothing, letters: the icon's own colours. */
typedef struct {
    const char *rows[10];
    Color a, b, c, d, e;
} Icon;

static const Icon ICONS[] = {
    [ICON_GAMES] = {{".#######..",
                     ".#aaaaa#..",
                     ".#abbba##.",
                     ".#abbbaa#.",
                     ".#abbbaa#.",
                     ".#aaaaaa#.",
                     ".#aaaaaa#.",
                     ".#acacac#.",
                     ".########.", NULL},
                    0xB8B4C4, GOLD, 0x6E6878, 0, 0},
    [ICON_CONSOLES] = {{"..######..",
                        ".#aaaaaa#.",
                        ".#bbbbbb#.",
                        ".#bbbbbb#.",
                        ".#aaaaaa#.",
                        ".#acaaaa#.",
                        ".#cccada#.",
                        ".#acaaaa#.",
                        ".#aaaaaa#.",
                        "..######.."},
                       0x9A98B0, 0x3FB0E8, OUTLINE, 0xE04432, 0},
    [ICON_PLAYED] = {{".##########.",
                      "#aaaaaaaaaa#",
                      "#aacaaaadaa#",
                      "#acccaadaea#",
                      "#aacaaaaeaa#",
                      "#aaaa##aaaa#",
                      ".####..####.", NULL},
                     0x6E68D8, 0, OUTLINE, 0xFF6A6A, 0x6ADF6A},
    [ICON_TIME] = {{"...####...",
                    ".##aaaa##.",
                    ".#aaacaa#.",
                    "#aaaacaaa#",
                    "#aaaacaaa#",
                    "#aaaaccca#",
                    "#aaaaaaaa#",
                    ".#aaaaaa#.",
                    ".##aaaa##.",
                    "...####..."},
                   CREAM, 0, OUTLINE, 0, 0},
    [ICON_TROPHY] = {{"##########",
                      "#aabaaaaa#",
                      "#aabaaaaa#",
                      ".#abaaaa#.",
                      ".#aaaaaa#.",
                      "..#aaaa#..",
                      "...#aa#...",
                      "...#aa#...",
                      "..#cccc#..",
                      "..######.."},
                     GOLD, GOLD_LIGHT, WOOD_DARK, 0, 0},
    [ICON_STAR] = {{"...#...",
                    "..#a#..",
                    "###a###",
                    "#aaaaa#",
                    ".#aaa#.",
                    "#aa#aa#",
                    "###.###", NULL},
                   GOLD_LIGHT, 0, 0, 0, 0},
    [ICON_HOUSE] = {{"....##....",
                     "...#aa#...",
                     "..#aaaa#..",
                     ".#aaaaaa#.",
                     "#aaaaaaaa#",
                     "##bbbbbb##",
                     ".#bbccbb#.",
                     ".#bbccbb#.",
                     ".#bbccbb#.",
                     ".########."},
                    0xE0523E, CREAM, 0x8A5A2E, 0, 0},
};

int icon_width(IconId id, int scale)
{
    int w = 0;
    for (int r = 0; r < 10 && ICONS[id].rows[r]; r++) {
        int n = (int)strlen(ICONS[id].rows[r]);
        if (n > w) w = n;
    }
    return w * scale;
}

int icon_draw(IconId id, int x, int cy, int scale)
{
    const Icon *ic = &ICONS[id];
    int rows = 0, w = 0;
    while (rows < 10 && ic->rows[rows]) {
        int n = (int)strlen(ic->rows[rows]);
        if (n > w) w = n;
        rows++;
    }
    int y0 = cy - rows * scale / 2;
    for (int r = 0; r < rows; r++) {
        const char *row = ic->rows[r];
        for (int k = 0; row[k]; k++) {
            Color c;
            switch (row[k]) {
            case '#': c = OUTLINE; break;
            case 'a': c = ic->a; break;
            case 'b': c = ic->b; break;
            case 'c': c = ic->c; break;
            case 'd': c = ic->d; break;
            case 'e': c = ic->e; break;
            default: continue;
            }
            draw_rect(x + k * scale, y0 + r * scale, scale, scale, c);
        }
    }
    return w * scale;
}

/* ---- finer star and house ---------------------------------------------- */

/* The favorites marker: a gold game cartridge with a star on its label,
 * drawn by the same rules as the consoles (chunky blocks, an outline, flat
 * colours, a light strip on top). 36 x 44 pixels, standing on bottom. */
void draw_star_cart(int cx, int bottom)
{
    /* the chest's gold star, in 2-pixel blocks: 21 x 20, standing on bottom */
#define B(x, y, w, h, c) draw_rect(cx + (x) * 2, bottom + (y) * 2, (w) * 2, (h) * 2, (c))
    static const unsigned char HALF[] = {0, 1, 1, 2, 2, 3, 9, 8, 7, 6, 5, 5, 6, 6, 7, 7, 8, 8};
    const int rows = sizeof HALF;
    for (int y = 0; y < rows; y++) B(-HALF[y] - 1, y - rows - 1, HALF[y] * 2 + 3, 3, OUTLINE);
    for (int y = 0; y < rows; y++) {
        int notch = y > 12 ? (y - 12) * 2 - 1 : 0; /* between the two legs */
        B(-HALF[y], y - rows, HALF[y] * 2 + 1, 1, y < 7 ? GOLD_LIGHT : y < 12 ? GOLD : 0xE0A424);
        if (notch) B(-notch / 2 - 1, y - rows, notch + 2 - notch % 2, 1, OUTLINE);
    }
    B(-3, -10, 2, 1, 0xFFF8D8);
#undef B
}

/* A bed: what stands for My Room, the overworld. 24 x 17 blocks of `unit`
 * pixels, standing on bottom. */
void draw_bed_icon(int cx, int bottom, int unit)
{
#define B(x, y, w, h, c) draw_rect(cx + (x) * unit, bottom + (y) * unit, (w) * unit, (h) * unit, (c))
    const Color blanket = 0x4E8FC8, fold = 0xBFE0F4, sheet = 0xFFF8EA;
    B(-12, -17, 4, 17, OUTLINE); /* headboard and footboard */
    B(8, -12, 4, 12, OUTLINE);
    B(-9, -9, 18, 7, OUTLINE);   /* frame and mattress */
    B(-8, -8, 16, 3, sheet);
    B(-8, -5, 16, 2, WOOD);
    B(-8, -13, 8, 5, OUTLINE);   /* pillow */
    B(-8, -12, 7, 4, sheet);
    B(-8, -9, 7, 1, 0xD8CCD8);
    B(-1, -12, 10, 8, OUTLINE);  /* blanket, folded back at the top */
    B(0, -11, 8, 7, blanket);
    B(0, -11, 8, 1, lighter(blanket, 0.35f));
    B(0, -11, 2, 7, fold);
    B(0, -4, 8, 1, WOOD);
    B(4, -8, 2, 2, GOLD_LIGHT);
    B(-11, -16, 2, 15, WOOD);
    B(-11, -16, 2, 1, WOOD_LIGHT);
    B(9, -11, 2, 10, WOOD);
    B(9, -11, 2, 1, WOOD_LIGHT);
#undef B
}
