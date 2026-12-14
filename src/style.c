#include "style.h"

#include <string.h>

#include "character.h"

Color mix(Color a, Color b, float t)
{
    int r = (int)(((a >> 16) & 0xff) * (1 - t) + ((b >> 16) & 0xff) * t);
    int g = (int)(((a >> 8) & 0xff) * (1 - t) + ((b >> 8) & 0xff) * t);
    int bl = (int)((a & 0xff) * (1 - t) + (b & 0xff) * t);
    return (Color)((r << 16) | (g << 8) | bl);
}

Color lighter(Color c, float k) { return mix(c, 0xFFFFFF, k); }
Color darker(Color c, float k) { return mix(c, 0x000000, k); }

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

void hint_bar(const char *const *pairs)
{
    int y = SCREEN_H - 30;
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
