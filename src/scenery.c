/* Each console's world gets the look of its era: palette, background and
 * ground. They borrow the general style of the time (four greens on the
 * Game Boy, layered parallax on the 16-bit consoles, flat-shaded polygons
 * on the PlayStation, neon for arcades) and copy no particular game.
 *
 * Everything follows style.h: flat colours, a light strip on top, the
 * shared outline colour. */
#include "scenery.h"

#include <math.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#include "style.h"
#include "tuning.h"

/* ---- time of day ---------------------------------------------------------- */

static float dark;     /* 0 daytime .. 0.8 night */
static Color warm;     /* the horizon's glow at dawn and dusk */
static float warm_amt;
static float test_hour = -1;

#define NIGHT_TOP 0x0E1230
#define NIGHT_LOW 0x2A2E5A
#define NIGHT_SHADE 0x161A36

void scenery_set_test_hour(float hour) { test_hour = hour; }

/* The Miyoo Mini Plus (model 354) and Mini Flip (285) have a clock chip that
 * keeps time while off. The plain Mini (283) doesn't: Onion just restores
 * the last saved time on it, so its hour is wrong. Only trust the clock on
 * a device with the chip and a believable year; otherwise it stays day. */
static bool clock_trusted(void)
{
#ifdef __EMSCRIPTEN__
    return true;
#else
    static int has_chip = -1;
    if (has_chip < 0) {
        has_chip = 0;
        int model = 0;
        FILE *f = fopen("/tmp/deviceModel", "r");
        if (f) {
            if (fscanf(f, "%d", &model) != 1) model = 0;
            fclose(f);
        }
        if ((model == 354 || model == 285) && access("/dev/rtc0", F_OK) == 0) has_chip = 1;
    }
    if (!has_chip) return false;
    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    return tm && tm->tm_year + 1900 >= 2024;
#endif
}

bool scenery_clock_trusted(void)
{
    return clock_trusted();
}

float scenery_hour(void)
{
    if (test_hour >= 0) return test_hour;
    if (!clock_trusted()) return -1;
    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    if (!tm) return -1;
    return (float)tm->tm_hour + tm->tm_min / 60.0f;
}

typedef struct { float hour, dark, warm_amt; Color warm; } Key;
static const Key KEYS[] = {
    {0.0f, 0.8f, 0.0f, 0xFFA0B4},  {5.0f, 0.8f, 0.0f, 0xFFA0B4},  {6.5f, 0.25f, 0.5f, 0xFFA0B4},
    {8.0f, 0.0f, 0.0f, 0xFFA0B4},  {16.5f, 0.0f, 0.0f, 0xFF8A40}, {18.5f, 0.2f, 0.6f, 0xFF8A40},
    {20.0f, 0.6f, 0.25f, 0xC060A0}, {21.0f, 0.8f, 0.0f, 0xC060A0}, {24.0f, 0.8f, 0.0f, 0xC060A0},
};

void scenery_begin(const Theme *t, bool cave)
{
    dark = warm_amt = 0;
    warm = 0xFFFFFF;
    /* Only outdoor landscapes follow the clock. Caves are dark anyway,
     * four-shade screens keep their shades, and arcades, computers, the
     * Vectrex, space and fantasy consoles keep their own palettes. */
    if (cave) return;
    switch (t->scene) {
    case SCENE_GB: case SCENE_ARCADE: case SCENE_COMPUTER: case SCENE_VECTOR: case SCENE_SPACE: case SCENE_FANTASY:
        return;
    default: break;
    }
    float h = scenery_hour();
    if (h < 0) return;
    for (size_t i = 0; i + 1 < sizeof KEYS / sizeof KEYS[0]; i++) {
        const Key *a = &KEYS[i], *b = &KEYS[i + 1];
        if (h < a->hour || h > b->hour) continue;
        float u = (h - a->hour) / (b->hour - a->hour);
        dark = a->dark + (b->dark - a->dark) * u;
        warm_amt = a->warm_amt + (b->warm_amt - a->warm_amt) * u;
        warm = mix(a->warm, b->warm, u);
        return;
    }
}

Color scenery_tint(Color c)
{
    if (dark <= 0 && warm_amt <= 0) return c;
    c = mix(c, warm, warm_amt * 0.12f);
    return mix(c, NIGHT_SHADE, dark * 0.55f);
}

static Color sky_top(const Theme *t) { return mix(mix(t->sky_top, warm, warm_amt * 0.15f), NIGHT_TOP, dark); }
static Color sky_low(const Theme *t) { return mix(mix(t->sky_bottom, warm, warm_amt * 0.7f), NIGHT_LOW, dark * 0.85f); }

/* ---- background pieces ----------------------------------------------------- */

static unsigned hash(int n)
{
    unsigned x = (unsigned)n * 2654435761u;
    x ^= x >> 15;
    x *= 2246822519u;
    x ^= x >> 13;
    return x;
}

/* A jump makes the background rise behind the level, so you see a bit more of
 * it: far layers most, near ones least. layer() is called with a layer's
 * scrolling speed before it is drawn, and everything drawn from here to the
 * ground code is moved by "sink" (up, so it's negative). */
static float lifted;
static int sink;
static int layer_rise(float speed) { return (int)(lifted * (1 - speed) * LIFT_WORLD) & ~1; }
static void layer(float speed) { sink = -layer_rise(speed); }
static void layer_still(void) { sink = 0; }
/* What stands on the ground is made longer, so it still reaches it. */
static void back_rect(int x, int y, int w, int h, Color c)
{
    draw_rect(x, y + sink, w, h > 2 && y + h == GROUND_Y ? h - sink : h, c);
}
#define draw_rect back_rect
#define fill_ellipse(x, y, rx, ry, c) fill_ellipse(x, (y) + sink, rx, ry, c)
#define fill_round_rect(x, y, w, h, r, c) fill_round_rect(x, (y) + sink, w, h, r, c)

static void sky_bands(Color top, Color low)
{
    layer_still();
    for (int i = 0; i < 24; i++) draw_rect(0, i * 17, SCREEN_W, 17, mix(top, low, i / 23.0f));
}

static void stars(float camera, float strength, Color sky)
{
    if (strength <= 0) return;
    layer(0.04f);
    int shift = (int)(camera * 0.04f);
    for (int i = 0; i < 46; i++) {
        unsigned h = hash(i + 7);
        int x = (int)((h % 4000u) - (unsigned)shift % 4000u + 8000u) % SCREEN_W;
        int y = 12 + (int)((h >> 12) % (unsigned)(GROUND_Y - 170));
        float tw = 0.6f + 0.4f * sinf((float)platform_time() * 2.0f + (float)i);
        Color c = mix(sky, 0xFFFFFF, strength * tw);
        int s = (h >> 20) % 4 == 0 ? 2 : 1;
        draw_rect(x, y, s * 2, s * 2, c);
    }
}

static void clouds(float camera, Color fill, Color edge)
{
    fill = scenery_tint(fill);
    edge = scenery_tint(edge);
    layer(0.12f);
    int cam_far = (int)(camera * 0.12f);
    for (int i = -1; i < 6; i++) {
        int base = (cam_far / 180) + i;
        int cx = base * 180 - cam_far + (base * 53 % 70);
        int cy = 70 + (base * 37 % 90 + 90) % 90;
        fill_ellipse(cx + 30, cy, 36, 12, edge);
        fill_ellipse(cx + 20, cy - 9, 20, 14, edge);
        fill_ellipse(cx + 44, cy - 6, 16, 11, edge);
        fill_ellipse(cx + 30, cy, 34, 10, fill);
        fill_ellipse(cx + 20, cy - 9, 18, 12, fill);
        fill_ellipse(cx + 44, cy - 6, 14, 9, fill);
    }
}

