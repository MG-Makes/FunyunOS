/* The overworld's desk. The big things (CRT, can, chest, pile, note) and the
 * room behind are pictures, made by design/theme/export_game.py into
 * web/desk/. The cartridge holders are drawn here, one cartridge per console,
 * after design/theme/cart.py. */
#include "desk.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include <math.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "font.h"
#include "style.h"
#include "tuning.h"

const int DESK_STAND_X[DESK_STANDS] = {DESK_PILE_X + 120, DESK_PILE_X + 214, DESK_PILE_X + 306, DESK_PILE_X + 424,
                                       DESK_PILE_X + 570};
const int DESK_STAND_Y[DESK_STANDS] = {GROUND_Y - 48, GROUND_Y - 80, GROUND_Y - 112, GROUND_Y - 144,
                                       GROUND_Y - 176};
const int DESK_STAND_HALF[DESK_STANDS] = {44, 36, 38, 60, 36};

Color desk_stand_color(int x)
{
    /* the truck's deck, the cube, the jar's lid, the top book, the robot's head */
    static const Color top[DESK_STANDS] = {0xC48C60, 0xDCA86A, 0xC4C4D2, 0x8B414B, 0x96C4D6};
    for (int i = 0; i < DESK_STANDS; i++)
        if (x == DESK_STAND_X[i]) return top[i];
    return 0xF6BE7C; /* the desk */
}

/* ---- the cartridge holders ----------------------------------------------
 * In half-size pixels, like the art scripts: double them for the screen. */
#define MAX_CARTS 128
#define PER_HOLDER 6
#define FIRST_CART 950
#define CART_GAP 28   /* between cartridges, with a divider in the middle */
#define HOLDER_GAP 24 /* between holders */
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
static const int WANT[] = {24, 36, 26, 30, 38, 28}; /* widths they'd like to be */

static int icon_side(int w) { return w - 8 < 16 ? w - 8 : 16; }

/* The size the console's head is drawn at on a cartridge w wide, and how
 * much of the cartridge's height it takes, lying on its side. */
static float icon_scale(const char *id, int w)
{
    int h = console_icon_h(id);
    float scale = h > 0 ? (float)(icon_side(w) * 2) / h : 0.8f;
    return scale > 1 ? 1 : scale;
}
static int icon_length(const char *id, int w) { return ((int)(console_icon_w(id) * icon_scale(id, w)) + 1) / 2; }

/* The narrowest cartridge, 3 times as tall as wide, that fits its texture,
 * icon and name. */
