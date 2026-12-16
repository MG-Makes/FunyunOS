/* The overworld's desk. The big things (CRT, can, chest, pile, note) and the
 * room behind are pictures, made by design/theme/export_game.py into
 * web/desk/. The cartridge holders are drawn here, one cartridge per console,
 * after design/theme/cart.py. */
#include "desk.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "font.h"
#include "style.h"
#include "tuning.h"

const int DESK_STAND_X[DESK_STANDS] = {626, 794, 886, 1004, 1150};
const int DESK_STAND_Y[DESK_STANDS] = {GROUND_Y - 48, GROUND_Y - 80, GROUND_Y - 112, GROUND_Y - 144,
                                       GROUND_Y - 176};
const int DESK_STAND_HALF[DESK_STANDS] = {44, 36, 38, 60, 36};

/* ---- the cartridge holders ----------------------------------------------
 * In half-size pixels, like the art scripts: double them for the screen. */
#define MAX_CARTS 128
#define PER_HOLDER 6
#define FIRST_CART 802
#define HOLDER_GAP 64
#define SHELF_Y 194   /* the top of the holder's floor board */

typedef struct { int x, w; } Cart;
typedef struct { int wall[PER_HOLDER + 1], count, wall_h; } Holder;

static Cart carts[MAX_CARTS];
static Holder holders[MAX_CARTS / PER_HOLDER + 1];
static int cart_count, holder_count;

/* colour, top-corner cutout (triangle, square, quarter circle, none; which side), texture */
typedef struct { Color col; char cut; bool right, grab; } Look;
static const Look LOOKS[] = {
    {0x96BE78, 't', true, false},  {0xAAAABA, 's', false, true}, {0x3C3C54, 'q', true, false},
    {0xE26254, 't', false, true},  {0xF0DEB0, 's', true, false}, {0x5A8CD2, 0, false, true},
    {0x8E6AB8, 'q', false, false}, {0xF0A848, 't', true, true},
};
#define LOOK_COUNT ((int)(sizeof LOOKS / sizeof LOOKS[0]))
static const int WANT[] = {20, 34, 22, 26, 36, 24}; /* widths they'd like to be */

static int icon_side(int w) { return w - 8 < 16 ? w - 8 : 16; }

/* The narrowest cartridge, 3 times as tall as wide, that fits its texture,
 * icon and name. */
static int min_width(const char *name)
{
    int w = 12;
    while (w < 80 && w * 3 < 10 + 8 + 4 + icon_side(w) * 3 / 2 + 4 + font_width(name) + 4) w++;
    return w;
}

int desk_layout(const Library *lib)
{
    cart_count = lib->count < MAX_CARTS ? lib->count : MAX_CARTS;
    holder_count = 0;
    int x = FIRST_CART, end = FIRST_CART;
    for (int i = 0; i < cart_count; i += PER_HOLDER) {
        Holder *h = &holders[holder_count++];
        h->count = cart_count - i < PER_HOLDER ? cart_count - i : PER_HOLDER;
        h->wall[0] = x - 7;
        int tallest = 0;
        for (int k = 0; k < h->count; k++) {
            int w = min_width(lib->consoles[i + k].label), want = WANT[(i + k) % 6];
            if (want > w) w = want;
            carts[i + k] = (Cart){x, w};
            x += w + 14;
            h->wall[k + 1] = x - 8;
            if (w > tallest) tallest = w;
        }
        h->wall_h = tallest * 3 * 6 / 10;
        end = h->wall[h->count] + 4;
        x = end + HOLDER_GAP;
    }
    return end * 2;
}

void desk_cart(int console, int *x, int *half, int *top)
{
    Cart c = console >= 0 && console < cart_count ? carts[console] : (Cart){FIRST_CART, 24};
    *x = (c.x * 2 + c.w) & ~1;
    *half = c.w;
    *top = (SHELF_Y - 1 - c.w * 3) * 2;
}

/* ---- drawing ------------------------------------------------------------ */

static int cam; /* the camera, kept even so everything stays on the 2x2 grid */

/* A rectangle in half-size pixels, both ends included (as the art draws). */
static void R(int x0, int y0, int x1, int y1, Color c)
{
    if (x1 >= x0 && y1 >= y0) draw_rect(x0 * 2 - cam, y0 * 2, (x1 - x0 + 1) * 2, (y1 - y0 + 1) * 2, c);
}