/* Rolling hills in 16-pixel steps with a lit edge. Returns nothing; stripes
 * > 0 adds the Game Boy's dithered shading in that colour. */
static void stepped_hills(float camera, float factor, float base, float amp, Color c, Color edge, Color stripes)
{
    layer(factor);
    int cam = (int)(camera * factor);
    for (int col = -1; col < SCREEN_W / 16 + 2; col++) {
        int wx = cam / 16 + col;
        float h = base + amp * (0.6f * sinf(wx * 0.11f) + 0.4f * sinf(wx * 0.37f + 1.3f));
        int x = col * 16 - cam % 16;
        draw_rect(x, GROUND_Y - (int)h - 2, 16, (int)h + 2, edge);
        draw_rect(x, GROUND_Y - (int)h, 16, (int)h, c);
        draw_rect(x, GROUND_Y - (int)h, 16, 3, lighter(c, 0.18f));
        if (stripes) {
            for (int y = GROUND_Y - (int)(h * 0.45f); y < GROUND_Y; y += 4) draw_rect(x, y, 16, 2, stripes);
        }
    }
}

/* Mountains made of 8-pixel columns: one peak every `every` pixels. */
static int peak_height(int wx, int every, int lo, int spread, float slope, int *side, int *peak)
{
    int k = wx >= 0 ? wx / every : (wx - every + 1) / every;
    int local = wx - k * every;
    int top = lo + (int)(hash(k * 3 + every) % (unsigned)spread);
    int d = local - every / 2;
    *side = d < 0 ? -1 : 1;
    if (peak) *peak = top;
    int h = top - (int)(fabsf((float)d) * slope);
    return h < 30 ? 30 : h;
}

static void snowy_mountains(float camera, Color rock, Color snow)
{
    layer(0.15f);
    int cam = (int)(camera * 0.15f);
    for (int col = -1; col < SCREEN_W / 8 + 2; col++) {
        int wx = cam / 8 * 8 + col * 8, side, top;
        int h = peak_height(wx, 220, 150, 70, 1.3f, &side, &top);
        int x = col * 8 - cam % 8;
        draw_rect(x, GROUND_Y - h - 2, 8, h + 2, darker(rock, 0.3f));
        draw_rect(x, GROUND_Y - h, 8, h, side < 0 ? rock : darker(rock, 0.12f));
        int cap = h - (top - 36);
        if (cap > 0) draw_rect(x, GROUND_Y - h, 8, cap, side < 0 ? snow : darker(snow, 0.1f));
    }
}

static void low_poly(float camera, float factor, int every, int lo, int spread, Color lit, Color shade)
{
    layer(factor);
    int cam = (int)(camera * factor);
    for (int col = -1; col < SCREEN_W / 8 + 2; col++) {
        int wx = cam / 8 * 8 + col * 8, side;
        int h = peak_height(wx, every, lo, spread, 1.25f, &side, NULL);
        int x = col * 8 - cam % 8;
        draw_rect(x, GROUND_Y - h, 8, h, side < 0 ? lit : shade);
    }
}

static void round_bumps(float camera, float factor, int every, int rx, int ry, int base_y, Color c, Color edge,
                        bool shine)
{
    layer(factor);
    int cam = (int)(camera * factor);
    for (int i = -1; i < SCREEN_W / every + 3; i++) {
        int k = cam / every + i;
        int cx = k * every - cam + (int)(hash(k + every) % 40u);
        int r = rx - (int)(hash(k * 7 + rx) % (unsigned)(rx / 3 + 1));
        int q = ry - (int)(hash(k * 5 + ry) % (unsigned)(ry / 3 + 1));
        fill_ellipse(cx, base_y, r + 2, q + 2, edge);
        fill_ellipse(cx, base_y, r, q, c);
        if (shine) fill_ellipse(cx - r / 3, base_y - q * 2 / 3, r / 4, q / 6 + 1, lighter(c, 0.25f));
    }
}

static void palm(int x, int base, Color trunk, Color leaf)
{
    for (int i = 0; i < 9; i++) {
        int tx = x + (i * i) / 12;
        draw_rect(tx - 4, base - i * 9 - 10, 9, 11, darker(trunk, 0.35f));
        draw_rect(tx - 2, base - i * 9 - 9, 5, 9, i % 2 ? trunk : lighter(trunk, 0.2f));
    }
    int top_x = x + 6, top_y = base - 88;
    static const int dx[] = {-20, -14, 0, 14, 20}, dy[] = {6, -6, -10, -6, 6};
    for (int k = 0; k < 5; k++) fill_ellipse(top_x + dx[k], top_y + dy[k], 18, 7, darker(leaf, 0.3f));
    for (int k = 0; k < 5; k++) fill_ellipse(top_x + dx[k], top_y + dy[k], 16, 5, leaf);
    fill_ellipse(top_x, top_y + 2, 5, 4, darker(trunk, 0.3f));
}

/* A far mountain range, one colour, 8-pixel columns. */
static void range(float camera, float factor, int every, int lo, int spread, Color c)
{
    low_poly(camera, factor, every, lo, spread, c, c);
}

/* Clumps of three round bumps sitting on base_y. dots: little flowers or
 * berries (0 for none). */
static void bushes(float camera, float factor, int every, int base_y, int r, Color c, Color edge, Color dots)
{
    layer(factor);
    int cam = (int)(camera * factor);
    for (int i = -1; i < SCREEN_W / every + 3; i++) {
        int k = cam / every + i;
        int cx = k * every - cam + (int)(hash(k * 13 + every) % (unsigned)(every / 2));
        int rr = r - (int)(hash(k * 3 + r) % (unsigned)(r / 3 + 1));
        int ox[3] = {-rr, 0, rr}, ry[3] = {rr * 3 / 4, rr, rr * 3 / 4};
        for (int b = 0; b < 3; b++) fill_ellipse(cx + ox[b], base_y, rr * 4 / 5 + 2, ry[b] + 2, edge);
        for (int b = 0; b < 3; b++) fill_ellipse(cx + ox[b], base_y, rr * 4 / 5, ry[b], c);
        fill_ellipse(cx - rr / 3, base_y - rr * 2 / 3, rr / 3, rr / 6 + 1, lighter(c, 0.25f));
        if (dots) {
            for (int d = 0; d < 4; d++) {
                unsigned h = hash(k * 7 + d);
                draw_rect(cx - rr + (int)(h % (unsigned)(rr * 2)), base_y - 4 - (int)((h >> 8) % (unsigned)(rr / 2 + 1)),
                          3, 3, dots);
            }
        }
    }
}