static int min_width(const char *id, const char *name)
{
    int w = 12;
    while (w < 80 && w * 3 < 10 + 8 + 6 + icon_length(id, w) + 6 + font_width(name) + 6) w++;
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
        h->wall[0] = x - CART_GAP / 2;
        int tallest = 0;
        for (int k = 0; k < h->count; k++) {
            int w = min_width(lib->consoles[i + k].id, lib->consoles[i + k].label), want = WANT[(i + k) % 6];
            if (want > w) w = want;
            carts[i + k] = (Cart){x, w};
            x += w + CART_GAP;
            h->wall[k + 1] = x - CART_GAP / 2;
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

static void draw_cart(const Level *lv, int i, Cart at)
{
    const Console *con = &lv->lib->consoles[i];
    Look look = LOOKS[(i + i / LOOK_COUNT) % LOOK_COUNT];
    int w = at.w, x0 = at.x, x1 = x0 + w;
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

    int name = font_width(con->label);
    int icon_y1 = bot - 6 - name - 6, icon_y0 = icon_y1 - icon_length(con->id, w);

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
    float scale = icon_scale(con->id, w);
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
static void draw_holder(const Level *lv, const Holder *h, const Cart *at, int first, int lit, bool entering)
{
    int x0 = h->wall[0] - 4, x1 = h->wall[h->count] + 4, top = SHELF_Y - h->wall_h;
    if (x1 * 2 - cam < -20 || x0 * 2 - cam > SCREEN_W + 20) return;

    B(x0, top, x1, SHELF_Y, BACK_WOOD);
    R(x0 + 1, top + 1, x1 - 1, top + 1, WOOD_HIGH);
    for (int y = SHELF_Y - 12; y > top; y -= 14) R(x0 + 1, y, x1 - 1, y, darker(BACK_WOOD, 0.14f));
    for (int k = 0; k <= h->count; k++) R(h->wall[k] + 3, top, h->wall[k] + 5, SHELF_Y - 1, darker(BACK_WOOD, 0.22f));

    for (int k = 0; k < h->count; k++) {
        int i = first + k;
        if (i == lit) { /* warm light around it, in flat rings */
            int g = entering ? 6 : 4, ct = SHELF_Y - 1 - at[k].w * 3;
            for (int ring = 0; ring < 2; ring++) {
                int r = ring ? g : g + 3;
                fill_round_rect((at[k].x - r) * 2 - cam, (ct - 12 - r) * 2, (at[k].w + 2 * r) * 2,
                                (SHELF_Y - ct + 12 + r) * 2, 10, ring ? 0xFFDE82 : 0xFFECAA);
            }
        }
        draw_cart(lv, i, at[k]);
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

static char owner[16]; /* from name.txt, see load_name */

/* Your name on the backpack: just the letters, in the star patch's off-white,
 * centred on the blank panel. */
static void draw_name_tag(int cx, int cy)
{
    /* capitals, drawn straight from the font bitmaps with each pixel doubled
     * sideways (double weight), no outline; each font pixel is 2x2 */
    char up[16];
    size_t n = strlen(owner);
    for (size_t i = 0; i <= n; i++) up[i] = (char)toupper((unsigned char)owner[i]);
    /* twice as tall as wide-dot letters; 1.5 wide while the name is short */
    const int S = strlen(up) <= NAME_TYPED_MAX ? 3 : 2, H = 4;
    int w = 0;
    for (const char *q = up; *q; q++) w += (font_glyph((unsigned char)*q)->w + 2) * S;
    w -= S; /* no gap after the last letter */
    int x = (cx - w / 2) & ~1, y = (cy - 7 * H / 2) & ~1;
    for (const char *q = up; *q; q++) {
        const Glyph *g = font_glyph((unsigned char)*q);
        for (int r = 0; r < 7; r++)
            for (int c = 0; c < g->w; c++)
                if (g->rows[r] & (1u << c)) draw_rect(x + c * S, y + r * H, 2 * S, H, 0xFDF6E5);
        x += (g->w + 2) * S;
    }
}

/* The props (from P_BAG) are in the order a longer hub adds them. */
enum {
    P_SKY, P_NEAR, P_WINDOW1, P_POSTER, P_WINDOW2,
    P_CRT, P_CAN, P_CHEST, P_CHEST_OPEN, P_PILE, P_NOTE, P_FAVES, P_RECENTS,
    P_SEARCH,
    P_BAG, P_HOMEWORK, P_MITT, P_CASSETTE, P_DINO, P_CARS, P_COMICS, P_GLOBE, P_LAMP, P_BOOKS, P_CLOCK,
    P_COUNT
};

static const char *const FILES[P_COUNT] = {
    "sky", "near", "window_plant", "poster_space", "window",
    "crt", "can", "chest", "chest_open", "pile", "consoles", "faves", "recents",
    "search",
    "bag", "homework", "mitt", "cassette", "dino", "cars", "comics", "globe", "lamp", "books", "clock",
};
static Image *pic[P_COUNT];

/* Your name, from App/FunyunOS/name.txt (first line, up to 15 characters). It
 * goes on a label on the backpack. No file, an empty one or YOURNAME (the template in
 * device/): no name. */
#define NAME_FILE SDCARD "/App/FunyunOS/name.txt"

/* Cuts spaces off both ends. The file as it ships says YOURNAME: that means
 * no name yet. */
static void tidy_name(void)
{
    for (char *c = owner; *c; c++) if ((unsigned char)*c < 32) *c = ' ';
    size_t lead = strspn(owner, " ");
    memmove(owner, owner + lead, strlen(owner + lead) + 1);
    for (size_t n = strlen(owner); n > 0 && owner[n - 1] == ' '; n--) owner[n - 1] = 0;
    char up[16] = "";
    for (size_t i = 0; owner[i]; i++) up[i] = (char)toupper((unsigned char)owner[i]);
    if (!strcmp(up, "YOURNAME")) owner[0] = 0;
}

/* From name.txt. In the browser a name typed in the game is kept in local
 * storage and wins over the file on the fake card. */
static void load_name(void)
{
#ifdef __EMSCRIPTEN__
    const char *v = emscripten_run_script_string(
        "(function(){try{var n=localStorage.getItem('funyunos_name');return n===null?'\\n':n}catch(e){return '\\n'}})()");
    if (v && v[0] != '\n') {
        snprintf(owner, sizeof owner, "%s", v);
        tidy_name();
        return;
    }
#endif
    FILE *f = fopen(NAME_FILE, "r");
    if (!f) return;
    if (fgets(owner, sizeof owner, f)) tidy_name();
    fclose(f);
}

static void load(void)
{
    static bool tried = false;
    if (tried) return;
    tried = true;
    load_name();
    for (int i = 0; i < P_COUNT; i++) {
        char path[64];
        snprintf(path, sizeof path, "desk/%s.png", FILES[i]);
        pic[i] = image_load(path);
    }
}

const char *desk_name(void) { load(); return owner; }

void desk_set_name(const char *name)
{
    load();
    snprintf(owner, sizeof owner, "%s", name);
    tidy_name();
#ifdef __EMSCRIPTEN__
    char safe[2 * sizeof owner], js[128];
    size_t n = 0;
    for (const char *c = owner; *c; c++) {
        if (*c == '\'' || *c == '\\') safe[n++] = '\\';
        safe[n++] = *c;
    }
    safe[n] = 0;
    snprintf(js, sizeof js, "try{localStorage.setItem('funyunos_name','%s')}catch(e){}", safe);
    emscripten_run_script(js);
#else
    FILE *f = fopen(NAME_FILE, "w");
    if (!f) return;
    fprintf(f, "%s\n", owner);
    fclose(f);
#endif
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
     * signed-off picture; a longer hub adds more to their right. Anything that
     * would stick out past the end of a short desk is left out. */
    static const int placed[] = {140, 464, 356, 600};
#define CASSETTE_CLEAR 760
    int at = -(int)(c * 0.13f) & ~1, room = layer_span(lv, 0.13f) - 190, x = 0;
    for (int i = P_BAG; i < P_COUNT; i++) {
        if (!pic[i]) continue;
        int k = i - P_BAG;
        if (k < 4) {
            int left = placed[k];
            if (left + image_w(pic[i]) > room) continue;
            /* the cassette player moves clear of the mitt where the desk has room */
            if (i == P_CASSETTE) left = room - image_w(pic[i]) < CASSETTE_CLEAR ? room - image_w(pic[i]) : CASSETTE_CLEAR;
            put(i, at + left, GROUND_Y - image_h(pic[i]) + 2);
            if (i == P_BAG && owner[0]) draw_name_tag(at + left + 142, GROUND_Y - image_h(pic[i]) + 2 + 154);
            if (left + image_w(pic[i]) > x) x = left + image_w(pic[i]);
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
#define NOTE_EDGE 0x4A3048 /* the art's outline colour */
#define NOTE_H 57

/* The sheet is turned 1.5 degrees: the writing stays straight and steps up with it. */
static int up(int dx) { return (int)lroundf(dx * 0.0262f); }

/* How far write() moves for a string. */
static int written(const char *s) { return *s ? font_width(s) + 1 : 0; }

/* The lined sheet, column by column so it leans with up(). */
static void note_paper(int x0, int y0, int w)
{
    for (int x = x0; x <= x0 + w; x++) {
        int top = y0 - up(x - x0), bottom = top + NOTE_H;
        if (x == x0 || x == x0 + w) { R(x, top, x, bottom, NOTE_EDGE); continue; }
        R(x, top, x, bottom, 0xFFFAE8);
        R(x, bottom - 1, x, bottom - 1, 0xEDE8D6);
        for (int k = 0; k < 4 && x > x0 + 1 && x < x0 + w - 1; k++)
            R(x, top + 15 + k * 12, x, top + 15 + k * 12, 0xBED6EC);
        if (x == x0 + 10) R(x, top + 1, x, bottom - 1, 0xF4AAAA); /* margin */
        R(x, top, x, top, NOTE_EDGE);
        R(x, bottom, x, bottom, NOTE_EDGE);
    }
}

/* One stat: icon, gap, number, and the smaller note after it. */
static int stat_width(const Sign *s, int i)
{
    int w = icon_width((IconId)s->stats[i].icon, 2) / 2 + 3 + written(s->stats[i].text);
    if (s->stats[i].extra[0]) w += 2 + written(s->stats[i].extra);
    return w;
}

static void draw_note(const Sign *s)
{
    load();
    int x0 = NOTE_X, y0 = NOTE_Y;
    int y = y0 + 6 - up(30);
    char mine[24] = "";
    if (owner[0]) {
        snprintf(mine, sizeof mine, "%s'S ", owner);
        for (char *c = mine; *c; c++) *c = (char)toupper((unsigned char)*c);
    }
    char name[18] = "";
    if (s && s->most[0]) {
        if (strlen(s->most) > 15) snprintf(name, sizeof name, "%.13s..", s->most);
        else snprintf(name, sizeof name, "%s", s->most);
    }

    /* the sheet is as wide as the widest thing on it */
    int left = 0, right = 0; /* the two columns of stats */
    for (int i = 0; s && i < s->stat_count; i++) {
        int *col = i % 2 ? &right : &left;
        if (stat_width(s, i) > *col) *col = stat_width(s, i);
    }
    int col2 = 14 + left + 6;
    int end = 13 + written(mine) + written("CHORES") + 6 + written("GAMES");
    if (right && col2 + right > end) end = col2 + right;
    if (14 + left > end) end = 14 + left;
    if (name[0] && 14 + icon_width(ICON_TROPHY, 2) / 2 + 3 + written(name) > end)
        end = 14 + icon_width(ICON_TROPHY, 2) / 2 + 3 + written(name);
    int w = end + 4;
    note_paper(x0, y0, w);

    /* "<NAME>'S CHORES": only CHORES is crossed out. GAMES follows it in red. */
    int cx0 = write(x0 + 13, y, mine, PENCIL);
    int ex = write(cx0, y, "CHORES", PENCIL);
    R(cx0 - 1, y + 3, ex, y + 4, NOTE_RED);
    int gx = ex + 6, gy = y0 + 4 - up(gx - x0 + 14);
    write(gx, gy, "GAMES", NOTE_RED);
    R(gx, gy + 8, gx + 28, gy + 8, NOTE_RED);
    for (int i = 0; s && i < s->stat_count; i++) {
        int cx = x0 + (i % 2 ? col2 : 14);
        int cy = y0 + 22 + (i / 2) * 12 - up(cx + 20 - x0);
        int iw = icon_draw((IconId)s->stats[i].icon, cx * 2 - cam, cy * 2, 2) / 2;
        int tx = write(cx + iw + 3, cy - 3, s->stats[i].text, PENCIL);
        if (s->stats[i].extra[0]) write(tx + 2, cy - 3, s->stats[i].extra, 0x968CAA);
    }
    if (name[0]) {
        int cy = y0 + 47 - up(40);
        int iw = icon_draw(ICON_TROPHY, (x0 + 14) * 2 - cam, cy * 2, 2) / 2;
        write(x0 + 14 + iw + 3, cy - 3, name, PENCIL);
    }
    /* taped in the middle, or left of GAMES where that would cover it */
    int mid = w / 2 < gx - x0 - 13 ? w / 2 : gx - x0 - 13;
    int tx = x0 + mid, ty = y0 - up(mid);
    R(tx - 10, ty - 3, tx + 10, ty + 4, 0xFAECAA);
    R(tx - 10, ty - 3, tx - 10, ty + 4, 0xD2C482);
    R(tx + 10, ty - 3, tx + 10, ty + 4, 0xD2C482);
}

/* Gold sparkles, one at a time: x and y from the middle, and when. */
static const int BUTTON_SPARKS[4][3] = {{-15, -12, 0}, {14, -14, 5}, {17, 9, 10}, {-13, 13, 14}};
static const int CHEST_SPARKS[4][3] = {{-45, -21, 2}, {36, -33, 7}, {50, 9, 12}, {-18, -39, 17}};

/* (cx, cy): the middle of the thing that sparkles, half-size. */
static void twinkle(int cx, int cy, const int sparks[4][3])
{
    static const int sizes[6] = {1, 2, 3, 3, 2, 1};
    int frame = (int)(platform_time() * 10) % 20;
    for (int i = 0; i < 4; i++) {
        int age = (frame - sparks[i][2] + 20) % 20;
        if (age >= 6) continue;
        int s = sizes[age], x = cx + sparks[i][0], y = cy + sparks[i][1];
        R(x - s, y, x + s, y, 0xF0AA28);
        R(x, y - s, x, y + s, 0xF0AA28);
        if (s >= 2) R(x, y, x, y, 0xFFFFFF);
    }
}

/* The chest, standing on the desk with its middle at x, with its note. All
 * the pictures end at the ground, so the top follows from their height. */
#define CHEST_HALF_W 88
static void put_chest(int x, bool open)
{
    const Image *im = pic[open ? P_CHEST_OPEN : P_CHEST];
    if (im) draw_image(im, x - image_w(im) / 2 - cam, GROUND_Y + 2 - image_h(im));
    /* a note between the iron corners, over the left edge of the lock. The
     * picture starts 10 px above the paper (the tape), see export_game.py. */
    put(P_FAVES, x - CHEST_HALF_W + 6 - cam, 326);
}

/* Plain outlined text over a button, like "Random" over the die. */
static void button_label(const char *s, int cx)
{
    Text *t = text_render(s, FONT_SMALL, CREAM);
    if (t) draw_text(t, cx - text_w(t) / 2, DESK_BUTTON_Y - 48);
    text_free(t);
}

/* ---- the battery in the toy robot's chest ------------------------------- */

#define ROBOT_X (DESK_PILE_X + 528) /* its place in the pile picture, see export_game.py */
#define BATTERY_CHARGING 500

static int test_battery = -1; /* browser tests only */
void desk_test_battery(int percent) { test_battery = percent; }

/* 0-100, BATTERY_CHARGING while plugged in, or -1 if not known. Onion's batmon
 * keeps it in /tmp/percBat. The browser has no battery: full, or the test's. */
static int battery(void)
{
#ifdef __EMSCRIPTEN__
    return test_battery < 0 ? 100 : test_battery;
#else
    static int value = -1;
    static double read_at = -10;
    if (platform_time() - read_at < 5) return value;
    read_at = platform_time();
    FILE *f = fopen("/tmp/percBat", "r");
    value = -1;
    if (f) {
        if (fscanf(f, "%d", &value) != 1) value = -1;
        fclose(f);
    }
    return value;
#endif
}

/* Five cells, a fifth each. At the last one it turns red and the antenna glows. */
static void draw_battery(void)
{
    int percent = battery(), x = ROBOT_X - cam;
    if (percent < 0 || x > SCREEN_W || x + 100 < 0) return;
    if (percent == BATTERY_CHARGING) { /* the level isn't known then: a bolt */
        static const int BOLT[7][2] = {{5, 4}, {4, 4}, {3, 4}, {2, 6}, {4, 4}, {3, 4}, {2, 4}}; /* x, width */
        for (int r = 0; r < 7; r++)
            draw_rect(x + 32 + BOLT[r][0] * 2, GROUND_Y - 88 + r * 6, BOLT[r][1] * 2, 6, 0xFFD640);
        return;
    }
    int cells = percent > 80 ? 5 : percent > 60 ? 4 : percent > 40 ? 3 : percent > 20 ? 2 : 1;
    for (int k = 0; k < cells; k++)
        draw_rect(x + 32, GROUND_Y - 60 - k * 8, 22, 6, cells == 1 ? 0xE1463C : 0x60C85A);
    if (cells > 1) return;
    /* the bulb on its antenna lights up and pulses */
    float pulse = 0.5f + 0.5f * sinf((float)platform_time() * 4.0f);
    int cx = x + 90, cy = GROUND_Y - 194;
    draw_blend_begin();
    draw_blend_layer(50 + (int)(70 * pulse));
    fill_ellipse(cx, cy, 18, 18, 0xFF5A46);
    draw_blend_layer(90 + (int)(90 * pulse));
    fill_ellipse(cx, cy, 12, 12, 0xFF5A46);
    draw_blend_end();
    fill_ellipse(cx, cy, 6, 6, 0xFF3C28);
    fill_ellipse(cx - 2, cy - 2, 2, 2, 0xFFD2C8);
}

void desk_things(const Level *lv)
{
    load();
    cam = (int)lv->player.camera & ~1;
    const Spot *at = lv->focus >= 0 ? &lv->spots[lv->focus] : NULL;
    bool entering = lv->exit_t >= 0;

    put(P_CRT, -134 - cam, 24);
    if (cam < 480) {
        draw_note(lv->sign_count ? &lv->signs[0] : NULL);
        twinkle(DESK_BUTTON_X / 2, DESK_BUTTON_Y / 2, BUTTON_SPARKS);
    }
    /* the name button twinkles until you've set a name */
    if (cam < 480 && !owner[0]) twinkle(DESK_NAME_X / 2, DESK_BUTTON_Y / 2, BUTTON_SPARKS);
    if (at && at->kind == SPOT_SEARCH && lv->card_spot < 0)
        button_label("Search", DESK_BUTTON_X - cam);
    if (at && at->kind == SPOT_NAME && lv->card_spot < 0)
        button_label("Profile", DESK_NAME_X - cam);

    put(P_CAN, DESK_CAN_X - 40 - cam, 250);

    bool open = at && at->kind == SPOT_DOOR && at->console < 0;
    put_chest(DESK_CHEST_X, open);
    if (!open) twinkle(DESK_CHEST_X / 2, 164, CHEST_SPARKS);
    put(P_PILE, DESK_PILE_X - cam, 204);
    draw_battery();
    put(P_RECENTS, DESK_PILE_X + 134 - cam, 364); /* taped half way down the cube's left side, mostly on the cube, its left end over the back of the truck */
    put(P_NOTE, DESK_NOTE_X - cam, 312);

    int lit = at && at->kind == SPOT_DOOR && at->console >= 0 ? at->console : -1;
    for (int n = 0; n < holder_count; n++)
        draw_holder(lv, &holders[n], &carts[n * PER_HOLDER], n * PER_HOLDER, lit, entering);
}

int desk_extras(DeskPlatform *out, int max)
{
    /* the books under the monitor, the alphabet blocks behind the robot (B,
     * then C and A under it), and the note's two blocks */
    static const DeskPlatform fixed[] = {
        {30, 268, GROUND_Y - 60},
        {DESK_PILE_X + 646, DESK_PILE_X + 704, GROUND_Y - 108}, /* B */
        {DESK_PILE_X + 616, DESK_PILE_X + 736, GROUND_Y - 56},  /* C and A */
        {DESK_NOTE_X, DESK_NOTE_X + 90, GROUND_Y - 80},
        {DESK_NOTE_X + 90, DESK_NOTE_X + 208, GROUND_Y - 92},
    };
    int n = 0;
    for (size_t i = 0; i < sizeof fixed / sizeof fixed[0] && n < max; i++) out[n++] = fixed[i];
    return n;
}

/* ---- the console worlds ------------------------------------------------- */

void desk_way_back(const Level *lv, int x, int console, bool lit, bool entering)
{
    load();
    cam = (int)lv->player.camera & ~1;
    if (console < 0) { /* the chest */
        put_chest(x, lit);
        return;
    }
    int cx, half, top;
    desk_cart(console, &cx, &half, &top);
    Cart c = {(x - half) / 2, half};
    Holder h = {{c.x - CART_GAP / 2, c.x + c.w + CART_GAP / 2}, 1, c.w * 3 * 6 / 10};
    draw_holder(lv, &h, &c, console, lit ? console : -1, entering);
}

void desk_search_button(int sx, int sy)
{
    load();
    cam = 0;
    int x = sx & ~1, y = sy & ~1;
    if (pic[P_SEARCH]) draw_image(pic[P_SEARCH], x - image_w(pic[P_SEARCH]) / 2, y - image_h(pic[P_SEARCH]) / 2);
    twinkle(x / 2, y / 2, BUTTON_SPARKS);
}