static void B(int x0, int y0, int x1, int y1, Color fill)
{
    R(x0, y0, x1, y1, OUTLINE);
    R(x0 + 1, y0 + 1, x1 - 1, y1 - 1, fill);
}

/* The game's pixel font, plain (no outline), from half-size (x, y). */
static int write(int x, int y, const char *s, Color c)
{
    while (*s) {
        unsigned char ch;
        s = font_next(s, &ch);
        const Glyph *g = font_glyph(ch);
        for (int row = 0; row < FONT_ROWS; row++)
            for (int col = 0; col < g->w; col++)
                if (g->rows[row] >> col & 1) R(x + col, y + row, x + col, y + row, c);
        x += g->w + 1;
    }
    return x;
}

/* ... turned to read bottom to top, ending above (x, bottom). */
static void write_up(int x, int bottom, const char *s, Color c)
{
    int u0 = bottom - 1;
    while (*s) {
        unsigned char ch;
        s = font_next(s, &ch);
        const Glyph *g = font_glyph(ch);
        for (int row = 0; row < FONT_ROWS; row++)
            for (int col = 0; col < g->w; col++)
                if (g->rows[row] >> col & 1) R(x + row, u0 - col, x + row, u0 - col, c);
        u0 -= g->w + 1;
    }
}

static void draw_cart(const Level *lv, int i)
{
    const Console *con = &lv->lib->consoles[i];
    Look look = LOOKS[(i + i / LOOK_COUNT) % LOOK_COUNT];
    int w = carts[i].w, x0 = carts[i].x, x1 = x0 + w;
    int bot = SHELF_Y - 1, top = bot - w * 3;
    Color lit = lighter(look.col, 0.3f), dark = darker(look.col, 0.25f);

    /* the body: the rows with the corner cut out, then the rest */
    int c = look.cut ? 7 : 0, pl = x0, pr = x1;
    for (int j = 0; j <= c; j++) {
        int in = 0;
        if (look.cut == 't') in = c - j;
        if (look.cut == 's') in = j < c ? c : 0;
        if (look.cut == 'q') in = (int)sqrtf((float)(c * c - j * j));
        int l = x0 + (look.right ? 0 : in), r = x1 - (look.right ? in : 0);
        if (j == 0) {
            R(l, top, r, top, OUTLINE);
        } else {
            R(l, top + j, r, top + j, look.col);
            R(l, top + j, pl > l ? pl : l, top + j, OUTLINE);
            R(pr < r ? pr : r, top + j, r, top + j, OUTLINE);
        }
        pl = l;
        pr = r;
    }
    B(x0, top + c + 1, x1, bot, look.col);
    R(x0 + 1, top + c + 1, x1 - 1, top + c + 1, look.col);
    R(x0 + (look.right ? 1 : c + 1), top + 1, x1 - (look.right ? c + 1 : 1), top + 1, lit);
    R(x1 - 1, top + c + 2, x1 - 1, bot - 1, dark);

    int side = icon_side(w), name = font_width(con->label);
    int icon_y1 = bot - 4 - name - 4, icon_y0 = icon_y1 - side * 3 / 2;

    /* grip texture above the icon */
    for (int y = top + 10; y < icon_y0 - 4; y += look.grab ? 4 : 3) {
        if (!look.grab) {
            R(x0 + 4, y, x1 - 5, y, dark);
            continue;
        }
        for (int x = x0 + 4 + (y / 4 % 2) * 2; x < x1 - 4; x += 4) {
            R(x, y, x + 1, y + 1, dark);
            R(x, y, x, y, lit);
        }
    }

    /* the console's head, lying on its side */
    int mx = (x0 * 2 + w - cam) & ~1, my = (icon_y0 + icon_y1) & ~1;
    int h = console_icon_h(con->id);
    float scale = h > 0 ? (float)(side * 2) / h : 0.8f;
    if (scale > 1) scale = 1;
    draw_turn_begin(mx, my);
    console_icon_draw(con->id, mx, my + (int)(h * scale) / 2, scale);
    draw_turn_end();

    bool pale = ((look.col >> 16) & 0xFF) + ((look.col >> 8) & 0xFF) + (look.col & 0xFF) > 420;
    write_up(x0 + w / 2 - 3, bot - 6, con->label, pale ? 0x281E32 : 0xFFFAE8);
}