/* Round-topped trees on trunks standing on base_y. */
static void round_trees(float camera, float factor, int every, int base_y, int trunk_h, int r, Color leaf,
                        Color trunk, Color edge)
{
    layer(factor);
    int cam = (int)(camera * factor);
    for (int i = -1; i < SCREEN_W / every + 3; i++) {
        int k = cam / every + i;
        int cx = k * every - cam + (int)(hash(k * 17 + every) % (unsigned)(every / 3));
        int th = trunk_h + (int)(hash(k * 5) % 14u), rr = r - (int)(hash(k * 11) % (unsigned)(r / 4 + 1));
        draw_rect(cx - 5, base_y - th, 10, th, edge);
        draw_rect(cx - 3, base_y - th, 6, th, trunk);
        int cy = base_y - th - rr + 6;
        fill_ellipse(cx, cy, rr + 2, rr + 2, edge);
        fill_ellipse(cx, cy, rr, rr, leaf);
        fill_ellipse(cx + rr / 4, cy + rr / 3, rr * 2 / 3, rr / 2, darker(leaf, 0.12f));
        fill_ellipse(cx - rr / 3, cy - rr / 3, rr / 3, rr / 4, lighter(leaf, 0.22f));
    }
}

/* Pine trees in three tiers. */
static void pines(float camera, float factor, int every, int base_y, int h, Color c, Color edge)
{
    layer(factor);
    int cam = (int)(camera * factor);
    for (int i = -1; i < SCREEN_W / every + 3; i++) {
        int k = cam / every + i;
        int cx = k * every - cam + (int)(hash(k * 19 + every) % (unsigned)(every / 2));
        int hh = h - (int)(hash(k * 7 + h) % (unsigned)(h / 3));
        draw_rect(cx - 3, base_y - 12, 6, 12, edge);
        for (int t = 0; t < 3; t++) {
            int ty = base_y - hh + t * hh / 4, th = hh * 2 / 5;
            for (int dy = 0; dy < th; dy += 2) {
                int half = 3 + dy * (6 + t * 2) / 10;
                draw_rect(cx - half - 2, ty + dy, 2 * half + 4, 2, edge);
            }
        }
        for (int t = 0; t < 3; t++) {
            int ty = base_y - hh + t * hh / 4, th = hh * 2 / 5;
            for (int dy = 2; dy < th - 2; dy += 2) {
                int half = 3 + dy * (6 + t * 2) / 10;
                draw_rect(cx - half, ty + dy, 2 * half, 2, c);
                draw_rect(cx, ty + dy, half, 2, darker(c, 0.15f));
            }
        }
    }
}

/* Flat-topped cliffs of checkered earth with grass on top; some have a
 * waterfall. */
static void cliffs(float camera, float factor, Color earth, Color earth_dark, Color grass, Color water)
{
    layer(factor);
    int cam = (int)(camera * factor);
    int every = 330;
    float tm = (float)platform_time();
    for (int i = -1; i < SCREEN_W / every + 3; i++) {
        int k = cam / every + i;
        unsigned h = hash(k * 23 + 1);
        int w = 150 + (int)(h % 90u), top = GROUND_Y - 100 - (int)((h >> 8) % 50u);
        int x = k * every - cam + (int)((h >> 16) % 60u);
        draw_rect(x - 2, top - 2, w + 4, GROUND_Y - top + 2, darker(earth_dark, 0.3f));
        for (int y = top + 10, row = 0; y < GROUND_Y; y += 14, row++) {
            for (int cx = 0; cx < w; cx += 14) {
                int cw = cx + 14 > w ? w - cx : 14, ch = y + 14 > GROUND_Y ? GROUND_Y - y : 14;
                draw_rect(x + cx, y, cw, ch, (cx / 14 + row) % 2 ? earth : earth_dark);
            }
        }
        draw_rect(x - 2, top, w + 4, 10, grass);
        draw_rect(x - 2, top, w + 4, 2, lighter(grass, 0.35f));
        for (int z = 0; z < w; z += 14) draw_rect(x + z + 2, top + 10, 10, 3, grass);
        if (h % 2) { /* a waterfall over the front */
            int wx = x + w / 3, ww = 22;
            draw_rect(wx - 2, top + 4, ww + 4, GROUND_Y - top - 4, darker(water, 0.3f));
            draw_rect(wx, top + 4, ww, GROUND_Y - top - 4, water);
            for (int j = 0; j < 6; j++) {
                int sy = top + 6 + ((int)(tm * 90) + j * 23) % (GROUND_Y - top - 14);
                draw_rect(wx + 3 + (j * 7) % (ww - 6), sy, 2, 8, lighter(water, 0.6f));
            }
            fill_ellipse(wx + ww / 2, GROUND_Y - 2, ww / 2 + 8, 5, lighter(water, 0.7f));
        }
    }
}

/* A city skyline with lit windows. */
static void skyline(float camera, float factor, Color c, Color edge, Color lit)
{
    layer(factor);
    int cam = (int)(camera * factor);
    int every = 56;
    for (int i = -1; i < SCREEN_W / every + 3; i++) {
        int k = cam / every + i;
        unsigned h = hash(k * 29 + 3);
        int w = 34 + (int)(h % 20u), bh = 36 + (int)((h >> 6) % 64u);
        int x = k * every - cam, top = GROUND_Y - bh;
        draw_rect(x, top, w, bh, c);
        draw_rect(x, top, w, 2, edge);
        if ((h >> 4) % 3 == 0) draw_rect(x + w / 2 - 1, top - 14, 2, 14, edge); /* antenna */
        /* lit windows, a few of them flickering like failing neon */
        int tick = (int)(platform_time() * 8);
        for (int wy = top + 8, row = 0; wy < GROUND_Y - 6; wy += 12, row++) {
            for (int wx = 5, col = 0; wx < w - 6; wx += 8, col++) {
                unsigned wh = hash(k * 131 + row * 17 + col);
                if (wh % 5) continue;
                if (wh % 4 == 0 && hash(tick + (int)(wh >> 4)) % 7 == 0) continue;
                draw_rect(x + wx, wy, 3, 4, lit);
            }
        }
    }
}

/* Something small drifting through a world: leaves, petals, snow or embers.
 * Each piece has a fixed start from a hash and moves with time, so there is
 * nothing to keep track of between frames. fall and drift are pixels per
 * second; leaf pieces flip between a flat and an upright shape. */
static void drifters(float camera, int count, Color a, Color b, float fall, float drift, bool leaf)
{
    layer(0.7f);
    float tm = (float)platform_time();
    int span_w = SCREEN_W + 80, span_h = GROUND_Y + 40;
    for (int i = 0; i < count; i++) {
        unsigned h = hash(i * 7919 + 11);
        float speed = 0.6f + (h % 100u) / 100.0f * 0.8f;
        int x = ((int)((h % 2000u) + tm * drift * speed - camera * 0.7f) % span_w + span_w) % span_w - 40;
        int y = (((int)(((h >> 11) % 1000u) + tm * fall * speed) % span_h) + span_h) % span_h - 30;
        x += (int)(6 * sinf(tm * 1.7f + i));
        Color c = i % 3 ? a : b;
        if (leaf) {
            bool flat = sinf(tm * 4 + i * 1.3f) > 0;
            draw_rect(x, y, flat ? 6 : 4, flat ? 2 : 4, c);
            draw_rect(x + (flat ? 6 : 0), y + 2, 2, 2, darker(c, 0.3f));
        } else {
            int size = i % 4 == 0 ? 4 : 2;
            draw_rect(x, y, size, size, c);
        }
    }
}

/* ---- backgrounds per era --------------------------------------------------
 * Each has three or four layers moving at different speeds, the far ones
 * faded toward the sky. */

/* ---- early home consoles ---------------------------------------------------- */

