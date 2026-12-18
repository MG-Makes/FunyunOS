/* The look of FunyunOS in one place.
 *
 * The rules, taken from chunky pixel-art games:
 *  - Everything has the same dark 2-pixel outline (OUTLINE).
 *  - Flat colours with one lighter strip on top and one darker strip
 *    underneath. No gradients on objects.
 *  - Text is the pixel font: cream with a dark outline, or dark brown
 *    when carved into wood.
 *  - UI panels are dark plum with a gold edge when something is chosen.
 *  - Wood for anything in the world that holds words (signs, plaques). */
#ifndef FUNYUN_STYLE_H
#define FUNYUN_STYLE_H

#include "platform.h"

#define OUTLINE 0x1E1620
#define CREAM 0xFFF4E0
#define INK 0x3A2418       /* text carved into wood */
#define PANEL 0x2A2238
#define PANEL_LIGHT 0x3E3452
#define GOLD 0xF2C230
#define GOLD_LIGHT 0xFFE58A
#define ORANGE 0xF07A2A
#define WOOD 0xC27C44
#define WOOD_LIGHT 0xE3A566
#define WOOD_DARK 0x8C5228
#define GLASS 0x9FE3F7
#define GLASS_LIGHT 0xE6FBFF
#define BLUSH 0xFF7A9A

Color mix(Color a, Color b, float t);
Color lighter(Color c, float k);
Color darker(Color c, float k);

/* A rounded box with the outline, a fill, a light strip on top and a dark
 * strip at the bottom. */
void box(int x, int y, int w, int h, int r, Color fill);

/* A dark panel for UI. lit: gold edge. */
void panel(int x, int y, int w, int h, bool lit);

/* Text on a small panel, centred on cx. Returns the panel's height. */
int plate(const char *s, FontSize size, int cx, int y, bool lit);
/* A plate no wider than max_w: on two lines if needed (growing upward from
 * y), the second cut with "..." if it still doesn't fit. */
int plate_fit(const char *s, FontSize size, int cx, int y, int max_w, bool lit);

/* A Miyoo button drawn as an icon ("A", "B", "L1", "SELECT", "UP", ...),
 * vertically centred on cy. Returns its width. */
int button_icon(const char *name, int x, int cy);

/* Small pixel-art icons for signs. Drawn at scale (2 = each pixel 2x2),
 * vertically centred on cy. Returns the width. */
typedef enum { ICON_GAMES, ICON_CONSOLES, ICON_PLAYED, ICON_TIME, ICON_TROPHY, ICON_STAR, ICON_HOUSE } IconId;
int icon_draw(IconId icon, int x, int cy, int scale);
int icon_width(IconId icon, int scale);

/* The favorites marker: a gold cartridge with a star label, 36 x 44. */
void draw_star_cart(int cx, int bottom);

/* A small CRT monitor, the overworld's sign. */
void draw_crt_icon(int cx, int bottom, int unit);

/* The full screens (search, profile, the start-on-boot question) share a
 * background and a header bar, with a head and shoulders or a magnifier.
 * Header text starts at SCREEN_TEXT_X, rows are panels at SCREEN_ROW_X. */
#define SCREEN_TEXT_X 62
#define SCREEN_ROW_X  18
#define SCREEN_HINT   0x9A96B0 /* quiet explaining text */
void screen_header(bool person);

/* The bottom bar: pairs of button name and what it does, NULL-terminated. */
/* How far (0..1) the next hint_bar is slid down off the screen. */
void hint_bar_drop(float k);
void hint_bar(const char *const *pairs);

#endif