#define BACK_WOOD 0xB07C50
#define WOOD_C    0xCE9660
#define WOOD_HIGH 0xECB87C
#define WOOD_LOW  0xA87046

/* lit: the cartridge you're at or going into, or -1 */
static void draw_holder(const Level *lv, int n, int lit, bool entering)
{
    const Holder *h = &holders[n];
    int x0 = h->wall[0] - 4, x1 = h->wall[h->count] + 4, top = SHELF_Y - h->wall_h;
    if (x1 * 2 - cam < -20 || x0 * 2 - cam > SCREEN_W + 20) return;

    B(x0, top, x1, SHELF_Y, BACK_WOOD);
    R(x0 + 1, top + 1, x1 - 1, top + 1, WOOD_HIGH);
    for (int y = SHELF_Y - 12; y > top; y -= 14) R(x0 + 1, y, x1 - 1, y, darker(BACK_WOOD, 0.14f));
    for (int k = 0; k <= h->count; k++) R(h->wall[k] + 3, top, h->wall[k] + 5, SHELF_Y - 1, darker(BACK_WOOD, 0.22f));

    int first = n * PER_HOLDER;
    for (int k = 0; k < h->count; k++) {
        int i = first + k;
        if (i == lit) { /* warm light around it, in flat rings */
            int g = entering ? 6 : 4, ct = SHELF_Y - 1 - carts[i].w * 3;
            for (int ring = 0; ring < 2; ring++) {
                int r = ring ? g : g + 3;
                fill_round_rect((carts[i].x - r) * 2 - cam, (ct - 12 - r) * 2, (carts[i].w + 2 * r) * 2,
                                (SHELF_Y - ct + 12 + r) * 2, 10, ring ? 0xFFDE82 : 0xFFECAA);
            }
        }
        draw_cart(lv, i);
    }

    B(x0, SHELF_Y, x1, GROUND_Y / 2 - 1, WOOD_C);
    R(x0 + 1, SHELF_Y + 1, x1 - 1, SHELF_Y + 1, WOOD_HIGH);
    for (int k = 0; k <= h->count; k++) {
        int g = h->wall[k];
        B(g - 3, top, g + 3, SHELF_Y, WOOD_C);
        R(g - 2, top + 1, g + 2, top + 1, WOOD_HIGH);
        R(g - 2, top + 2, g - 2, SHELF_Y - 1, WOOD_HIGH);
        R(g + 2, top + 2, g + 2, SHELF_Y - 1, WOOD_LOW);
    }
}

/* ---- the pictures ------------------------------------------------------- */

/* The props (from P_BAG) are in the order a longer hub adds them. */
enum {
    P_SKY, P_NEAR, P_WINDOW1, P_POSTER, P_WINDOW2,
    P_CRT, P_CAN, P_CHEST, P_CHEST_OPEN, P_PILE, P_NOTE,
    P_BAG, P_HOMEWORK, P_MITT, P_CASSETTE, P_DINO, P_CARS, P_COMICS, P_GLOBE, P_LAMP, P_BOOKS, P_CLOCK,
    P_COUNT
};

static const char *const FILES[P_COUNT] = {
    "sky", "near", "window_plant", "poster_space", "window",
    "crt", "can", "chest", "chest_open", "pile", "consoles",
    "bag", "homework", "mitt", "cassette", "dino", "cars", "comics", "globe", "lamp", "books", "clock",
};
static Image *pic[P_COUNT];

static void load(void)
{
    static bool tried = false;
    if (tried) return;
    tried = true;
    for (int i = 0; i < P_COUNT; i++) {
        char path[64];
        snprintf(path, sizeof path, "desk/%s.png", FILES[i]);
        pic[i] = image_load(path);
    }
}

static void put(int i, int x, int y)
{
    if (pic[i] && x < SCREEN_W && x + image_w(pic[i]) > 0) draw_image(pic[i], x, y);
}

/* How fast a layer scrolls, compared with the desk. "slow" is what a long hub
 * gets. A short hub speeds up, up to "fast", so that "need" pixels of the
 * layer still pass by. */
static float layer_speed(const Level *lv, int need, float slow, float fast)
{
    float travel = (float)(lv->width - SCREEN_W);
    float speed = travel > 0 ? (float)(need - SCREEN_W) / travel : fast;
    return speed < slow ? slow : speed > fast ? fast : speed;
}