/* Wide, chunky blocks in two colours, like 1980 hardware drew them. */
static void block_mountains(float camera, float factor, int col_w, int lo, int spread, Color c, Color top)
{
    layer(factor);
    int cam = (int)(camera * factor);
    for (int col = -1; col < SCREEN_W / col_w + 2; col++) {
        int wx = cam / col_w + col;
        int h = lo + (int)(spread * (0.55f * sinf(wx * 0.31f) + 0.45f * sinf(wx * 0.83f + 2.0f)));
        h = h / 8 * 8;
        int x = col * col_w - cam % col_w;
        draw_rect(x, GROUND_Y - h, col_w, h, c);
        draw_rect(x, GROUND_Y - h, col_w, 8, top);
    }
}

static void block_trees(float camera, float factor, int every, Color leaf, Color trunk)
{
    layer(factor);
    int cam = (int)(camera * factor);
    for (int i = -1; i < SCREEN_W / every + 3; i++) {
        int k = cam / every + i;
        int x = k * every - cam + (int)(hash(k + 91) % 60u);
        int h = 40 + (int)(hash(k * 3) % 3u) * 8;
        draw_rect(x - 4, GROUND_Y - h + 24, 8, h - 24, trunk);
        draw_rect(x - 16, GROUND_Y - h, 32, 24, leaf);
        draw_rect(x - 8, GROUND_Y - h - 8, 16, 8, leaf);
    }
}

/* ---- home computers --------------------------------------------------------- */

/* Horizontal bars with a bright middle, gently bobbing, from the demo era. */
static void raster_bars(Color a, Color b)
{
    layer_still();
    float tm = (float)platform_time();
    for (int bar = 0; bar < 3; bar++) {
        Color c = bar == 1 ? b : a;
        int cy = 60 + bar * 46 + (int)(10 * sinf(tm * 1.3f + bar * 1.7f));
        for (int r = -7; r <= 7; r++) {
            float k = 1.0f - fabsf((float)r) / 8.0f;
            draw_rect(0, cy + r * 2, SCREEN_W, 2, mix(darker(c, 0.6f), lighter(c, 0.5f), k));
        }
    }
}

/* Mountains shaded with a 2-pixel checker dither against the sky. */
static void dither_range(float camera, float factor, int every, int lo, int spread, Color c, Color dither)
{
    layer(factor);
    int cam = (int)(camera * factor);
    for (int col = -1; col < SCREEN_W / 8 + 2; col++) {
        int wx = cam / 8 * 8 + col * 8, side;
        int h = peak_height(wx, every, lo, spread, 1.1f, &side, NULL);
        int x = col * 8 - cam % 8;
        draw_rect(x, GROUND_Y - h, 8, h, c);
        if (side > 0) {
            for (int y = GROUND_Y - h; y < GROUND_Y; y += 4) {
                draw_rect(x, y, 2, 2, dither);
                draw_rect(x + 4, y, 2, 2, dither);
                draw_rect(x + 2, y + 2, 2, 2, dither);
                draw_rect(x + 6, y + 2, 2, 2, dither);
            }
        }
    }
}

/* ---- vector screen ---------------------------------------------------------- */

/* A mountain range drawn only as its outline, with a faint glow. */
static void vector_range(float camera, float factor, int every, int lo, int spread, Color c)
{
    layer(factor);
    int cam = (int)(camera * factor);
    Color glow = mix(c, 0x000000, 0.75f);
    int prev = -1;
    for (int col = -1; col < SCREEN_W / 4 + 2; col++) {
        int wx = cam / 4 * 4 + col * 4, side;
        int h = peak_height(wx, every, lo, spread, 1.0f, &side, NULL);
        int x = col * 4 - cam % 4, y = GROUND_Y - h;
        int y0 = prev < 0 ? y : prev, top = y < y0 ? y : y0, len = (y > y0 ? y - y0 : y0 - y) + 2;
        draw_rect(x - 1, top - 1, 6, len + 2, glow);
        draw_rect(x, top, 4, len, c);
        prev = y;
    }
}

/* ---- space ------------------------------------------------------------------ */

static void star_field(float camera)
{
    static const float speed[] = {0.03f, 0.08f, 0.16f};
    for (int depth = 0; depth < 3; depth++) {
        layer(speed[depth]);
        int shift = (int)(camera * speed[depth]);
        Color c = depth == 0 ? 0x6A6A8A : depth == 1 ? 0xB0B0D0 : 0xFFFFFF;
        for (int i = 0; i < 30; i++) {
            unsigned h = hash(i * 7 + depth * 1000 + 3);
            int x = (int)(((h % 2000u) + 4000u - (unsigned)shift % 2000u) % 2000u) % (SCREEN_W + 40) - 20;
            int y = 8 + (int)((h >> 11) % (unsigned)(GROUND_Y - 40));
            draw_rect(x, y, depth + 1, depth + 1, c);
        }
    }
}

/* Half of a flat ring around (cx, cy): the back half goes behind the planet. */
static void ring_half(int cx, int cy, int rx, int ry, int thick, Color c, bool front)
{
    int irx = rx - thick, iry = ry - thick / 3;
    for (int dy = front ? 0 : -ry; dy <= (front ? ry : -1); dy++) {
        float u = (float)dy / (float)ry;
        int ho = (int)(rx * sqrtf(1.0f - u * u)), hi = 0;
        if (dy > -iry && dy < iry) {
            float v = (float)dy / (float)iry;
            hi = (int)(irx * sqrtf(1.0f - v * v));
        }
        draw_rect(cx - ho, cy + dy, ho - hi, 1, c);
        draw_rect(cx + hi, cy + dy, ho - hi, 1, c);
    }
}

static void ringed_planet(int cx, int cy, int r, Color body, Color ring)
{
    ring_half(cx, cy, r * 2, r / 3, 12, darker(ring, 0.35f), false);
    fill_ellipse(cx, cy, r + 2, r + 2, darker(body, 0.35f));
    fill_ellipse(cx, cy, r, r, body);
    fill_ellipse(cx + r / 5, cy + r / 5, r * 3 / 4, r * 3 / 4, darker(body, 0.18f));
    fill_ellipse(cx - r / 3, cy - r / 3, r / 3, r / 4, lighter(body, 0.3f));
    ring_half(cx, cy, r * 2, r / 3, 12, ring, true);
}

static void asteroids(float camera, float factor, Color c)
{
    layer(factor);
    int cam = (int)(camera * factor);
    for (int i = -1; i < SCREEN_W / 210 + 3; i++) {
        int k = cam / 210 + i;
        unsigned h = hash(k + 401);
        int x = k * 210 - cam + (int)(h % 90u), y = 90 + (int)((h >> 8) % 150u), r = 10 + (int)((h >> 16) % 14u);
        fill_round_rect(x - r - 2, y - r * 2 / 3 - 2, r * 2 + 4, r * 4 / 3 + 4, r / 2, darker(c, 0.35f));
        fill_round_rect(x - r, y - r * 2 / 3, r * 2, r * 4 / 3, r / 2, c);
        draw_rect(x - r / 2, y - r / 3, r / 2, r / 3, lighter(c, 0.2f));
        draw_rect(x + r / 4, y + r / 6, r / 3, r / 4, darker(c, 0.25f));
    }
}

/* ---- fantasy consoles: everything on an 8-pixel grid ------------------------ */

static void chunky_clouds(float camera, Color c)
{
    layer(0.1f);
    int cam = (int)(camera * 0.1f);
    for (int i = -1; i < 5; i++) {
        int k = cam / 200 + i;
        int x = (k * 200 - cam + (int)(hash(k) % 80u)) / 8 * 8, y = (40 + (int)(hash(k * 3) % 110u)) / 8 * 8;
        draw_rect(x, y, 56, 16, c);
        draw_rect(x + 8, y - 8, 24, 8, c);
        draw_rect(x + 16, y - 16, 16, 8, c);
    }
}

