#include "computer.h"

#include <string.h>

#include "character.h"

ComputerStyle computer_style = COMPUTER_MODERN;
const char *const COMPUTER_NAMES[COMPUTER_STYLES] = {"MODERN", "MSDOS", "WIN95"};

#define BLACK 0x100E1E
#define WHITE 0xFFFFFF
#define GREY 0xC6C6CC
#define KEY_RED 0xB01E28
#define WRONG 0xE04640
/* MSDOS */
#define BLUE 0x182096
#define NIGHT 0x0C1054
#define NIGHT_LINE 0x141A6E
#define KEY_BLUE 0x2C3CC4
#define CYAN 0x5AE0E8
#define YELLOW 0xFFF06E
/* WIN95 */
#define NAVY 0x182080
#define TEAL 0x208084
#define SHADE 0x787884

static const ComputerColors COLORS[COMPUTER_STYLES] = {
    [COMPUTER_MODERN] = {CREAM, 0x9A96B0, GOLD_LIGHT, GOLD_LIGHT, 0xB0ACC8, CREAM, 0x8A86A0, 0xB0ACC8, CREAM, GOLD, 0x8A6478, PANEL, PANEL_LIGHT},
    [COMPUTER_DOS] = {WHITE, 0xAEB2E0, YELLOW, BLACK, YELLOW, WHITE, 0x8E96DC, WHITE, WHITE, YELLOW, 0x3C78B4, NIGHT, GREY},
    [COMPUTER_WIN] = {BLACK, 0x54546A, NAVY, WHITE, 0x46465C, BLACK, 0x70707E, BLACK, 0xD02830, NAVY, TEAL, 0xA4A4AE, 0x54546A},
};

const ComputerColors *computer_colors(void) { return &COLORS[computer_style]; }

static bool win(void) { return computer_style == COMPUTER_WIN; }
static bool modern(void) { return computer_style == COMPUTER_MODERN; }

int computer_text_y(void) { return win() || modern() ? 20 : 14; }

/* A grey button standing out, or a box sunk in. */
static void bevel(int x, int y, int w, int h, Color fill, bool sunk)
{
    draw_rect(x, y, w, h, BLACK);
    draw_rect(x + 2, y + 2, w - 4, h - 4, sunk ? WHITE : SHADE);
    draw_rect(x + 2, y + 2, w - 6, h - 6, sunk ? SHADE : WHITE);
    draw_rect(x + 4, y + 4, w - 8, h - 8, fill);
}

static void frame(int x, int y, int w, int h, Color c)
{
    draw_rect(x, y, w, 2, c);
    draw_rect(x, y + h - 2, w, 2, c);
    draw_rect(x, y, 2, h, c);
    draw_rect(x + w - 2, y, 2, h, c);
}

void computer_screen(HeadIcon icon, const char *title)
{
    if (modern()) {
        draw_rect(0, 0, SCREEN_W, SCREEN_H, 0x1C1828);
        panel(16, 12, SCREEN_W - 32, 38, true);
    } else if (win()) {
        draw_rect(0, 0, SCREEN_W, SCREEN_H, TEAL);
        bevel(4, 4, SCREEN_W - 8, SCREEN_H - 34, GREY, false);
        if (title) draw_rect(10, 10, SCREEN_W - 20, 38, NAVY);
        else bevel(12, 10, 496, 38, WHITE, true);
        bevel(602, 18, 22, 22, GREY, false); /* the x in the corner */
        for (int i = 0; i < 5; i++) {
            draw_rect(608 + i * 2, 24 + i * 2, 2, 2, BLACK);
            draw_rect(616 - i * 2, 24 + i * 2, 2, 2, BLACK);
        }
    } else {
        draw_rect(0, 0, SCREEN_W, SCREEN_H, NIGHT);
        for (int y = 50; y < SCREEN_H - 30; y += 4) draw_rect(0, y, SCREEN_W, 2, NIGHT_LINE);
        draw_rect(0, 0, SCREEN_W, 46, GREY);
        if (!title) draw_rect(12, 6, 516, 34, BLUE);
    }
    head_icon(icon, modern() ? 0 : win() ? -2 : -8);
    if (title) draw_text_now(title, FONT_MEDIUM, modern() ? CREAM : win() ? WHITE : BLACK, SCREEN_TEXT_X, computer_text_y());
}