/* Width of the part of a layer that will be seen from one end of the hub to the other. */
static int layer_span(const Level *lv, float speed)
{
    return SCREEN_W + (lv->width > SCREEN_W ? (int)((lv->width - SCREEN_W) * speed) : 0);
}

#define WALL 0xFFEED0
#define GLASS_X 26 /* the glass inside a window picture */
#define GLASS_Y 48
#define GLASS_W 272
#define GLASS_H 256

bool desk_background(const Level *lv)
{
    load();
    if (!pic[P_SKY] || !pic[P_NEAR] || !pic[P_WINDOW1] || !pic[P_WINDOW2]) return false;
    float c = lv->player.camera;
    put(P_SKY, -(int)(c * 0.01f), 0);
    put(P_NEAR, -(int)(c * 0.03f), 0);

    /* the wall: one window at the start of the hub and one at the end */
    float speed = layer_speed(lv, 1100, 0.06f, 0.12f);
    int off = -(int)(c * speed) & ~1;
    int ww = image_w(pic[P_WINDOW1]);
    int x1 = 214, x2 = layer_span(lv, speed) - ww - 30;
    if (x2 < x1 + ww + 200) x2 = x1 + ww + 200;
    int g1 = off + x1 + GLASS_X, g2 = off + x2 + GLASS_X;
    /* plain wall everywhere except behind the glass */
    draw_rect(0, 0, SCREEN_W, GLASS_Y, WALL);
    draw_rect(0, GLASS_Y, g1, GLASS_H, WALL);
    draw_rect(g1 + GLASS_W, GLASS_Y, g2 - g1 - GLASS_W, GLASS_H, WALL);
    draw_rect(g2 + GLASS_W, GLASS_Y, SCREEN_W, GLASS_H, WALL);
    draw_rect(0, GLASS_Y + GLASS_H, SCREEN_W, SCREEN_H - GLASS_Y - GLASS_H, WALL);
    put(P_WINDOW1, off + x1, 34);
    put(P_WINDOW2, off + x2, 34);
    if (pic[P_POSTER]) put(P_POSTER, off + (x1 + ww + x2 - image_w(pic[P_POSTER])) / 2, 88);

    /* The things further back on the desk. The first four are placed as in the
     * signed-off picture; a longer hub adds more to their right. */
    static const int placed[] = {140, 464, 356, 600};
    int at = -(int)(c * 0.13f) & ~1, room = layer_span(lv, 0.13f) - 190, x = 0;
    for (int i = P_BAG; i < P_COUNT; i++) {
        if (!pic[i]) continue;
        int k = i - P_BAG;
        if (k < 4) {
            x = placed[k] > x ? placed[k] : x;
            put(i, at + placed[k], GROUND_Y - image_h(pic[i]) + 2);
            if (placed[k] + image_w(pic[i]) > x) x = placed[k] + image_w(pic[i]);
            continue;
        }
        if (k == 4) x += 60;
        if (x + image_w(pic[i]) > room) break;
        put(i, at + x, GROUND_Y - image_h(pic[i]) + 2);
        x += image_w(pic[i]) + 20;
    }
    return true;
}

void desk_top(const Level *lv, int x0, int x1)
{
    int end = lv->edge + 16 - (int)lv->player.camera;
    if (end < x1) x1 = end;
    if (x1 <= x0) return;
    draw_rect(x0, GROUND_Y, x1 - x0, SCREEN_H - GROUND_Y, 0xCE8C5A);
    draw_rect(x0, GROUND_Y, x1 - x0, 20, 0xF6BE7C);
    draw_rect(x0, GROUND_Y, x1 - x0, 2, OUTLINE);
    draw_rect(x0, GROUND_Y + 20, x1 - x0, 2, 0x965E44);
    if (x1 == end) draw_rect(end - 4, GROUND_Y, 4, SCREEN_H - GROUND_Y, OUTLINE);
}

/* ---- what's written on the CRT's note ----------------------------------- */

#define NOTE_X 51 /* the sheet's top left corner, half-size */
#define NOTE_Y 21
#define PENCIL 0x464060
#define NOTE_RED 0xE04640

/* The sheet is turned 1.5 degrees: the writing stays straight and steps up with it. */
static int up(int dx) { return (int)lroundf(dx * 0.0262f); }