static void chunky_hills(float camera, float factor, int base, int amp, Color c, Color top)
{
    layer(factor);
    int cam = (int)(camera * factor);
    for (int col = -1; col < SCREEN_W / 8 + 2; col++) {
        int wx = cam / 8 + col;
        int h = base + (int)(amp * (0.6f * sinf(wx * 0.07f) + 0.4f * sinf(wx * 0.19f + 1.0f)));
        h = h / 8 * 8;
        int x = col * 8 - cam % 8;
        draw_rect(x, GROUND_Y - h, 8, h, c);
        draw_rect(x, GROUND_Y - h, 8, 8, top);
    }
}

static void chunky_trees(float camera, float factor, int every, Color leaf, Color dark_leaf, Color trunk)
{
    layer(factor);
    int cam = (int)(camera * factor);
    for (int i = -1; i < SCREEN_W / every + 3; i++) {
        int k = cam / every + i;
        int x = (k * every - cam + (int)(hash(k + 33) % 60u)) / 8 * 8;
        draw_rect(x - 4, GROUND_Y - 24, 8, 24, trunk);
        draw_rect(x - 16, GROUND_Y - 56, 32, 32, leaf);
        draw_rect(x - 8, GROUND_Y - 64, 16, 8, leaf);
        draw_rect(x + 8, GROUND_Y - 48, 8, 24, dark_leaf);
        draw_rect(x - 8, GROUND_Y - 48, 8, 8, lighter(leaf, 0.3f));
    }
}