void computer_window(int x, int y, int w, int h, const char *title)
{
    if (win() || modern()) return;
    draw_rect(x + 8, y + 8, w, h, BLACK);
    draw_rect(x, y, w, h, BLUE);
    frame(x + 4, y + 6, w - 8, h - 12, GREY);
    frame(x + 8, y + 10, w - 16, h - 20, GREY);
    if (!title) return;
    Text *t = text_render(title, FONT_SMALL, WHITE);
    int tw = text_w(t);
    draw_rect(x + w / 2 - tw / 2 - 8, y + 4, tw + 16, 10, BLUE);
    draw_text(t, x + w / 2 - tw / 2, y - 2);
    text_free(t);
}

void computer_info(int x, int y, int w, int h, const char *title)
{
    if (win()) bevel(x, y, w, h, WHITE, true);
    else computer_window(x, y, w, h, title);
}

void computer_row(int x, int y, int w, int h, bool picked)
{
    if (modern()) panel(x, y, w, h, picked);
    else if (win()) bevel(x, y, w, h, picked ? NAVY : GREY, false);
    else draw_rect(x, y, w, h, picked ? CYAN : BLUE);
}

void computer_group(int x, int y, int w, int h, bool picked)
{
    if (modern()) {
        panel(x, y, w, h, picked);
    } else if (win()) {
        bevel(x, y, w, h, GREY, false);
        if (picked) frame(x + 4, y + 4, w - 8, h - 8, NAVY);
    } else {
        draw_rect(x, y, w, h, BLUE);
        frame(x, y, w, h, picked ? CYAN : SHADE);
    }
}

void computer_key(int x, int y, int w, int h, const char *label, bool on, bool wrong)
{
    if (modern()) {
        fill_round_rect(x - 2, y - 2, w + 4, h + 4, 7, wrong ? WRONG : on ? GOLD : OUTLINE);
        fill_round_rect(x, y, w, h, 5, wrong ? WRONG : on ? GOLD_LIGHT : PANEL_LIGHT);
        draw_rect(x + 4, y + h - 3, w - 8, 2, wrong ? WRONG : on ? GOLD : PANEL);
    } else if (win()) bevel(x - 2, y - 2, w + 4, h + 4, wrong ? WRONG : on ? NAVY : GREY, false);
    else draw_rect(x, y, w, h, wrong ? WRONG : on ? CYAN : KEY_BLUE);
    Text *t = text_render(label, FONT_SMALL, modern() ? (on && !wrong ? INK : CREAM) : wrong || win() == on ? WHITE : BLACK);
    draw_text(t, x + w / 2 - text_w(t) / 2, y + h / 2 - text_h(t) / 2 + 2);
    text_free(t);
}

void computer_status(int w, int h, int *x, int *y)
{
    *x = win() ? 516 : modern() ? SCREEN_W - 24 - w : SCREEN_W - 12 - w;
    *y = win() ? 13 : modern() ? 15 : 7;
    if (modern()) panel(*x, *y, w, h, false);
    else if (win()) bevel(*x, *y, w, h, NIGHT, true);
    else draw_rect(*x, *y, w, h, NIGHT);
}

void computer_hints(const char *const *pairs)
{
    if (modern()) {
        hint_bar(pairs);
        return;
    }
    int y = SCREEN_H - 30;
    if (win()) bevel(0, y, SCREEN_W, 30, GREY, false);
    else draw_rect(0, y, SCREEN_W, 30, GREY);
    /* like hint_bar: the gaps shrink until everything fits */
    int total = 20, n = 0;
    for (int pass = 0, x = 12, gap = 0; pass < 2; pass++) {
        for (int i = 0; pairs[i] && pairs[i + 1]; i += 2) {
            Text *k = text_render(!strcmp(pairs[i], "UP") ? "Up/Down" : pairs[i], FONT_SMALL, KEY_RED);
            Text *t = text_render(pairs[i + 1], FONT_SMALL, BLACK);
            if (pass) {
                draw_text(k, x, y + 16 - text_h(k) / 2 + 2);
                draw_text(t, x + text_w(k) + 4, y + 16 - text_h(t) / 2 + 2);
                x += text_w(k) + 4 + text_w(t) + gap;
            } else {
                total += text_w(k) + 4 + text_w(t);
                n++;
            }
            text_free(k);
            text_free(t);
        }
        gap = n > 1 ? (SCREEN_W - total) / (n - 1) : 0;
        gap = gap > 20 ? 20 : gap < 4 ? 4 : gap;
    }
}