static void draw_note(const Sign *s)
{
    int x0 = NOTE_X, y0 = NOTE_Y;
    int y = y0 + 6 - up(30);
    int ex = write(x0 + 13, y, "CHORES", PENCIL);
    R(x0 + 12, y + 3, ex, y + 4, NOTE_RED);
    int gx = x0 + 72, gy = y0 + 4 - up(86);
    write(gx, gy, "GOALS", NOTE_RED);
    R(gx, gy + 8, gx + 28, gy + 8, NOTE_RED);
    for (int i = 0; s && i < s->stat_count; i++) {
        int cx = x0 + 14 + (i % 2) * 50;
        int cy = y0 + 22 + (i / 2) * 12 - up(cx + 20 - x0);
        int w = icon_draw((IconId)s->stats[i].icon, cx * 2 - cam, cy * 2, 2) / 2;
        int tx = write(cx + w + 3, cy - 3, s->stats[i].text, PENCIL);
        if (s->stats[i].extra[0]) write(tx + 2, cy - 3, s->stats[i].extra, 0x968CAA);
    }
    if (s && s->most[0]) {
        int cy = y0 + 47 - up(40);
        int w = icon_draw(ICON_TROPHY, (x0 + 14) * 2 - cam, cy * 2, 2) / 2;
        char name[18];
        if (strlen(s->most) > 15) snprintf(name, sizeof name, "%.13s..", s->most);
        else snprintf(name, sizeof name, "%s", s->most);
        write(x0 + 14 + w + 3, cy - 3, name, PENCIL);
    }
    int tx = x0 + 58, ty = y0 - up(58);
    R(tx - 10, ty - 3, tx + 10, ty + 4, 0xFAECAA);
    R(tx - 10, ty - 3, tx - 10, ty + 4, 0xD2C482);
    R(tx + 10, ty - 3, tx + 10, ty + 4, 0xD2C482);
}

/* Gold sparkles around the power button, one at a time. */
static void twinkle(void)
{
    static const int sparks[4][3] = {{-15, -12, 0}, {14, -14, 5}, {17, 9, 10}, {-13, 13, 14}};
    static const int sizes[6] = {1, 2, 3, 3, 2, 1};
    int frame = (int)(platform_time() * 10) % 20;
    for (int i = 0; i < 4; i++) {
        int age = (frame - sparks[i][2] + 20) % 20;
        if (age >= 6) continue;
        int s = sizes[age], x = DESK_BUTTON_X / 2 + sparks[i][0], y = DESK_BUTTON_Y / 2 + sparks[i][1];
        R(x - s, y, x + s, y, 0xF0AA28);
        R(x, y - s, x, y + s, 0xF0AA28);
        if (s >= 2) R(x, y, x, y, 0xFFFFFF);
    }
}

void desk_things(const Level *lv)
{
    load();
    cam = (int)lv->player.camera & ~1;
    const Player *p = &lv->player;
    const Spot *at = lv->focus >= 0 ? &lv->spots[lv->focus] : NULL;
    bool entering = lv->exit_t >= 0;

    put(P_CRT, -134 - cam, 24);
    if (cam < 400) {
        draw_note(lv->sign_count ? &lv->signs[0] : NULL);
        twinkle();
    }
    if (at && at->kind == SPOT_SEARCH && lv->card_spot < 0)
        plate("Search", FONT_SMALL, DESK_BUTTON_X - cam, DESK_BUTTON_Y - 46, true);

    /* the can gives a little when you land on it */
    static bool was_on = false;
    static double landed;
    bool on = p->on_ground && fabsf(p->y - DESK_CAN_TOP) < 1 && fabsf(p->x - DESK_CAN_X) < 40;
    if (on && !was_on) landed = platform_time();
    was_on = on;
    put(P_CAN, 260 - cam, 250 + (on && platform_time() - landed < 0.12 ? 4 : 0));

    bool open = at && at->kind == SPOT_DOOR && at->console < 0;
    put(open ? P_CHEST_OPEN : P_CHEST, 402 - cam, open ? 272 : 304);
    put(P_PILE, 580 - cam, 204);
    put(P_NOTE, 1324 - cam, 312);

    int lit = at && at->kind == SPOT_DOOR && at->console >= 0 ? at->console : -1;
    for (int n = 0; n < holder_count; n++) draw_holder(lv, n, lit, entering);
}