void scenery_back(const Theme *t, bool cave, float camera, float lift)
{
    lifted = lift;
    layer_still();
    Color top = sky_top(t), low = sky_low(t);
    Color hills = scenery_tint(t->hills);
    float night_stars = (dark - 0.35f) / 0.45f;
#define FAR(c, k) mix(scenery_tint(c), low, (k))

    if (cave) {
        sky_bands(t->sky_top, t->sky_bottom);
        int cam_far = (int)(camera * 0.12f);
        for (int i = -1; i < 12; i++) {
            int base = cam_far / 60 + i;
            int cx = base * 60 - cam_far;
            int len = 30 + (base * 37 % 50 + 50) % 50;
            for (int k = 0; k < len; k += 6) {
                int w = 22 - k * 20 / len;
                draw_rect(cx - w / 2 - 2, k, w + 4, 6, darker(t->hills, 0.2f));
                draw_rect(cx - w / 2, k, w, 6, t->hills);
            }
        }
        stepped_hills(camera, 0.35f, 130, 40, t->hills, darker(t->hills, 0.15f), 0);
        return;
    }

    switch (t->scene) {
    case SCENE_GB: {
        /* Four greens only: distant peaks, dithered hills, lollipop trees */
        Color L = t->sky_top, ML = t->hills, MD = t->ground, D = t->ground_dark;
        draw_rect(0, 0, SCREEN_W, GROUND_Y, L);
        if ((L & 0xFF) + ((L >> 8) & 0xFF) + ((L >> 16) & 0xFF) < 120) clouds(camera, ML, MD);
        else clouds(camera, lighter(L, 0.4f), ML);
        range(camera, 0.08f, 150, 120, 60, mix(L, ML, 0.5f));
        stepped_hills(camera, 0.25f, 70, 34, ML, MD, mix(ML, MD, 0.5f));
        round_trees(camera, 0.5f, 210, GROUND_Y, 26, 26, MD, D, D);
        break;
    }
    case SCENE_GBC: {
        /* Pastels: lilac mountains, mint hills in soft rings, flower bushes */
        sky_bands(top, low);
        stars(camera, night_stars, top);
        clouds(camera, mix(low, 0xFFFFFF, 0.85f), mix(top, 0xE070A0, 0.25f));
        range(camera, 0.08f, 190, 150, 60, FAR(0xC9B6F2, 0.3f));
        layer(0.3f);
        int cam = (int)(camera * 0.3f);
        for (int i = -1; i < SCREEN_W / 170 + 3; i++) {
            int k = cam / 170 + i;
            int cx = k * 170 - cam + (int)(hash(k + 170) % 40u);
            int r = 100 - (int)(hash(k * 7) % 30u), q = 70 - (int)(hash(k * 5) % 20u);
            fill_ellipse(cx, GROUND_Y, r + 2, q + 2, scenery_tint(darker(t->hills, 0.25f)));
            fill_ellipse(cx, GROUND_Y, r, q, hills);
            fill_ellipse(cx, GROUND_Y, r - 14, q - 14, lighter(hills, 0.12f));
            fill_ellipse(cx, GROUND_Y, r - 28, q - 28, hills);
        }
        bushes(camera, 0.55f, 190, GROUND_Y, 16, scenery_tint(0x7ACCA8), scenery_tint(0x4E9A7E), scenery_tint(0xFF8AB8));
        drifters(camera, 10, scenery_tint(0xFFB0D0), scenery_tint(0xFFFFFF), 22, 30, true); /* petals */
        break;
    }
    case SCENE_GBA: {
        /* Bright forest: blue mountains, a far tree line, trees, bushes */
        sky_bands(top, low);
        stars(camera, night_stars, top);
        clouds(camera, mix(low, 0xFFFFFF, 0.85f), mix(low, top, 0.5f));
        range(camera, 0.06f, 200, 170, 60, FAR(0x6A8AD8, 0.45f));
        Color far = mix(hills, low, 0.45f);
        round_bumps(camera, 0.16f, 60, 40, 40, GROUND_Y - 110, far, far, false);
        draw_rect(0, GROUND_Y - 110, SCREEN_W, 110, far);
        round_trees(camera, 0.35f, 150, GROUND_Y, 40, 34, hills, scenery_tint(0x7A4A2A), darker(hills, 0.2f));
        bushes(camera, 0.6f, 230, GROUND_Y, 15, scenery_tint(0x4FB85E), darker(scenery_tint(0x4FB85E), 0.2f), scenery_tint(0xFFF07A));
        drifters(camera, 9, scenery_tint(0xF2A03A), scenery_tint(0x86CC63), 26, 34, true); /* leaves */
        break;
    }
    case SCENE_NES: {
        /* One flat sky colour, black-edged clouds, round hills, bushes */
        draw_rect(0, 0, SCREEN_W, GROUND_Y, mix(top, low, 0.3f));
        stars(camera, night_stars, top);
        clouds(camera, 0xFFFFFF, OUTLINE);
        round_bumps(camera, 0.18f, 220, 80, 60, GROUND_Y, FAR(0x58B868, 0.25f), OUTLINE, false);
        round_bumps(camera, 0.35f, 300, 130, 90, GROUND_Y, hills, OUTLINE, false);
        layer(0.35f);
        int cam = (int)(camera * 0.35f);
        for (int i = -1; i < SCREEN_W / 300 + 3; i++) {
            int k = cam / 300 + i;
            int cx = k * 300 - cam + (int)(hash(k + 300) % 40u);
            draw_rect(cx - 30, GROUND_Y - 50, 6, 10, darker(hills, 0.3f));
            draw_rect(cx + 18, GROUND_Y - 34, 6, 10, darker(hills, 0.3f));
            draw_rect(cx - 6, GROUND_Y - 70, 6, 10, darker(hills, 0.3f));
        }
        bushes(camera, 0.6f, 260, GROUND_Y, 18, scenery_tint(0x48C058), OUTLINE, 0);
        break;
    }
    case SCENE_SNES: {
        /* Layers: snowy mountains, a pine forest, green hills */
        sky_bands(top, low);
        stars(camera, night_stars, top);
        clouds(camera, mix(low, 0xFFFFFF, 0.85f), mix(low, top, 0.5f));
        snowy_mountains(camera, FAR(0x8C9CD8, 0.2f), scenery_tint(0xF0F4FF));
        pines(camera, 0.26f, 46, GROUND_Y - 40, 70, FAR(0x2E7A6A, 0.2f), FAR(0x1C4E48, 0.2f));
        draw_rect(0, GROUND_Y - 42, SCREEN_W, 42, FAR(0x2E7A6A, 0.2f));
        stepped_hills(camera, 0.45f, 34, 16, hills, darker(hills, 0.18f), 0);
        drifters(camera, 40, 0xFFFFFF, scenery_tint(0xD8E4FF), 34, 10, false); /* snow */
        break;
    }
    case SCENE_MD: {
        /* Bright blue sky, sea on the horizon with islands, checkered
         * cliffs with waterfalls, palm trees */
        sky_bands(top, low);
        stars(camera, night_stars, top);
        clouds(camera, mix(low, 0xFFFFFF, 0.85f), mix(low, top, 0.5f));
        layer(0.05f);
        Color sea = scenery_tint(0x2456C8);
        int sea_y = GROUND_Y - 150;
        draw_rect(0, sea_y, SCREEN_W, GROUND_Y - sea_y, sea);
        round_bumps(camera, 0.05f, 260, 60, 14, sea_y, FAR(0x3A8A6A, 0.3f), FAR(0x2A6A52, 0.3f), false);
        layer(0.05f);
        draw_rect(0, sea_y, SCREEN_W, 2, lighter(sea, 0.5f));
        float tm = (float)platform_time();
        for (int r = 0; r < 14; r++) {
            int y = sea_y + 6 + r * 10;
            for (int i = 0; i < 9; i++) {
                int x = (int)((hash(r * 31 + i) % 700u) + (unsigned)(tm * (8 + r))) % (SCREEN_W + 60) - 30;
                draw_rect(x, y, 10 + (int)(hash(i + r) % 14u), 2, lighter(sea, 0.3f));
            }
        }
        cliffs(camera, 0.3f, scenery_tint(0xC07A3A), scenery_tint(0x9A5A26), scenery_tint(0x4CBA3A),
               scenery_tint(0x5AA8F0));
        layer(0.5f);
        int cam = (int)(camera * 0.5f);
        for (int i = -1; i < SCREEN_W / 260 + 3; i++) {
            int k = cam / 260 + i;
            int x = k * 260 - cam + (int)(hash(k) % 80u);
            palm(x, GROUND_Y, scenery_tint(0x9A6430), scenery_tint(0x2E9A3A));
        }
        break;
    }
    case SCENE_PS: {
        /* Dusk: a low sun behind three layers of flat-shaded polygon hills */
        sky_bands(top, low);
        stars(camera, night_stars > 0.2f ? night_stars : 0.2f, top);
        layer(0.03f);
        int sun_x = 500 - (int)(camera * 0.03f) % 80;
        fill_ellipse(sun_x, GROUND_Y - 196, 46, 46, mix(low, 0xFFD890, 0.35f));
        fill_ellipse(sun_x, GROUND_Y - 196, 36, 36, scenery_tint(0xFFC070));
        Color far_lit = mix(hills, low, 0.55f), far_shade = mix(darker(hills, 0.2f), low, 0.45f);
        low_poly(camera, 0.08f, 260, 190, 60, far_lit, far_shade);
        low_poly(camera, 0.2f, 180, 120, 50, mix(hills, low, 0.25f), mix(darker(hills, 0.3f), low, 0.2f));
        low_poly(camera, 0.4f, 140, 70, 40, mix(hills, 0xE08A70, 0.15f), darker(hills, 0.45f));
        drifters(camera, 12, scenery_tint(0xFFD27A), scenery_tint(0xFF9A5A), -14, 8, false); /* embers rising */
        break;
    }
    case SCENE_ARCADE: {
        /* Neon: a striped sun, dark mountains, a city with lit windows */
        sky_bands(t->sky_top, t->sky_bottom);
        stars(camera, 0.8f, t->sky_top);
        layer(0.02f);
        int cx = 430 - (int)(camera * 0.02f) % 60, cy = GROUND_Y - 110, r = 86;
        for (int dy = -r; dy <= r; dy++) {
            if (dy > 0 && dy % 14 < 3 + dy / 14) continue;
            float u = (float)dy / (float)r;
            int half = (int)(r * sqrtf(1.0f - u * u));
            draw_rect(cx - half, cy + dy, half * 2, 1, mix(GOLD_LIGHT, t->accent, (u + 1) / 2));
        }
        layer(0.18f);
        int cam = (int)(camera * 0.18f);
        for (int col = -1; col < SCREEN_W / 8 + 2; col++) {
            int wx = cam / 8 + col;
            int h = 60 + (int)(50 * fabsf(sinf(wx * 0.09f)) + 26 * fabsf(sinf(wx * 0.31f)));
            int x = col * 8 - cam % 8;
            draw_rect(x, GROUND_Y - h, 8, h, mix(t->hills, t->sky_bottom, 0.3f));
            draw_rect(x, GROUND_Y - h, 8, 2, mix(t->accent, t->sky_bottom, 0.3f));
        }
        skyline(camera, 0.4f, t->hills, mix(0x40D8FF, t->hills, 0.4f), mix(0xFFD24A, t->hills, 0.35f));
        break;
    }
    case SCENE_ATARI: {
        /* Hard colour bands for a sky, chunky mountains, block trees */
        for (int i = 0; i < 8; i++) draw_rect(0, i * GROUND_Y / 8, SCREEN_W, GROUND_Y / 8 + 1, mix(top, low, i / 7.0f));
        stars(camera, night_stars, top);
        block_mountains(camera, 0.12f, 32, 120, 50, FAR(t->hills, 0.45f), FAR(lighter(t->hills, 0.3f), 0.45f));
        block_mountains(camera, 0.3f, 24, 56, 26, hills, lighter(hills, 0.25f));
        block_trees(camera, 0.55f, 230, scenery_tint(t->ground), scenery_tint(darker(t->ground, 0.5f)));
        break;
    }
    case SCENE_COMPUTER: {
        /* Demo-era raster bars over dithered mountains */
        sky_bands(t->sky_top, t->sky_bottom);
        raster_bars(t->accent, t->hills);
        dither_range(camera, 0.1f, 220, 170, 50, mix(t->hills, t->sky_bottom, 0.5f), t->sky_top);
        dither_range(camera, 0.3f, 150, 90, 40, t->hills, darker(t->hills, 0.45f));
        break;
    }
    case SCENE_VECTOR: {
        /* Black, with mountains and a moon drawn as glowing lines */
        draw_rect(0, 0, SCREEN_W, GROUND_Y, t->sky_top);
        star_field(camera * 0.5f);
        layer(0.02f);
        int mx = 470 - (int)(camera * 0.02f) % 60;
        for (int a = 0; a < 90; a++) {
            float u = a * 6.2831853f / 90.0f;
            draw_rect(mx + (int)(40 * cosf(u)), 120 + (int)(40 * sinf(u)), 3, 3, mix(t->hills, 0, 0.4f));
        }
        vector_range(camera, 0.1f, 200, 160, 60, mix(t->hills, 0, 0.55f));
        vector_range(camera, 0.3f, 130, 80, 40, t->hills);
        break;
    }
    case SCENE_SPACE: {
        /* Stars at three depths, a ringed planet, drifting rocks */
        sky_bands(t->sky_top, t->sky_bottom);
        star_field(camera);
        layer(0.02f);
        ringed_planet(420 - (int)(camera * 0.02f) % 80, 130, 52, t->hills, t->accent);
        layer(0.04f);
        fill_ellipse(120 - (int)(camera * 0.04f) % 60, 70, 14, 14, mix(t->accent, t->sky_top, 0.3f));
        asteroids(camera, 0.3f, mix(t->ground, t->sky_bottom, 0.2f));
        break;
    }
    case SCENE_FANTASY: {
        /* Big chunky pixels in a small fixed palette */
        draw_rect(0, 0, SCREEN_W, GROUND_Y / 2, t->sky_top);
        draw_rect(0, GROUND_Y / 2, SCREEN_W, GROUND_Y - GROUND_Y / 2, t->sky_bottom);
        for (int x = 0; x < SCREEN_W; x += 16) draw_rect(x, GROUND_Y / 2 - 8, 8, 8, t->sky_bottom);
        chunky_clouds(camera, 0xFFF1E8);
        chunky_hills(camera, 0.15f, 120, 40, mix(t->hills, t->sky_top, 0.5f), mix(t->hills, t->sky_top, 0.3f));
        chunky_hills(camera, 0.3f, 56, 20, darker(t->hills, 0.35f), t->hills);
        chunky_trees(camera, 0.55f, 200, t->hills, darker(t->hills, 0.3f), t->ground);
        break;
    }
    default: {
        /* The hub: blue mountains, green hills, bushes */
        sky_bands(top, low);
        stars(camera, night_stars, top);
        clouds(camera, mix(low, 0xFFFFFF, 0.8f), mix(low, top, 0.5f));
        range(camera, 0.07f, 210, 150, 60, FAR(0x7A9AD8, 0.45f));
        stepped_hills(camera, 0.25f, 70, 40, mix(hills, low, 0.2f), mix(darker(hills, 0.15f), low, 0.2f), 0);
        bushes(camera, 0.5f, 240, GROUND_Y, 17, scenery_tint(0x4FA84A), darker(scenery_tint(0x4FA84A), 0.2f), 0);
        break;
    }
    }
#undef FAR
}

