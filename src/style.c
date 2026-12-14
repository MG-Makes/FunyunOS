#include "style.h"

#include <math.h>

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

int plate(const char *s, FontSize size, int cx, int y, bool lit)
{
    Text *t = text_render(s, size, lit ? GOLD_LIGHT : CREAM);
    if (!t) return 0;
    int w = text_w(t), h = text_h(t);
    panel(cx - w / 2 - 6, y, w + 12, h + 4, lit);
    draw_text(t, cx - w / 2, y + 2);
    text_free(t);
    return h + 8;
}

int button_icon(const char *name, int x, int cy)
{
    int dir = !strcmp(name, "UP") ? 0 : !strcmp(name, "DOWN") ? 1 : !strcmp(name, "LEFT") ? 2
            : !strcmp(name, "RIGHT") ? 3 : -1;
    if (dir >= 0) {
        /* a d-pad with one arm lit */
        int c = x + 10;
        draw_rect(c - 10, cy - 4, 21, 9, OUTLINE);
        draw_rect(c - 4, cy - 10, 9, 21, OUTLINE);
        draw_rect(c - 8, cy - 2, 17, 5, PANEL_LIGHT);
        draw_rect(c - 2, cy - 8, 5, 17, PANEL_LIGHT);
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
    if (round) {
        fill_ellipse(x + 11, cy, 12, 12, OUTLINE);
        fill_ellipse(x + 11, cy, 10, 10, PANEL_LIGHT);
    } else {
        fill_round_rect(x - 1, cy - h / 2 - 1, w + 2, h + 2, 8, OUTLINE);
        fill_round_rect(x + 1, cy - h / 2 + 1, w - 2, h - 2, 7, PANEL_LIGHT);
    }
    draw_text(t, x + w / 2 - tw / 2, cy - th / 2 + 2);
    text_free(t);
    return w;
}

static float hint_drop;

void hint_bar_drop(float k) { hint_drop = k; }

void hint_bar(const char *const *pairs)
{
    int y = SCREEN_H - 30 + (int)(32 * hint_drop);
    hint_drop = 0;
    if (y >= SCREEN_H) return;
    draw_rect(0, y, SCREEN_W, 30, PANEL);
    draw_rect(0, y, SCREEN_W, 2, OUTLINE);
    int x = 10;
    for (int i = 0; pairs[i] && pairs[i + 1]; i += 2) {
        x += button_icon(pairs[i], x, y + 16) + 4;
        Text *t = text_render(pairs[i + 1], FONT_SMALL, CREAM);
        draw_text(t, x, y + 16 - text_h(t) / 2 + 2);
        x += text_w(t) + 14;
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

static bool in_star(float x, float y, float r)
{
    /* a point is inside if it's inside the polygon of 10 corners */
    float px[10], py[10];
    for (int i = 0; i < 10; i++) {
        float a = -1.5707963f + (float)i * 0.6283185f, rr = i % 2 ? r * 0.45f : r;
        px[i] = cosf(a) * rr;
        py[i] = sinf(a) * rr;
    }
    bool in = false;
    for (int i = 0, j = 9; i < 10; j = i++) {
        if ((py[i] > y) != (py[j] > y) && x < (px[j] - px[i]) * (y - py[i]) / (py[j] - py[i]) + px[i]) in = !in;
    }
    return in;
}

void draw_star(int cx, int cy, int r)
{
    int R = r + 3;
    for (int y = -R; y <= R; y++) {
        for (int x = -R; x <= R; x++) {
            float fx = (float)x + 0.5f, fy = (float)y + 0.5f;
            Color c;
            if (in_star(fx, fy, (float)r)) {
                /* lit from the top left, shaded bottom right, a glint */
                if (x + y > r / 3) c = 0xD9901C;
                else if (x + y < -r / 2) c = GOLD_LIGHT;
                else c = GOLD;
                if (x >= -r / 3 - 1 && x <= -r / 3 + 1 && y >= -r / 4 - 2 && y <= -r / 4 + 1) c = 0xFFFFFF;
            } else if (in_star(fx, fy, (float)r + 2.6f)) {
                c = OUTLINE;
            } else {
                continue;
            }
            draw_rect(cx + x, cy + y, 1, 1, c);
        }
    }
}

void draw_house(int cx, int bottom)
{
    int w = 30, wall_h = 15, roof_h = 15;
    int x0 = cx - w / 2, wall_top = bottom - wall_h;
    /* chimney */
    draw_rect(cx + 6, wall_top - roof_h + 1, 7, 10, OUTLINE);
    draw_rect(cx + 8, wall_top - roof_h + 3, 3, 8, 0xB0503A);
    /* walls */
    draw_rect(x0 + 1, wall_top - 1, w - 2, wall_h + 1, OUTLINE);
    draw_rect(x0 + 3, wall_top, w - 6, wall_h - 2, CREAM);
    draw_rect(x0 + w - 9, wall_top, 6, wall_h - 2, 0xE6D4B0);
    /* door and window */
    draw_rect(cx - 7, bottom - 10, 7, 9, OUTLINE);
    draw_rect(cx - 6, bottom - 9, 5, 8, 0x9A6430);
    draw_rect(cx - 2, bottom - 6, 1, 1, GOLD);
    draw_rect(cx + 3, wall_top + 3, 7, 6, OUTLINE);
    draw_rect(cx + 4, wall_top + 4, 5, 4, 0x8AD0FF);
    draw_rect(cx + 4, wall_top + 4, 2, 2, 0xFFFFFF);
    /* roof: a triangle with a dark outline, lit left side, shingle lines */
    for (int i = 0; i <= roof_h; i++) {
        int half = 3 + (w / 2 + 2) * i / roof_h;
        int y = wall_top - roof_h + i;
        draw_rect(cx - half - 2, y, 2 * half + 4, 1, OUTLINE);
        if (i < 2) continue;
        Color c = i % 4 == 0 ? 0xA83A2C : 0xE0523E;
        draw_rect(cx - half, y, half, 1, i % 4 == 0 ? 0xC2463A : 0xF06A54);
        draw_rect(cx, y, half, 1, c);
    }
}