#undef draw_rect
#undef fill_ellipse
#undef fill_round_rect

/* ---- ground per era -------------------------------------------------------- */

static int clip0, clip1;

/* A rectangle cut to the span being drawn. */
static void span(int x, int y, int w, int h, Color c)
{
    int a = x < clip0 ? clip0 : x, b = x + w > clip1 ? clip1 : x + w;
    if (b > a) draw_rect(a, y, b - a, h, c);
}

/* Repeats tile_w-wide tiles across the screen, scrolled with the camera.
 * Calls fn with each tile's screen x and its index in the world. */
#define EACH_TILE(tile_w, cam, X, K)                                                             \
    for (int i_ = -1, X, K; i_ < SCREEN_W / (tile_w) + 2 && ((K = (cam) / (tile_w) + i_), \
                                                              (X = i_ * (tile_w) - (cam) % (tile_w)), 1); i_++)

static void grass_top(Color grass, int h)
{
    span(clip0, GROUND_Y, clip1 - clip0, h, grass);
    span(clip0, GROUND_Y, clip1 - clip0, 2, lighter(grass, 0.3f));
    span(clip0, GROUND_Y + h, clip1 - clip0, 2, OUTLINE);
}

/* The colour the ground has along its top. */
static Color ground_top(const Theme *t, Color g)
{
    switch (t->scene) {
    case SCENE_GB: case SCENE_FANTASY: return t->hills;
    case SCENE_GBC: return scenery_tint(0x8EDCB8);
    case SCENE_GBA: return scenery_tint(0x6CD45A);
    case SCENE_SNES: return scenery_tint(0x5CB84C);
    case SCENE_MD: return scenery_tint(0x58C83A);
    case SCENE_ATARI: return scenery_tint(t->accent);
    case SCENE_NES: case SCENE_ARCADE: case SCENE_COMPUTER: case SCENE_SPACE: return g;
    default: return lighter(g, 0.3f);
    }
}

void scenery_ground(const Theme *t, int x0, int x1, float camera)
{
    clip0 = x0 < 0 ? 0 : x0;
    clip1 = x1 > SCREEN_W ? SCREEN_W : x1;
    if (clip1 <= clip0) return;
    int cam = (int)camera;
    Color g = scenery_tint(t->ground), gd = scenery_tint(t->ground_dark);
    int full = clip1 - clip0, deep = SCREEN_H - GROUND_Y;
    span(clip0, GROUND_Y, full, deep, g);
    /* from higher up, a bit more ground shows behind you */
    int more = layer_rise(0.6f);
    if (more && t->scene != SCENE_VECTOR) span(clip0, GROUND_Y - more, full, more, darker(ground_top(t, g), 0.12f));

    switch (t->scene) {
    case SCENE_GB: {
        /* bricks */
        for (int row = 0; row * 16 < deep; row++) {
            int y = GROUND_Y + 8 + row * 16;
            span(clip0, y, full, 2, gd);
            int off = (row % 2) * 16;
            EACH_TILE(32, cam, x, k) { (void)k; span(x + off, y, 2, 16, gd); }
        }
        span(clip0, GROUND_Y, full, 6, t->hills);
        span(clip0, GROUND_Y, full, 2, t->sky_top);
        span(clip0, GROUND_Y + 6, full, 2, gd);
        break;
    }
    case SCENE_GBC: {
        Color dot = lighter(g, 0.25f);
        for (int row = 0; row < 3; row++) {
            EACH_TILE(24, cam, x, k) { (void)k; span(x + (row % 2) * 12, GROUND_Y + 22 + row * 20, 4, 4, dot); }
        }
        Color grass = scenery_tint(0x8EDCB8);
        grass_top(grass, 10);
        EACH_TILE(16, cam, x, k) {
            (void)k;
            span(x + 2, GROUND_Y + 10, 12, 4, grass);
            span(x + 4, GROUND_Y + 14, 8, 2, grass);
        }
        break;
    }
    case SCENE_GBA: {
        EACH_TILE(40, cam, x, k) {
            unsigned h = hash(k);
            int sx = x + (int)(h % 20u), sy = GROUND_Y + 22 + (int)((h >> 8) % 30u);
            span(sx, sy, 14, 8, lighter(g, 0.18f));
            span(sx + 2, sy - 2, 10, 2, lighter(g, 0.18f));
            span(sx, sy + 8, 14, 2, gd);
        }
        Color grass = scenery_tint(0x6CD45A);
        grass_top(grass, 10);
        EACH_TILE(40, cam, x, k) {
            unsigned h = hash(k * 7 + 1);
            if (h % 3) continue;
            int fx = x + (int)(h % 30u);
            span(fx, GROUND_Y - 4, 4, 4, scenery_tint(h % 2 ? 0xFF8AB8 : 0xFFF07A));
            span(fx + 1, GROUND_Y - 3, 2, 2, scenery_tint(0xFFFFFF));
        }
        break;
    }
    case SCENE_NES: {
        /* square blocks with bevelled edges */
        Color hi = lighter(g, 0.35f), lo = darker(g, 0.35f);
        for (int row = 0; row * 32 < deep; row++) {
            int y = GROUND_Y + row * 32;
            EACH_TILE(32, cam, x, k) {
                (void)k;
                span(x, y, 32, 3, hi);
                span(x, y, 3, 32, hi);
                span(x, y + 29, 32, 3, lo);
                span(x + 29, y, 3, 32, lo);
                span(x, y + 31, 32, 1, OUTLINE);
                span(x + 31, y, 1, 32, OUTLINE);
            }
        }
        break;
    }
    case SCENE_SNES: {
        EACH_TILE(48, cam, x, k) {
            unsigned h = hash(k + 5);
            int sx = x + (int)(h % 24u), sy = GROUND_Y + 26 + (int)((h >> 8) % 26u);
            Color rock = scenery_tint(0xA89A8C);
            span(sx - 1, sy - 1, 18, 12, OUTLINE);
            span(sx, sy, 16, 10, rock);
            span(sx, sy, 16, 3, lighter(rock, 0.3f));
        }
        Color grass = scenery_tint(0x5CB84C);
        grass_top(grass, 12);
        EACH_TILE(12, cam, x, k) { span(x + 3, GROUND_Y + 12, 6, (int)(hash(k) % 3u) + 2, grass); }
        break;
    }
    case SCENE_MD: {
        /* a checkerboard of earth under bright grass with a zigzag edge */
        for (int row = 0; row * 16 < deep; row++) {
            int y = GROUND_Y + 12 + row * 16;
            EACH_TILE(16, cam, x, k) {
                if ((k + row) % 2 == 0) span(x, y, 16, 16, gd);
            }
        }
        Color grass = scenery_tint(0x58C83A);
        grass_top(grass, 12);
        EACH_TILE(16, cam, x, k) {
            (void)k;
            span(x + 2, GROUND_Y + 12, 12, 2, grass);
            span(x + 4, GROUND_Y + 14, 8, 2, grass);
            span(x + 6, GROUND_Y + 16, 4, 2, grass);
        }
        break;
    }
    case SCENE_PS: {
        for (int row = 0; row * 24 < deep; row++) {
            int y = GROUND_Y + 6 + row * 24;
            span(clip0, y, full, 2, gd);
            EACH_TILE(48, cam, x, k) { (void)k; span(x + (row % 2) * 24, y, 2, 24, gd); }
        }
        span(clip0, GROUND_Y, full, 4, lighter(g, 0.3f));
        span(clip0, GROUND_Y + 4, full, 2, OUTLINE);
        break;
    }
    case SCENE_ARCADE: {
        /* a neon grid running off to the horizon */
        Color line = mix(g, 0xB040FF, 0.6f);
        static const int rows[] = {8, 15, 24, 35, 49, 66};
        for (size_t r = 0; r < sizeof rows / sizeof rows[0]; r++) span(clip0, GROUND_Y + rows[r], full, 2, line);
        int vx = SCREEN_W / 2, vy = GROUND_Y - 60;
        EACH_TILE(64, cam, xt, k) {
            (void)k;
            for (int y = GROUND_Y; y < SCREEN_H; y += 3) {
                float u = (float)(y - vy) / (float)(GROUND_Y - vy);
                int x = vx + (int)((xt - vx) * u);
                span(x, y, 2, 3, mix(g, 0x40D8FF, 0.55f));
            }
        }
        span(clip0, GROUND_Y, full, 3, t->accent);
        span(clip0, GROUND_Y + 3, full, 2, mix(g, t->accent, 0.4f));
        break;
    }
    case SCENE_ATARI: {
        /* flat ground, one bright stripe on top, wide scanline stripes */
        span(clip0, GROUND_Y, full, 8, scenery_tint(t->accent));
        span(clip0, GROUND_Y + 8, full, 4, OUTLINE);
        for (int y = GROUND_Y + 24; y < SCREEN_H; y += 16) span(clip0, y, full, 6, gd);
        break;
    }
    case SCENE_COMPUTER: {
        /* staggered 8x8 cells, like character-mode graphics */
        for (int row = 0; row * 8 < deep - 8; row++) {
            int y = GROUND_Y + 8 + row * 8;
            EACH_TILE(16, cam, x, k) {
                if (hash(k * 13 + row) % 3u == 0) span(x + (row % 2) * 8, y, 8, 8, gd);
            }
        }
        span(clip0, GROUND_Y, full, 6, t->accent);
        span(clip0, GROUND_Y + 6, full, 2, OUTLINE);
        break;
    }
    case SCENE_VECTOR: {
        /* a line grid running off to the horizon */
        static const int rows[] = {10, 22, 38, 58};
        span(clip0, GROUND_Y, full, 2, t->accent);
        for (size_t r = 0; r < sizeof rows / sizeof rows[0]; r++) span(clip0, GROUND_Y + rows[r], full, 1, mix(t->accent, 0, 0.5f));
        int vx = SCREEN_W / 2, vy = GROUND_Y - 80;
        EACH_TILE(80, cam, xt, k) {
            (void)k;
            for (int y = GROUND_Y; y < SCREEN_H; y += 2) {
                float u = (float)(y - vy) / (float)(GROUND_Y - vy);
                span(vx + (int)((xt - vx) * u), y, 1, 2, mix(t->accent, 0, 0.5f));
            }
        }
        break;
    }
    case SCENE_SPACE: {
        /* metal deck plates with rivets */
        Color hi = lighter(g, 0.3f), seam = darker(g, 0.4f);
        span(clip0, GROUND_Y, full, 4, hi);
        span(clip0, GROUND_Y + 4, full, 2, OUTLINE);
        span(clip0, GROUND_Y + 10, full, 3, t->accent);
        for (int row = 0; row * 28 < deep - 16; row++) {
            int y = GROUND_Y + 16 + row * 28;
            span(clip0, y, full, 2, seam);
            EACH_TILE(64, cam, x, k) {
                (void)k;
                int ox = (row % 2) * 32;
                span(x + ox, y, 2, 28, seam);
                span(x + ox + 6, y + 6, 3, 3, hi);
                span(x + ox + 54, y + 6, 3, 3, hi);
            }
        }
        break;
    }
    case SCENE_FANTASY: {
        /* 8x8 tiles: grass on top, speckled earth */
        span(clip0, GROUND_Y, full, 8, t->hills);
        span(clip0, GROUND_Y + 8, full, 8, darker(t->hills, 0.35f));
        for (int row = 0; row * 8 < deep - 16; row++) {
            EACH_TILE(8, cam, x, k) {
                if (hash(k * 31 + row * 7) % 5u == 0) span(x, GROUND_Y + 16 + row * 8, 8, 8, gd);
            }
        }
        break;
    }
    default: {
        EACH_TILE(32, cam, x, k) {
            if (k % 2 == 0) continue;
            for (int r = 0; r < 2; r++) span(x + r * 16, GROUND_Y + 10 + r * 26, 32, 24, gd);
        }
        Color grass = lighter(g, 0.35f);
        span(clip0, GROUND_Y, full, 8, grass);
        span(clip0, GROUND_Y + 8, full, 2, OUTLINE);
        span(clip0, GROUND_Y, full, 2, lighter(grass, 0.3f));
        break;
    }
    }
}
