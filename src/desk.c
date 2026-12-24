/* The overworld's desk. The big things (CRT, can, chest, pile, note) and the
 * room behind are pictures in web/desk/. The cartridge holders are drawn here, one cartridge per console,
 * after design/theme/cart.py.
 *
 * There are two rooms to choose from in Setup: RETRO, a kid's in the 1990s,
 * and MODERN, a 30-year-old's in 2026 (web/desk2026/, made by design/theme/room2026.py).
 * The same things stand in the same places, so only their looks and a few
 * ledges differ. */
#include "desk.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include <math.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "font.h"
#include "music.h"
#include "scenery.h"
#include "style.h"
#include "tuning.h"
#include "update.h"

Room desk_room = ROOM_RETRO;
const char *const ROOM_NAMES[ROOMS] = {"RETRO", "MODERN"};

/* The colours the code draws with, in each room. */
typedef struct {
    Color wall, desk, front, line;               /* the wall, the desk's top, its front edge and the line between */
    Color wood, wood_high, wood_low, back_wood;  /* the cartridge holders */
    Color name;                                  /* your name on the bag */
    Color hands, pin;                            /* the clock on the wall */
} Colors;
static const Colors COLORS[ROOMS] = {
    {0xFFEED0, 0xF6BE7C, 0xCE8C5A, 0x965E44, 0xCE9660, 0xECB87C, 0xA87046, 0xB07C50, 0xFDF6E5, 0xAF7443, 0x87B2AF},
    {0xF6EADA, 0xBE825A, 0x86543C, 0x603A30, 0x9E6444, 0xC08A66, 0x7A4A38, 0x704640, 0x505C84, 0x34303C, 0xCC6242},
};
static const Colors *colors(void) { return &COLORS[desk_room]; }
static bool modern(void) { return desk_room == ROOM_MODERN; }

static const DeskStand STANDS[ROOMS][DESK_STANDS] = {
    { /* the truck's deck, the cube, the jar's lid, the top book, the robot's head */
        {DESK_PILE_X + 120, GROUND_Y - 48, 44, 0xC48C60},
        {DESK_PILE_X + 214, GROUND_Y - 80, 36, 0xDCA86A},
        {DESK_PILE_X + 306, GROUND_Y - 112, 38, 0xC4C4D2},
        {DESK_PILE_X + 424, GROUND_Y - 144, 60, 0xB2423A},
        {DESK_PILE_X + 570, GROUND_Y - 176, 36, 0x96C4D6},
    },
    { /* the pad of stickies, the timer's button, the jar's lid, the top book, the phone */
        {DESK_PILE_X + 98, GROUND_Y - 36, 52, 0xFFE87A},
        {DESK_PILE_X + 216, GROUND_Y - 80, 30, 0xE8B246},
        {DESK_PILE_X + 306, GROUND_Y - 112, 38, 0xE8B246},
        {DESK_PILE_X + 424, GROUND_Y - 144, 60, 0xF0D6A0},
        {DESK_PILE_X + 570, GROUND_Y - 174, 36, 0x484256},
    },
};
const DeskStand *desk_stands(void) { return STANDS[desk_room]; }

Color desk_color(void) { return colors()->desk; }

Color desk_stand_color(int x)
{
    for (int i = 0; i < DESK_STANDS; i++)
        if (x == STANDS[desk_room][i].x) return STANDS[desk_room][i].top;
    return desk_color();
}

/* ---- the cartridge holders ----------------------------------------------
 * In half-size pixels, like the art scripts: double them for the screen. */
#define MAX_CARTS 128
#define PER_HOLDER 6
#define FIRST_CART 1086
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
/* the same cartridges in the 2026 room: softer colours */
static const Color SOFT[] = {0x86AA70, 0xA8A8B8, 0x42425C, 0xD2624C, 0xEAD8AE, 0x5880BA, 0x8A74A8, 0xE0AC58};
#define LOOK_COUNT ((int)(sizeof LOOKS / sizeof LOOKS[0]))
static const int WANT[] = {24, 36, 26, 30, 38, 28}; /* widths they'd like to be */

static int icon_side(int w) { return w - 8 < 16 ? w - 8 : 16; }

/* The size the console's head is drawn at on a cartridge w wide, and how
 * much of the cartridge's height it takes, lying on its side. */
static float icon_scale(const char *id, int w)
{
    if (console_icon_drawn(id)) return 1;
    int h = console_icon_h(id);
    float scale = h > 0 ? (float)(icon_side(w) * 2) / h : 0.8f;
    return scale > 1 ? 1 : scale;
}
static int icon_length(const char *id, int w) { return console_icon_upright(id) ? console_icon_h(id) / 2 : ((int)(console_icon_w(id) * icon_scale(id, w)) + 1) / 2; }

/* The narrowest cartridge, 3 times as tall as wide, that fits its texture,
 * icon and name. */
static int min_width(const char *id, const char *name)
{
    int w = 12;
    int across = console_icon_drawn(id) ? (console_icon_upright(id) ? console_icon_w(id) : console_icon_h(id)) / 2 + 4 : 0;
    if (w < across) w = across;
    while (w < 80 && w * 3 < 10 + 8 + 6 + icon_length(id, w) + 6 + font_width(name) + 6) w++;
    return w;
}

/* "My GB Games": the note when there's one console. Its paper and the block
 * behind it are as wide as the name needs. */
#define ONE_PAPER 88 /* the paper's usual width, as on "My Consoles" */
static char one_text[96];
static int one_w = ONE_PAPER;

static void fit_one_note(const Library *lib)
{
    one_w = ONE_PAPER;
    one_text[0] = 0;
    if (lib->count != 1) return;
    char label[64];
    snprintf(label, sizeof label, "%s", lib->consoles[0].label);
    /* a label you made very long yourself is cut */
    for (size_t n = strlen(label); font_width(label) > 130 && n > 1; n--) snprintf(label + n - 2, 3, "..");
    snprintf(one_text, sizeof one_text, "My %s Games", label);
    int need = 11 + font_width(one_text) + 6;
    if (need > one_w) one_w = need;
}

int desk_note_extra(void) { return (one_w - ONE_PAPER) * 2; }

int desk_layout(const Library *lib)
{
    fit_one_note(lib);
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
    if (modern()) look.col = SOFT[(i + i / LOOK_COUNT) % LOOK_COUNT];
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
    bool turn = !console_icon_upright(con->id);
    if (turn) draw_turn_begin(mx, my);
    console_icon_draw(con->id, mx, my + (int)(h * scale) / 2, scale);
    if (turn) draw_turn_end();

    bool pale = ((look.col >> 16) & 0xFF) + ((look.col >> 8) & 0xFF) + (look.col & 0xFF) > 420;
    write_up(x0 + w / 2 - 3, bot - 6, con->label, pale ? 0x281E32 : 0xFFFAE8);
}

/* lit: the cartridge you're at or going into, or -1 */
static void draw_holder(const Level *lv, const Holder *h, const Cart *at, int first, int lit, bool entering)
{
    int x0 = h->wall[0] - 4, x1 = h->wall[h->count] + 4, top = SHELF_Y - h->wall_h;
    const Colors *c = colors();
    if (x1 * 2 - cam < -20 || x0 * 2 - cam > SCREEN_W + 20) return;

    B(x0, top, x1, SHELF_Y, c->back_wood);
    R(x0 + 1, top + 1, x1 - 1, top + 1, c->wood_high);
    for (int y = SHELF_Y - 12; y > top; y -= 14) R(x0 + 1, y, x1 - 1, y, darker(c->back_wood, 0.14f));
    for (int k = 0; k <= h->count; k++) R(h->wall[k] + 3, top, h->wall[k] + 5, SHELF_Y - 1, darker(c->back_wood, 0.22f));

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

    B(x0, SHELF_Y, x1, GROUND_Y / 2 - 1, c->wood);
    R(x0 + 1, SHELF_Y + 1, x1 - 1, SHELF_Y + 1, c->wood_high);
    for (int k = 0; k <= h->count; k++) {
        int g = h->wall[k];
        B(g - 3, top, g + 3, SHELF_Y, c->wood);
        R(g - 2, top + 1, g + 2, top + 1, c->wood_high);
        R(g - 2, top + 2, g - 2, SHELF_Y - 1, c->wood_high);
        R(g + 2, top + 2, g + 2, SHELF_Y - 1, c->wood_low);
    }
}

/* ---- the pictures ------------------------------------------------------- */

static char owner[16]; /* from name.txt, see load_name */

#define NAME_CX 150   /* the middle of the backpack's front, from its picture's left edge */
#define NAME_ROOM 160 /* the widest a name can be there: the front is 172 across */

/* S: from one dot of a letter to the next. dot: how wide each is drawn. */
static int name_width(const char *s, int S, int dot, int gap)
{
    int w = -gap;
    for (; *s; s++) w += (font_glyph((unsigned char)*s)->w - 1) * S + dot + gap;
    return w;
}

/* Block letters for the name: 10 rows, strokes 2 wide, open in the middle.
 * NAME_ROWS is how many half-pixels (2x2 blocks) tall each row is, 18 in all. */
static const char *BLOCK[36] = {
    /* 0 */ ".######.|########|##....##|##....##|##.##.##|##.##.##|##....##|##....##|########|.######.",
    /* 1 */ "..##..|.###..|####..|..##..|..##..|..##..|..##..|..##..|######|######",
    /* 2 */ "#######.|########|......##|......##|.#######|#######.|##......|##......|########|########",
    /* 3 */ "#######.|########|......##|......##|.######.|.######.|......##|......##|########|#######.",
    /* 4 */ "##....##|##....##|##....##|##....##|########|########|......##|......##|......##|......##",
    /* 5 */ "########|########|##......|##......|#######.|########|......##|......##|########|#######.",
    /* 6 */ ".######.|#######.|##......|##......|#######.|########|##....##|##....##|########|.######.",
    /* 7 */ "########|########|.....###|....###.|...###..|...##...|...##...|...##...|...##...|...##...",
    /* 8 */ ".######.|########|##....##|##....##|.######.|.######.|##....##|##....##|########|.######.",
    /* 9 */ ".######.|########|##....##|##....##|########|.#######|......##|......##|.#######|.######.",
    /* A */ ".######.|########|##....##|##....##|########|########|##....##|##....##|##....##|##....##",
    /* B */ "#######.|########|##....##|##....##|#######.|#######.|##....##|##....##|########|#######.",
    /* C */ ".######.|########|##....##|##......|##......|##......|##......|##....##|########|.######.",
    /* D */ "#######.|########|##....##|##....##|##....##|##....##|##....##|##....##|########|#######.",
    /* E */ "########|########|##......|##......|######..|######..|##......|##......|########|########",
    /* F */ "########|########|##......|##......|######..|######..|##......|##......|##......|##......",
    /* G */ ".######.|########|##......|##......|##..####|##..####|##....##|##....##|########|.######.",
    /* H */ "##....##|##....##|##....##|##....##|########|########|##....##|##....##|##....##|##....##",
    /* I */ "##|##|##|##|##|##|##|##|##|##",
    /* J */ "......##|......##|......##|......##|......##|......##|##....##|##....##|########|.######.",
    /* K */ "##....##|##...###|##..###.|##.###..|#####...|#####...|##.###..|##..###.|##...###|##....##",
    /* L */ "##......|##......|##......|##......|##......|##......|##......|##......|########|########",
    /* M */ "##......##|###....###|####..####|##########|##.####.##|##..##..##|##......##|##......##|##......##|##......##",
    /* N */ "##....##|###...##|####..##|####..##|##.##.##|##.##.##|##..####|##..####|##...###|##....##",
    /* O */ ".######.|########|##....##|##....##|##....##|##....##|##....##|##....##|########|.######.",
    /* P */ "#######.|########|##....##|##....##|########|#######.|##......|##......|##......|##......",
    /* Q */ ".######.|########|##....##|##....##|##....##|##....##|##.##.##|##..####|########|.####.##",
    /* R */ "#######.|########|##....##|##....##|########|#######.|##.###..|##..###.|##...###|##....##",
    /* S */ ".#######|########|##......|##......|#######.|.#######|......##|......##|########|#######.",
    /* T */ "########|########|...##...|...##...|...##...|...##...|...##...|...##...|...##...|...##...",
    /* U */ "##....##|##....##|##....##|##....##|##....##|##....##|##....##|##....##|########|.######.",
    /* V */ "##....##|##....##|##....##|##....##|##....##|##....##|###..###|.##..##.|.######.|...##...",
    /* W */ "##......##|##......##|##......##|##......##|##..##..##|##.####.##|##########|####..####|###....###|##......##",
    /* X */ "##....##|##....##|###..###|.######.|..####..|..####..|.######.|###..###|##....##|##....##",
    /* Y */ "##....##|##....##|###..###|.######.|..####..|...##...|...##...|...##...|...##...|...##...",
    /* Z */ "########|########|.....###|....###.|...###..|..###...|.###....|###.....|########|########",
};
static const unsigned char NAME_ROWS[10] = {1, 1, 3, 3, 1, 1, 3, 3, 1, 1};
#define NAME_H 36

static const char *block_glyph(char c)
{
    if (c >= '0' && c <= '9') return BLOCK[c - '0'];
    if (c >= 'A' && c <= 'Z') return BLOCK[c - 'A' + 10];
    return NULL;
}

/* Draws one character and gives its width. Anything without a block letter
 * (a dash, a dot) is the small font's, stretched to the same height. */
static int name_glyph(char ch, int x, int y, bool draw)
{
    static const unsigned char STRETCH[7] = {3, 2, 3, 2, 3, 2, 3};
    const char *b = block_glyph(ch);
    const Glyph *g = b ? NULL : font_glyph((unsigned char)ch);
    int w = b ? (int)strcspn(b, "|") : g->w, dot = b ? 2 : 4;
    for (int r = 0; draw && r < (b ? 10 : 7); r++) {
        int h = 2 * (b ? NAME_ROWS[r] : STRETCH[r]);
        for (int c = 0; c < w; c++) {
            int from = c;
            while (c < w && (b ? b[r * (w + 1) + c] == '#' : (g->rows[r] >> c) & 1)) c++;
            if (c > from) draw_rect(x + from * dot, y, (c - from) * dot, h, colors()->name);
        }
        y += h;
    }
    return w * dot;
}

/* Your name on the backpack: just the letters, in the star patch's off-white,
 * centred on the blank panel. Every name is the same size, so a short one
 * takes less room. */
static void draw_name_tag(const char *name, int cx, int cy)
{
    char up[16];
    snprintf(up, sizeof up, "%s", name);
    for (char *c = up; *c; c++) *c = (char)toupper((unsigned char)*c);
    for (int gap = 4; gap >= 2; gap -= 2) { /* the gaps close up if it's too wide */
        int w = -gap;
        for (const char *c = up; *c; c++) w += name_glyph(*c, 0, 0, false) + gap;
        if (w > NAME_ROOM) continue;
        int x = (cx - w / 2) & ~1, y = (cy - NAME_H / 2 - 2) & ~1;
        for (const char *c = up; *c; c++) x += name_glyph(*c, x, y, true) + gap;
        return;
    }
    /* Still too wide (a long name.txt, or five or more Ms and Ws): the small
     * font, thinner, with the end cut off if even that doesn't fit. */
    size_t len = strlen(up);
    int S = 2, dot = 2, gap = 2, w = name_width(up, S, dot, gap);
    while (w > NAME_ROOM && len > 1) {
        up[--len] = 0;
        w = name_width(up, S, dot, gap);
    }
    const int H = 4;
    int x = (cx - w / 2) & ~1, y = (cy - 7 * H / 2) & ~1;
    for (const char *q = up; *q; q++) {
        const Glyph *g = font_glyph((unsigned char)*q);
        for (int r = 0; r < 7; r++)
            for (int c = 0; c < g->w; c++)
                if (g->rows[r] & (1u << c)) draw_rect(x + c * S, y + r * H, dot, H, colors()->name);
        x += (g->w - 1) * S + dot + gap;
    }
}

/* The alarm clock's hands, at the real time. Without a clock to trust
 * (the plain Mini) it stays at ten past ten. */
/* The props (from P_BAG) are in the order a longer hub adds them. */
enum {
    P_SKY, P_NEAR, P_SKY_NIGHT, P_NEAR_NIGHT, P_PLANE, P_KITE, P_WINDOW1, P_POSTER, P_WINDOW2,
    P_CRT, P_CAN, P_CHEST, P_CHEST_OPEN, P_PLAYER, P_PILE, P_NOTE, P_FAVES, P_RECENTS,
    P_SEARCH, P_CAT, P_PHONE,
    P_BAG, P_HOMEWORK, P_MITT, P_COMICS, P_DINO, P_CARS, P_GLOBE, P_LAMP, P_LAMP_NIGHT,
    P_COUNT
};

/* From the app folder. NULL: that room has none. The plane, the poster, the
 * globe and the search button are the same in both. In 2026 the kite is a
 * bird on a branch and the Recents note a pad of stickies. */
#define OLD(name) "desk/" name ".png"
#define NEW(name) "desk2026/" name ".png"
static const char *const FILES[ROOMS][P_COUNT] = {
    {
        OLD("sky"), OLD("near"), OLD("sky_night"), OLD("near_night"), OLD("plane"), OLD("kite"), OLD("window_plant"), OLD("poster_space"), OLD("window"),
        OLD("crt"), OLD("can"), OLD("chest"), OLD("chest_open"), OLD("player"), OLD("pile"), OLD("consoles"), OLD("faves"), OLD("recents"),
        OLD("search"), OLD("cat"), OLD("phone"),
        OLD("bag"), OLD("homework"), OLD("mitt"), OLD("comics"), OLD("dino"), OLD("cars"), OLD("globe"), OLD("lamp"), NULL,
    },
    {
        NEW("sky"), NEW("near"), NEW("sky_night"), NEW("near_night"), OLD("plane"), NEW("branch"), NEW("window_plant"), OLD("poster_space"), NEW("window"),
        NEW("crt"), NEW("can"), NEW("chest"), NEW("chest_open"), NEW("player"), NEW("pile"), NEW("consoles"), NULL, NEW("pad"),
        OLD("search"), NEW("cat"), NEW("phone"),
        NEW("bag"), NEW("homework"), NEW("mitt"), NEW("comics"), NEW("dino"), NEW("cars"), OLD("globe"), NEW("lamp"), NEW("lamp_night"),
    },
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

static void read_name(void)
{
    static bool named;
    if (named) return;
    named = true;
    load_name();
}

/* A room is some 25 pictures, too many to load in one frame on the Miyoo.
 * While Setup covers the desk, desk_load_tick gets them in the background.
 * Whatever is still missing when the desk is drawn is loaded right then. */
#define WHOLE 4096      /* no picture is bigger: they aren't shrunk */
#define SETTLE 0.25f    /* seconds after a switch, in case you switch again */
static bool have[P_COUNT]; /* it's in pic[], or this room has none */
static ImageJob *jobs[P_COUNT];
static float settle;

static void drop_picture(int i)
{
    image_job_cancel(jobs[i]);
    jobs[i] = NULL;
    image_free(pic[i]);
    pic[i] = NULL;
    have[i] = false;
}

static void need_picture(int i)
{
    if (have[i]) return;
    if (!jobs[i] || !image_job_done(jobs[i], &pic[i])) {
        image_job_cancel(jobs[i]);
        pic[i] = FILES[desk_room][i] ? image_load(FILES[desk_room][i]) : NULL;
    }
    jobs[i] = NULL;
    have[i] = true;
}

static bool loaded;
static int view_loaded = -1; /* the view outside: 0 day, 1 night, see load_view */

static void load(void)
{
    if (loaded) return;
    loaded = true;
    read_name();
    for (int i = P_NEAR_NIGHT + 1; i < P_COUNT; i++) need_picture(i); /* the view outside: load_view */
}

/* Only one room's pictures are kept in memory. */
void desk_set_room(Room room)
{
    if (room == desk_room) return;
    desk_room = room;
    for (int i = 0; i < P_COUNT; i++) drop_picture(i);
    loaded = false;
    view_loaded = -1;
    settle = SETTLE;
}

const char *desk_name(void) { read_name(); return owner; }

void desk_set_name(const char *name)
{
    read_name();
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

/* It's night outside from 8 in the evening until 6 in the morning, when the
 * clock can be trusted. */
static bool night(void)
{
    float h = scenery_hour();
    return h >= 20 || (h >= 0 && h < 6);
}

/* The view is two big pictures: only the ones for now are kept in memory. */
static bool in_view(int i, bool dark)
{
    return dark ? i == P_SKY_NIGHT || i == P_NEAR_NIGHT : i == P_SKY || i == P_NEAR;
}

static void load_view(bool dark)
{
    if (view_loaded == dark) return;
    view_loaded = dark;
    for (int i = P_SKY; i <= P_NEAR_NIGHT; i++)
        if (!in_view(i, dark)) drop_picture(i);
    for (int i = P_SKY; i <= P_NEAR_NIGHT; i++)
        if (in_view(i, dark)) need_picture(i);
}

void desk_load_tick(float dt)
{
    if (settle > 0) {
        settle -= dt;
        return;
    }
    bool dark = night();
    for (int i = 0; i < P_COUNT; i++) {
        if (have[i] || (i <= P_NEAR_NIGHT && !in_view(i, dark))) continue;
        if (!FILES[desk_room][i]) have[i] = true;
        else if (jobs[i]) {
            if (!image_job_done(jobs[i], &pic[i])) continue;
            jobs[i] = NULL;
            have[i] = true;
        } else if (!(jobs[i] = image_job_start(FILES[desk_room][i], WHOLE, WHOLE, false))) return; /* enough waiting */
    }
}

/* A step of a line in the sky: one 2x2 dot. */
static void sky_dot(float x, float y, Color c)
{
    draw_rect((int)x & ~1, (int)y & ~1, 2, 2, c);
}

static void bow(float x, float y, Color c)
{
    for (int k = 1; k <= 4; k++) {
        int h = k < 2 ? 2 : k < 4 ? 6 : 10;
        draw_rect(((int)x & ~1) - k * 2, ((int)y & ~1) - h / 2 + 1, 2, h, c);
        draw_rect(((int)x & ~1) + k * 2, ((int)y & ~1) - h / 2 + 1, 2, h, c);
    }
}

/* The kite drifts a little on the wind. Its string sags to someone out of
 * sight, and its tail ripples. (x, y): the middle of the kite at rest. */
static void draw_kite(float x, float y)
{
    if (!pic[P_KITE]) return;
    float t = (float)platform_time(), ex = x - 108, ey = y + 228;
    float kx = x + 9 * sinf(t * 0.55f) + 3 * sinf(t * 1.3f), ky = y + 6 * sinf(t * 0.8f + 1);
    for (int i = 0; i <= 120; i++) {
        float u = i / 120.0f;
        sky_dot(kx + (ex - kx) * u, ky + (ey - ky) * u + sinf(3.14159f * u) * 28, 0xF6FCFF);
    }
    float bx[4], by[4];
    for (int i = 0; i <= 44; i++) {
        float u = i / 44.0f, wave = sinf(u * 7.5f - t * 2.2f) * 12 * u;
        float px = kx + 22 * u + wave, py = ky + 38 + 78 * u;
        sky_dot(px, py, 0xF6FCFF);
        if (i && i % 11 == 0) { bx[i / 11 - 1] = px; by[i / 11 - 1] = py; }
    }
    for (int k = 0; k < 4; k++) bow(bx[k], by[k], k % 2 ? 0xA08DD2 : 0x7FC5AA);
    draw_image(pic[P_KITE], ((int)kx & ~1) - 24, ((int)ky & ~1) - 28);
}

/* The bird on its branch, in the 2026 room, moved by a light wind that comes
 * and goes. */
#define BRANCH_FRAMES 5
static void put_frame(int i, int frame, int frames, int x, int y);
static void draw_branch(int x, int y)
{
    if (x > SCREEN_W || x < -200) return;
    float t = (float)platform_time(), swing = 0.7f * sinf(t * 1.5f) + 0.3f * sinf(t * 0.6f + 1);
    put_frame(P_KITE, (int)lroundf((swing + 1) / 2 * (BRANCH_FRAMES - 1)), BRANCH_FRAMES, x, y);
}

/* The plane crosses the whole view in 50 seconds, then is gone for 20. At
 * night only its lights show. */
static void draw_plane(bool dark, int sink)
{
    if (!pic[P_PLANE]) return;
    int w = image_w(pic[P_PLANE]);
    float u = fmodf((float)platform_time() + 12, 70) / 50;
    if (u > 1) return;
    int x = (int)((SCREEN_W + w) * u) - w, y = 78 - (int)(20 * u) + sink;
    x &= ~1;
    y &= ~1;
    if (!dark) {
        draw_image(pic[P_PLANE], x, y);
        return;
    }
    draw_rect(x + w - 6, y + 16, 2, 2, 0xFFF6DC);
    draw_rect(x + w - 34, y + 16, 2, 2, 0xC8D2F0);
    if (fmodf((float)platform_time(), 1.2f) < 0.25f) draw_rect(x + w - 22, y + 18, 4, 4, 0xFF5A50);
}

/* One of several pictures side by side in a file. */
static void put_frame(int i, int frame, int frames, int x, int y)
{
    if (!pic[i]) return;
    int w = image_w(pic[i]) / frames;
    draw_clip_rect(x, y, w, image_h(pic[i]));
    draw_image(pic[i], x - frame * w, y);
    draw_clip_off();
}

static void draw_hand(int cx, int cy, float turn, int len, int thick, Color c)
{
    for (int i = 0; i <= len; i += 1) {
        int x = cx + (int)lroundf(sinf(turn * 6.28318f) * i), y = cy - (int)lroundf(cosf(turn * 6.28318f) * i);
        draw_rect((x & ~1) - (thick > 2 ? 2 : 0), (y & ~1) - (thick > 2 ? 2 : 0), thick, thick, c);
    }
}

/* The cat clock on the wall: its tail and eyes swing, and the hands tell the time.
 * In 2026 a real cat lies on a shelf over a clock, and its tail takes its time. */
#define CAT_FRAMES 9
static void draw_cat(int x, int y)
{
    if (x < -160 || x >= SCREEN_W) return;
    float swing = sinf((float)platform_time() * (modern() ? 1.2f : 3.14159f)); /* there and back in 2 s, or 5 */
    put_frame(P_CAT, (int)lroundf((swing + 1) / 2 * (CAT_FRAMES - 1)), CAT_FRAMES, x, y);
    float h = scenery_hour();
    if (h < 0) h = 10 + 10 / 60.0f;
    int cx = x + 80, cy = y + 126;
    draw_hand(cx, cy, h / 12, 14, 4, colors()->hands);
    draw_hand(cx, cy, h - floorf(h), 22, 2, colors()->hands);
    fill_ellipse(cx, cy, 4, 4, colors()->pin);
}

#define LAMP_X 28
#define GLASS_X 26 /* the glass inside a window picture */
#define GLASS_Y 48
#define GLASS_W 272
#define GLASS_H 256

void desk_name_preview(const char *name, int x, int y, int w, int h, Color edge)
{
    load();
    draw_rect(x - 4, y - 4, w + 8, h + 8, edge);
    draw_rect(x, y, w, h, colors()->wall);
    if (!pic[P_BAG]) return;
    draw_clip_rect(x, y, w, h);
    int bx = (x + w / 2 - NAME_CX) & ~1, by = (y + h - 186) & ~1; /* the name near the bottom */
    draw_image(pic[P_BAG], bx, by);
    if (name[0]) draw_name_tag(name, bx + NAME_CX, by + 154);
    draw_clip_off();
}

/* The view scrolls slower on a very long desk, so its picture never runs out. */
static float view_speed(const Level *lv, int i, float speed)
{
    float room = (float)(image_w(pic[i]) - SCREEN_W), travel = (float)(lv->width - SCREEN_W);
    return travel * speed > room ? room / travel : speed;
}

bool desk_background(const Level *lv)
{
    load();
    bool dark = night();
    load_view(dark);
    int sky = dark ? P_SKY_NIGHT : P_SKY, near = dark ? P_NEAR_NIGHT : P_NEAR;
    if (!pic[sky] || !pic[near] || !pic[P_WINDOW1] || !pic[P_WINDOW2]) return false;
    float c = lv->player.camera;
    int glass_y = GLASS_Y;
    int sky_x = -(int)(c * view_speed(lv, sky, 0.01f));
    put(sky, sky_x, 0);
    draw_plane(dark, 0);
    if (!dark && !modern()) draw_kite(sky_x + 300, 108); /* nobody flies one in the dark */
    put(near, -(int)(c * view_speed(lv, near, 0.03f)), 0);

    /* the wall: one window at the start of the hub and one at the end */
    float speed = layer_speed(lv, 1100, 0.06f, 0.12f);
    int off = -(int)(c * speed) & ~1;
    int ww = 328;
    int x1 = 290, x2 = layer_span(lv, speed) - ww - 30;
    if (x2 < x1 + ww + 200) x2 = x1 + ww + 200;
    /* a long desk gets more in between, evenly spaced */
    int gaps = (x2 - x1) / 800;
    if (gaps < 1) gaps = 1;
    if (!dark && modern()) draw_branch(off + x1 + GLASS_X - 4, 52); /* from the left of the first window */
    /* plain wall everywhere except behind the glass */
    draw_rect(0, 0, SCREEN_W, glass_y, colors()->wall);
    draw_rect(0, glass_y + GLASS_H, SCREEN_W, SCREEN_H - glass_y - GLASS_H, colors()->wall);
    int wall = 0; /* the wall is drawn up to here */
    for (int k = 0; k <= gaps; k++) {
        int g = off + x1 + (int)((long)(x2 - x1) * k / gaps / 2 * 2) + GLASS_X;
        if (g > SCREEN_W + 100) break;
        if (g > wall) draw_rect(wall, glass_y, g - wall, GLASS_H, colors()->wall);
        if (g + GLASS_W > wall) wall = g + GLASS_W;
    }
    if (wall < SCREEN_W) draw_rect(wall, glass_y, SCREEN_W - wall, GLASS_H, colors()->wall);
    for (int k = 0; k <= gaps; k++) {
        int wx = off + x1 + (int)((long)(x2 - x1) * k / gaps / 2 * 2), next = off + x1 + (int)((long)(x2 - x1) * (k + 1) / gaps / 2 * 2);
        put(k % 2 ? P_WINDOW2 : P_WINDOW1, wx + GLASS_X - 52, 16);
        if (k < gaps && pic[P_POSTER]) put(P_POSTER, (wx + ww + next - image_w(pic[P_POSTER])) / 2 & ~1, 88);
    }

    draw_cat(off + 84, 18);

    /* The things further back on the desk. The first three are always there; a
     * longer hub adds more to their right. Anything that would stick out past
     * the end of a short desk is left out. */
    static const int placed[] = {200, 500, 440}; /* the glove stays clear of the name on the backpack */
    float drift = layer_speed(lv, 1130, 0.13f, 0.2f); /* a short desk still gets as far as the glove */
    int at = -(int)(c * drift) & ~1, room = layer_span(lv, drift) - 190, x = 0;
    /* the lamp fills the space left of the backpack */
    int lamp = dark && pic[P_LAMP_NIGHT] ? P_LAMP_NIGHT : P_LAMP;
    if (pic[lamp]) put(lamp, at + LAMP_X, GROUND_Y - image_h(pic[lamp]) + 2);
    for (int k = 0; k < 400; k++) {
        /* a very long desk starts again after the globe, without the backpack */
        int n = P_LAMP - P_BAG, i = P_BAG + (k < n ? k : 1 + (k - n) % (n - 1));
        if (!pic[i]) continue;
        int left = k < 3 ? placed[k] : x + 20;
        if (left + image_w(pic[i]) > room) {
            if (k < 3) continue;
            break;
        }
        int top = GROUND_Y - image_h(pic[i]) + 2;
        put(i, at + left, top);
        if (k == 0 && owner[0]) draw_name_tag(owner, at + left + NAME_CX, top + 154);
        if (left + image_w(pic[i]) > x) x = left + image_w(pic[i]);
    }
    return true;
}

/* slid: how far the desk has moved down (draw_lift). The things at the back
 * don't move with it, so that much more of the desk's top shows. */
void desk_top(const Level *lv, int x0, int x1, int slid)
{
    int end = lv->edge + 16 - (int)lv->player.camera;
    if (end < x1) x1 = end;
    if (x1 <= x0) return;
    draw_rect(x0, GROUND_Y, x1 - x0, SCREEN_H - GROUND_Y, colors()->front);
    int back = GROUND_Y - slid;
    draw_rect(x0, back, x1 - x0, GROUND_Y + 20 - back, colors()->desk);
    draw_rect(x0, back, x1 - x0, 2, OUTLINE);
    draw_rect(x0, GROUND_Y + 20, x1 - x0, 2, colors()->line);
    if (x1 == end) draw_rect(end - 4, back, 4, SCREEN_H - back, OUTLINE);
}

/* ---- what's written on the CRT's note ----------------------------------- */

#define NOTE_X 51 /* the sheet's top left corner, half-size */
#define NOTE_Y 21
#define PENCIL 0x464060
#define NOTE_RED 0xE04640
#define NOTE_EDGE OUTLINE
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

/* The 2026 room's notes: sticky notes, darker where the glue is, with the
 * bottom right corner lifting. w and h in half-size pixels. */
#define STICKY_YELLOW 0xFFE87A
#define STICKY_GREEN  0xBCE28E
#define STICKY_PINK   0xFFACB2
#define STICKY_RED    0xC42C3C
static void sticky(int x0, int y0, int w, int h, Color c)
{
    for (int dx = 0; dx <= w; dx++) {
        int x = x0 + dx, top = y0 - up(dx), curl = dx - (w - 6), bottom = top + h - (curl > 0 ? curl : 0);
        R(x, top, x, bottom, dx == 0 || dx == w ? OUTLINE : c);
        if (dx == 0 || dx == w) continue;
        R(x, top + 1, x, top + 4, darker(c, 0.1f));
        R(x, bottom - 1, x, bottom - 1, darker(c, 0.14f));
        if (curl > 0) R(x, bottom - 4 + (curl / 2 < 3 ? curl / 2 : 3), x, bottom - 1, lighter(c, 0.75f));
        R(x, top, x, top, OUTLINE);
        R(x, bottom, x, bottom, OUTLINE);
    }
}

static void draw_note(const Sign *s)
{
    load();
    /* the lined sheet has a margin down its left side, the sticky note doesn't */
    const char *crossed = modern() ? "TO DOs" : "CHORES";
    int x0 = NOTE_X, y0 = modern() ? NOTE_Y + 3 : NOTE_Y, in = modern() ? 8 : 14;
    Color red = modern() ? STICKY_RED : NOTE_RED;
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
    int col2 = in + left + 6;
    int end = in - 1 + written(mine) + written(crossed) + 6 + written("GAMES");
    if (right && col2 + right > end) end = col2 + right;
    if (in + left > end) end = in + left;
    if (name[0] && in + icon_width(ICON_TROPHY, 2) / 2 + 3 + written(name) > end)
        end = in + icon_width(ICON_TROPHY, 2) / 2 + 3 + written(name);
    int w = end + 4;
    if (modern()) sticky(x0, y0, w, NOTE_H, STICKY_YELLOW);
    else note_paper(x0, y0, w);

    /* "<NAME>'S CHORES": only CHORES is crossed out. GAMES follows it in red. */
    int cx0 = write(x0 + in - 1, y, mine, PENCIL);
    int ex = write(cx0, y, crossed, PENCIL);
    R(cx0 - 1, y + 3, ex, y + 4, red);
    int gx = ex + 6, gy = y0 + 4 - up(gx - x0 + 14);
    write(gx, gy, "GAMES", red);
    R(gx, gy + 8, gx + 28, gy + 8, red);
    for (int i = 0; s && i < s->stat_count; i++) {
        int cx = x0 + (i % 2 ? col2 : in);
        int cy = y0 + 22 + (i / 2) * 12 - up(cx + 20 - x0);
        int iw = icon_draw((IconId)s->stats[i].icon, cx * 2 - cam, cy * 2, 2) / 2;
        int tx = write(cx + iw + 3, cy - 3, s->stats[i].text, PENCIL);
        if (s->stats[i].extra[0]) write(tx + 2, cy - 3, s->stats[i].extra, modern() ? 0x8C7850 : 0x968CAA);
    }
    if (name[0]) {
        int cy = y0 + 47 - up(40);
        int iw = icon_draw(ICON_TROPHY, (x0 + in) * 2 - cam, cy * 2, 2) / 2;
        write(x0 + in + iw + 3, cy - 3, name, PENCIL);
    }
    if (modern()) return;
    /* taped in the middle, or left of GAMES where that would cover it */
    int mid = w / 2 < gx - x0 - 13 ? w / 2 : gx - x0 - 13;
    int tx = x0 + mid, ty = y0 - up(mid);
    R(tx - 10, ty - 3, tx + 10, ty + 4, 0xFAECAA);
    R(tx - 10, ty - 3, tx - 10, ty + 4, 0xD2C482);
    R(tx + 10, ty - 3, tx + 10, ty + 4, 0xD2C482);
}

static void wood_block(int x, int w, int h, Color c)
{
    int g = GROUND_Y / 2, y = g - h;
    B(x, y, x + w, g, c);
    R(x + 1, y + 1, x + w - 1, y + 1, lighter(c, 0.3f));
    R(x + w - 3, y + 1, x + w - 1, g - 1, darker(c, 0.22f));
    for (int gy = y + 6; gy < g - 2; gy += 9) R(x + 3, gy, x + w - 6, gy, darker(c, 0.12f));
}

/* The "My GB Games" note, taped to its two blocks like "My Consoles". */
static void draw_one_note(void)
{
    int bx = DESK_NOTE_X / 2, x0 = bx + 6, y0 = GROUND_Y / 2 - 38, w = one_w;
    if (bx * 2 - cam > SCREEN_W || (bx + w + 20) * 2 - cam < 0) return;
    wood_block(bx, 44, 40, 0xD6A064);
    wood_block(bx + 45, 58 + w - ONE_PAPER, 46, 0xBE8854);
    for (int dx = 0; dx <= w; dx++) { /* the paper leans, like the CRT's note */
        int x = x0 + dx, top = y0 - up(dx), bottom = top + 26;
        R(x, top, x, bottom, dx == 0 || dx == w ? NOTE_EDGE : 0xFFFAE8);
        if (dx == 0 || dx == w) continue;
        R(x, top + 12, x, top + 12, 0xBED6EC);
        if (dx == 6) R(x, top + 1, x, bottom - 1, 0xF4AAAA);
        R(x, top, x, top, NOTE_EDGE);
        R(x, bottom, x, bottom, NOTE_EDGE);
    }
    int lift = up(w / 2);
    write(x0 + 11, y0 + 5 - lift, one_text, PENCIL);
    int ex = write(x0 + 11, y0 + 14 - up(30), "No touching!", NOTE_RED);
    for (int x = x0 + 11; x < ex - 1; x++) R(x, y0 + 23 - up(x - x0), x, y0 + 23 - up(x - x0), NOTE_RED);
    int tx = x0 + w / 2, ty = y0 - lift;
    R(tx - 9, ty - 5, tx + 9, ty + 2, 0xFAECAA);
    R(tx - 9, ty - 5, tx - 9, ty + 2, 0xD2C482);
    R(tx + 9, ty - 5, tx + 9, ty + 2, 0xD2C482);
}

/* The pen holder in the 2026 room, with a sticky note on its front: "The
 * Collection", or with one console "My GB Games". A long name makes the
 * holder wider, between the pens. */
#define PENS_X 47 /* where its picture comes apart, between two pens */
static void draw_pens(bool one)
{
    const Image *im = pic[P_NOTE];
    int bx = DESK_NOTE_X / 2, more = one ? one_w - ONE_PAPER : 0, w = 101 + more;
    if (!im || bx * 2 - cam > SCREEN_W || (bx + 104 + more) * 2 - cam < 0) return;
    int x = bx * 2 - cam, y = GROUND_Y + 2 - image_h(im);
    draw_clip_rect(x, y, PENS_X * 2, image_h(im));
    draw_image(im, x, y);
    draw_clip_off();
    draw_clip_rect(x + (PENS_X + more) * 2, y, image_w(im) - PENS_X * 2, image_h(im));
    draw_image(im, x + more * 2, y);
    draw_clip_off();
    if (more) { /* the plain front in between */
        int x0 = bx + PENS_X, x1 = x0 + more - 1, top = y / 2 + 32;
        const Color green = 0x5C8E70;
        R(x0, top, x1, top + 45, OUTLINE);
        R(x0, top + 1, x1, top + 39, green);
        R(x0, top + 1, x1, top + 1, lighter(green, 0.4f));
        R(x0, top + 4, x1, top + 4, darker(green, 0.22f));
        R(x0, top + 41, x1, top + 44, 0xCE9868);
    }
    int sy = y / 2 + 40;
    const char *title = one ? one_text : "The Collection", *hands = "Please don't touch";
    sticky(bx + 1, sy, w, 27, STICKY_PINK);
    write(bx + 1 + (w - font_width(title)) / 2, sy + 2, title, PENCIL);
    write(bx + 1 + (w - font_width(hands)) / 2, sy + 12, hands, STICKY_RED);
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
static void put_chest(int x, bool open)
{
    const Image *im = pic[open ? P_CHEST_OPEN : P_CHEST];
    if (im) draw_image(im, x - image_w(im) / 2 - cam, GROUND_Y + 2 - image_h(im));
}

/* ---- the cassette player ------------------------------------------------- */

#define PRESS_TIME 0.18 /* how long a button stays down */
static int pressed_button = -1;
static double pressed_at;

void desk_player_press(int button)
{
    pressed_button = button;
    pressed_at = platform_time();
}

/* What a button does, 9 x 7, its middle at half-size (cx, cy). */
static void player_sign(int button, int cx, int cy, Color c)
{
    int x = cx - 4, y = cy - 3;
    if (button == PLAYER_PREV || button == PLAYER_NEXT) { /* a bar and an arrow */
        bool next = button == PLAYER_NEXT;
        R(next ? x + 7 : x, y, next ? x + 8 : x + 1, y + 6, c);
        for (int r = 0; r < 7; r++) {
            int n = r < 4 ? r : 6 - r;
            if (next) R(x + 1, y + r, x + 1 + n + (n > 0), y + r, c);
            else R(x + 7 - n - (n > 0), y + r, x + 7, y + r, c);
        }
    } else {
        R(x + 1, y + 2, x + 7, y + 4, c);
        if (button == PLAYER_LOUDER) R(x + 3, y, x + 5, y + 6, c);
    }
}

/* The 2026 room's radio. The song is written on its face, a dot lights for
 * each step of the volume, the dial points at it, and the green light blinks
 * while music plays. */
static void draw_radio(void)
{
    const Image *im = pic[P_PLAYER];
    int x0 = DESK_PLAYER_X / 2 - 67, y0 = GROUND_Y / 2 - 75;
    if (!im || x0 * 2 - cam > SCREEN_W || (x0 + 134) * 2 - cam < 0) return;
    bool on = music_current() >= 0;
    const Color cream = 0xF6EEDC;
    for (int b = 0; b < DESK_PLAYER_BUTTONS; b++) {
        bool down = b == pressed_button && platform_time() - pressed_at < PRESS_TIME;
        int x = (DESK_PLAYER_X - DESK_PLAYER_HALF) / 2 + b * 32 + 1, y = DESK_PLAYER_TOP / 2 + (down ? 4 : 0);
        B(x, y, x + 29, y0 + 1, cream);
        R(x + 1, y + 1, x + 28, y + 1, 0xFFFFFF);
        player_sign(b, x + 15, y + 5, 0x3A3048);
    }
    draw_image(im, x0 * 2 - cam, GROUND_Y + 2 - image_h(im));

    char line[48];
    snprintf(line, sizeof line, "%s", on ? music_title(music_current()) : "No music");
    while (line[0] && font_width(line) > 116) line[strlen(line) - 1] = 0;
    write(x0 + 67 - font_width(line) / 2, y0 + 7, line, on ? PENCIL : 0xA8A0A0);

    const float cx = x0 + 101, cy = y0 + 43;
    int volume = music_volume();
    for (int k = 0; k < MUSIC_VOLUME_MAX; k++) {
        float a = (k * 30 - 135) * 0.0174533f;
        int x = (int)lroundf(cx + 22.8f * sinf(a)) - 1, y = (int)lroundf(cy - 22.8f * cosf(a)) - 1;
        R(x, y, x + 1, y + 1, k < volume ? 0xDE603C : 0xC4B8AA);
    }
    float turn = ((volume > 0 ? volume - 1 : 0) * 30 - 135) * 0.0174533f;
    for (int d = 14; d <= 18; d++) {
        int x = (int)lroundf(cx + d * sinf(turn) - 0.5f), y = (int)lroundf(cy - d * cosf(turn) - 0.5f);
        R(x, y, x, y, 0x3A3048);
    }
    bool lit = on && fmodf((float)platform_time(), 1.0f) < 0.6f;
    R(x0 + 65, y0 + 42, x0 + 66, y0 + 43, lit ? 0x4CBE68 : 0xA09890);
}

static void draw_player(void)
{
    if (modern()) {
        draw_radio();
        return;
    }
    const Image *im = pic[P_PLAYER];
    int x0 = DESK_PLAYER_X / 2 - 67, y0 = GROUND_Y / 2 - 63;
    if (!im || x0 * 2 - cam > SCREEN_W || (x0 + 134) * 2 - cam < 0) return;
    bool on = music_current() >= 0;

    static const Color KEYS[] = {0xF4ECDC, 0xF4ECDC, 0xEC8246, 0xEC8246};
    for (int b = 0; b < DESK_PLAYER_BUTTONS; b++) {
        bool down = b == pressed_button && platform_time() - pressed_at < PRESS_TIME;
        int x = (DESK_PLAYER_X - DESK_PLAYER_HALF) / 2 + b * 32 + 1, y = DESK_PLAYER_TOP / 2 + (down ? 4 : 0);
        B(x, y, x + 29, y0 + 1, KEYS[b]);
        R(x + 1, y + 1, x + 28, y + 1, lighter(KEYS[b], 0.5f));
        player_sign(b, x + 15, y + 5, 0x3A2A48);
    }
    draw_image(im, x0 * 2 - cam, GROUND_Y + 2 - image_h(im));

    /* the song's name on the paper label, cut to fit */
    char line[48];
    snprintf(line, sizeof line, "%s", on ? music_title(music_current()) : "No music");
    while (line[0] && font_width(line) > 116) line[strlen(line) - 1] = 0;
    write(x0 + 67 - font_width(line) / 2, y0 + 6, line, on ? 0x464060 : 0x9A94A8);

    /* the reels turn while it plays */
    for (int k = 0; k < 2; k++) {
        int cx = x0 + 56 + k * 22, cy = y0 + 35, step = on ? (int)(platform_time() * 6) % 2 : 0;
        R(cx - 2, cy - 4, cx + 2, cy + 4, 0xF4ECDC);
        R(cx - 4, cy - 2, cx + 4, cy + 2, 0xF4ECDC);
        R(cx - 3, cy - 3, cx + 3, cy + 3, 0xF4ECDC);
        if (step) { R(cx - 2, cy - 2, cx - 2, cy - 2, 0x3A2E42); R(cx + 2, cy - 2, cx + 2, cy - 2, 0x3A2E42);
                    R(cx - 2, cy + 2, cx - 2, cy + 2, 0x3A2E42); R(cx + 2, cy + 2, cx + 2, cy + 2, 0x3A2E42); }
        else { R(cx, cy - 3, cx, cy + 3, 0x3A2E42); R(cx - 3, cy, cx + 3, cy, 0x3A2E42); }
        R(cx - 1, cy - 1, cx + 1, cy + 1, 0x3A2E42);
    }
    /* a light for each step of the volume */
    for (int k = 0; k < MUSIC_VOLUME_MAX; k++)
        R(x0 + 47 + k * 4, y0 + 55, x0 + 49 + k * 4, y0 + 57,
          k >= music_volume() ? 0x4A4458 : k < 6 ? 0x5CD07A : k < 8 ? 0xF2C230 : 0xE8584A);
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

static int test_battery = -1; /* browser tests only */
void desk_test_battery(int percent) { test_battery = percent; }

static int test_wifi = -2;
void desk_test_wifi(int level) { test_wifi = level; }

int desk_wifi(void)
{
    static int value = -1;
    static double read_at = -10;
    if (test_wifi != -2) return test_wifi;
    if (platform_time() - read_at < 5) return value;
    read_at = platform_time();
#ifdef __EMSCRIPTEN__
    value = emscripten_run_script_int("navigator.onLine ? 3 : 0");
#else
    FILE *f = fopen("/sys/class/net/wlan0/operstate", "r");
    value = -1;
    if (f) {
        char state[16] = "", line[160];
        value = fgets(state, sizeof state, f) && !strncmp(state, "up", 2) ? 3 : 0;
        fclose(f);
        /* how strong: "wlan0: 0000 link level noise". The level is in dBm when
         * it's negative; a driver without it counts as strong. */
        FILE *s = value ? fopen("/proc/net/wireless", "r") : NULL;
        while (s && fgets(line, sizeof line, s)) {
            float link, level;
            if (sscanf(line, " wlan0: %*s %f %f", &link, &level) == 2 && level < 0) value = level >= -60 ? 3 : level >= -72 ? 2 : 1;
        }
        if (s) fclose(s);
    } else {
        /* a Mini Plus or Flip with Wi-Fi turned off may have no wlan0 */
        FILE *m = fopen("/tmp/deviceModel", "r");
        int model = 0;
        if (m) {
            if (fscanf(m, "%d", &model) == 1 && (model == 354 || model == 285)) value = 0;
            fclose(m);
        }
    }
#endif
    return value;
}

/* 0-100, DESK_CHARGING while plugged in, or -1 if not known. Onion's batmon
 * keeps it in /tmp/percBat. The browser has no battery: full, or the test's. */
int desk_battery(void)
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

/* ---- the kitchen timer in the 2026 room ---------------------------------- */

#define TIMER_SECONDS 60
static float timer_left = TIMER_SECONDS;
static bool timer_on;

void desk_timer_start(void)
{
    timer_left = TIMER_SECONDS;
    timer_on = true;
}

/* It makes no sound when it's done: it stops at 0 until you start it again. */
void desk_timer_tick(float dt)
{
    if (!timer_on) return;
    timer_left -= dt;
    if (timer_left > 0) return;
    timer_left = 0;
    timer_on = false;
}

int desk_timer_seconds(void) { return (int)ceilf(timer_left); }

/* The red part of the dial is what's left, going round from the top. */
static void draw_timer_dial(void)
{
    const float cx = DESK_PILE_X / 2 + 108.5f, cy = 102 + 82;
    if ((cx + 16) * 2 - cam < 0 || (cx - 16) * 2 - cam > SCREEN_W) return;
    float turn = timer_left / TIMER_SECONDS * 6.2832f;
    for (int y = -11; y <= 10; y++) {
        int from = 0;
        bool in = false;
        for (int x = -11; x <= 11; x++) { /* one past the edge, to end the last run */
            float dx = x + 0.5f, dy = y + 0.5f, r = dx * dx + dy * dy, a = atan2f(dx, -dy);
            if (a < 0) a += 6.2832f;
            bool red = r < 11 * 11 && r > 2.6f * 2.6f && a < turn;
            if (red && !in) from = x;
            if (!red && in) R((int)(cx + from), (int)cy + y, (int)(cx + x) - 1, (int)cy + y, 0xDE4C40);
            in = red;
        }
    }
}

/* The time and the battery on the phone in the 2026 room. */
static void draw_phone_screen(void)
{
    int percent = desk_battery(), mid = DESK_PILE_X / 2 + 285, y0 = 102;
    const Color white = 0xFFFAEC;
    if ((mid - 20) * 2 - cam > SCREEN_W || (mid + 20) * 2 - cam < 0) return;
    char now[8] = "10:10"; /* without a clock to trust, as on the wall */
    float h = scenery_hour();
    if (h >= 0) {
        int minutes = (int)(h * 60 + 0.5f) % (24 * 60), hour = minutes / 60 % 12;
        snprintf(now, sizeof now, "%d:%02d", hour ? hour : 12, minutes % 60);
    }
    write(mid - font_width(now) / 2, y0 + 23, now, white);
    if (percent < 0) return;
    if (percent == DESK_CHARGING) { /* the level isn't known then: a bolt */
        static const int BOLT[11][2] = {{1, 4}, {0, 4}, {-1, 4}, {-2, 4}, {-3, 7}, {-2, 6}, {0, 3}, {-1, 3}, {-1, 2}, {-2, 2}, {-2, 1}};
        for (int r = 0; r < 11; r++)
            R(mid + BOLT[r][0], y0 + 40 + r * 2, mid + BOLT[r][0] + BOLT[r][1] - 1, y0 + 41 + r * 2, 0xFFD640);
        return;
    }
    int cells = percent > 80 ? 5 : percent > 60 ? 4 : percent > 40 ? 3 : percent > 20 ? 2 : 1;
    if (cells == 1) { /* nearly empty: the screen glows red, on and off */
        draw_blend_begin();
        draw_blend_layer(60 + (int)(60 * sinf((float)platform_time() * 4.0f)));
        R(mid - 14, y0 + 17, mid + 13, y0 + 80, 0xFF4632);
        draw_blend_end();
        write(mid - font_width(now) / 2, y0 + 23, now, white);
    }
    for (int k = 0; k < cells; k++)
        R(mid - 6, y0 + 59 - k * 5, mid + 5, y0 + 62 - k * 5, cells == 1 ? 0xE1463C : 0x68D262);
}

/* Today's date on the tear-off calendar. Without a clock to trust it stays
 * at the first of January. */
static void draw_date(void)
{
    static const char MONTHS[12][4] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
    static const char DAYS[7][4] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
    int mid = DESK_PILE_X / 2 + 339, y0 = 102, month = 0, day = 1, week = -1;
    if ((mid - 28) * 2 - cam > SCREEN_W || (mid + 30) * 2 - cam < 0) return;
    if (scenery_hour() >= 0) {
        time_t now = time(NULL);
        struct tm *tm = localtime(&now);
        if (tm) { month = tm->tm_mon; day = tm->tm_mday; week = tm->tm_wday; }
    }
    write(mid - font_width(MONTHS[month]) / 2, y0 + 51, MONTHS[month], 0xFFFAE8);
    if (week >= 0) write(mid - font_width(DAYS[week]) / 2, y0 + 86, DAYS[week], PENCIL);
    char number[4];
    snprintf(number, sizeof number, "%d", day % 100);
    int x = mid - font_width(number); /* twice the size */
    for (const char *c = number; *c; c++) {
        const Glyph *g = font_glyph((unsigned char)*c);
        for (int row = 0; row < FONT_ROWS; row++)
            for (int col = 0; col < g->w; col++)
                if (g->rows[row] >> col & 1) R(x + col * 2, y0 + 65 + row * 2, x + col * 2 + 1, y0 + 66 + row * 2, 0xCC6242);
        x += (g->w + 1) * 2;
    }
}

/* Five cells, a fifth each. At the last one it turns red and the antenna glows. */
static void draw_battery(void)
{
    int percent = desk_battery(), x = ROBOT_X - cam;
    if (percent < 0 || x > SCREEN_W || x + 100 < 0) return;
    if (percent == DESK_CHARGING) { /* the level isn't known then: a bolt */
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

/* "Update available": words on the computer's glass, and a note taped beside
 * them that points down at the Setup button. See "Update available" in
 * DESK_GUIDE.md. */
static void draw_update(const char *version)
{
    char v[20];
    snprintf(v, sizeof v, "V%s", version);
    write(8, 88, "UPDATE", 0xC8F4DC);
    write(8, 98, "AVAILABLE", 0xC8F4DC);
    int end = write(8, 112, v, 0xFFE58A);
    R(end + 1, 112, end + 4, 118, 0xFFE58A); /* the cursor */

    if (modern()) {
        sticky(64, 94, 66, 26, STICKY_GREEN);
        write(70, 97, "New version", PENCIL);
        write(84, 108, "in Setup", STICKY_RED);
        R(75, 107, 75, 115, STICKY_RED);
        for (int k = 1; k < 4; k++) R(75 - k, 115 - k, 75 + k, 115 - k, STICKY_RED);
        return;
    }
    int x0 = 64, y0 = 94, w = 68; /* its right edge clears a long name on the backpack */
    for (int dx = 0; dx <= w; dx++) {
        int x = x0 + dx, top = y0 - up(dx), bottom = top + 26;
        bool side = dx == 0 || dx == w;
        R(x, top, x, bottom, side ? NOTE_EDGE : 0xFFFAE8);
        if (side) continue;
        R(x, top + 12, x, top + 12, 0xBED6EC);
        if (dx == 6) R(x, top + 1, x, bottom - 1, 0xF4AAAA);
        R(x, top, x, top, NOTE_EDGE);
        R(x, bottom, x, bottom, NOTE_EDGE);
    }
    write(x0 + 10, y0 + 4 - up(w / 2), "New version", PENCIL);
    write(x0 + 20, y0 + 14 - up(30), "in Setup", NOTE_RED);
    int ax = x0 + 12, ay = y0 + 14 - up(12);
    R(ax, ay, ax, ay + 7, NOTE_RED);
    for (int k = 1; k < 4; k++) {
        R(ax - k, ay + 7 - k, ax - k, ay + 7 - k, NOTE_RED);
        R(ax + k, ay + 7 - k, ax + k, ay + 7 - k, NOTE_RED);
    }
    int tx = x0 + w / 2, ty = y0 - up(w / 2);
    R(tx - 9, ty - 5, tx + 9, ty + 2, 0xFAECAA);
    R(tx - 9, ty - 5, tx - 9, ty + 2, 0xD2C482);
    R(tx + 9, ty - 5, tx + 9, ty + 2, 0xD2C482);
}

void desk_things(const Level *lv)
{
    load();
    cam = (int)lv->player.camera & ~1;
    const Spot *at = lv->focus >= 0 ? &lv->spots[lv->focus] : NULL;
    bool entering = lv->exit_t >= 0;

    if (pic[P_PHONE]) { /* its left end is behind the computer */
        int level = desk_wifi();
        put_frame(P_PHONE, level < 0 ? 0 : level, 4, DESK_PHONE_X - cam, GROUND_Y + 2 - image_h(pic[P_PHONE]));
    }
    put(P_CRT, -134 - cam, 24);
    if (cam < 480) {
        draw_note(lv->sign_count ? &lv->signs[0] : NULL);
        twinkle(DESK_BUTTON_X / 2, DESK_BUTTON_Y / 2, BUTTON_SPARKS);
    }
    const char *newer = update_available(), *failed = update_failed_version();
    if (newer && failed && !strcmp(newer, failed)) newer = NULL; /* it didn't open: Setup still offers it */
    if (cam < 480 && newer) draw_update(newer);
    /* the Setup button twinkles until you've set a name, and for an update */
    if (cam < 480 && (!owner[0] || newer)) twinkle(DESK_NAME_X / 2, DESK_BUTTON_Y / 2, BUTTON_SPARKS);
    if (at && at->kind == SPOT_SEARCH && lv->card_spot < 0)
        button_label("Search", DESK_BUTTON_X - cam);
    if (at && at->kind == SPOT_NAME && lv->card_spot < 0)
        button_label("Setup", DESK_NAME_X - cam);

    put(P_CAN, DESK_CAN_X - 40 - cam, 250);

    bool open = at && at->kind == SPOT_DOOR && at->console < 0;
    put_chest(DESK_CHEST_X, open);
    if (!open) twinkle(DESK_CHEST_X / 2, 164, CHEST_SPARKS);
    put(P_PILE, DESK_PILE_X - cam, 204);
    if (modern()) {
        draw_timer_dial();
        draw_phone_screen();
        draw_date();
        put(P_RECENTS, DESK_PILE_X + 18 - cam, 348); /* the pad, with its note */
    } else {
        draw_battery();
        put(P_RECENTS, DESK_PILE_X + 134 - cam, 364); /* taped half way down the cube's left side, mostly on the cube, its left end over the back of the truck */
    }
    draw_player();
    if (lv->lib->count == 1) { /* its games are on the desk, with no cartridges */
        if (modern()) draw_pens(true);
        else draw_one_note();
        return;
    }
    if (modern()) draw_pens(false);
    else put(P_NOTE, DESK_NOTE_X - cam, 312);

    int lit = at && at->kind == SPOT_DOOR && at->console >= 0 ? at->console : -1;
    for (int n = 0; n < holder_count; n++)
        draw_holder(lv, &holders[n], &carts[n * PER_HOLDER], n * PER_HOLDER, lit, entering);
}

int desk_extras(DeskPlatform *out, int max)
{
    /* the books under the monitor, the modem and the phone on it, the alphabet blocks behind the robot (B,
     * then C and A under it), and the note's two blocks */
    const DeskPlatform fixed[] = {
        {30, 268, GROUND_Y - 60},
        {270, DESK_PHONE_X + 292, GROUND_Y - 48},
        {250, DESK_PHONE_X + 226, GROUND_Y - 118},
        {DESK_PILE_X + 646, DESK_PILE_X + 704, GROUND_Y - 108}, /* B */
        {DESK_PILE_X + 616, DESK_PILE_X + 736, GROUND_Y - 56},  /* C and A */
        {DESK_NOTE_X, DESK_NOTE_X + 90, GROUND_Y - 80},
        {DESK_NOTE_X + 90, DESK_NOTE_X + 208 + desk_note_extra(), GROUND_Y - 92},
    };
    /* the keyboard, the router and the headphones lying on it, the
     * calendar, and the pen holder's rim */
    const DeskPlatform newer[] = {
        {30, 252, GROUND_Y - 60},
        {262, DESK_PHONE_X + 292, GROUND_Y - 48},
        {306, 378, GROUND_Y - 134},
        {DESK_PILE_X + 626, DESK_PILE_X + 734, GROUND_Y - 106},
        {DESK_NOTE_X, DESK_NOTE_X + 208 + desk_note_extra(), GROUND_Y - 90},
    };
    const DeskPlatform *from = modern() ? newer : fixed;
    int count = modern() ? (int)(sizeof newer / sizeof newer[0]) : (int)(sizeof fixed / sizeof fixed[0]), n = 0;
    for (int i = 0; i < count && n < max; i++) out[n++] = from[i];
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

/* ---- the sign for My Room ------------------------------------------------ */

/* A low bed with a padded headboard, 24 x 17 blocks of `unit` pixels like
 * draw_bed_icon's. */
static void modern_bed(int cx, int bottom, int unit)
{
#define U(x, y, w, h, c) draw_rect(cx + ((x) - 12) * unit, bottom + ((y) - 17) * unit, (w) * unit, (h) * unit, (c))
    const Color rust = 0xCC6242, linen = 0xFFFAEE, sage = 0x96BA9C;
    U(0, 1, 5, 14, OUTLINE);
    U(1, 2, 3, 12, rust);
    U(1, 2, 3, 1, lighter(rust, 0.5f));
    U(1, 6, 3, 1, darker(rust, 0.25f));
    U(1, 10, 3, 1, darker(rust, 0.25f));
    U(4, 7, 20, 8, OUTLINE);
    U(5, 12, 18, 2, 0xD6A670); /* the frame and its feet */
    U(6, 15, 2, 2, OUTLINE);
    U(20, 15, 2, 2, OUTLINE);
    U(5, 9, 18, 3, linen);
    U(4, 4, 8, 5, OUTLINE); /* the pillow */
    U(5, 5, 6, 4, linen);
    U(5, 8, 6, 1, 0xDED4D6);
    U(11, 5, 13, 7, OUTLINE); /* the blanket, with a throw across it */
    U(12, 6, 11, 6, sage);
    U(12, 6, 11, 1, lighter(sage, 0.5f));
    U(12, 6, 2, 6, 0xE2EEDE);
    U(18, 6, 3, 6, 0xE8B246);
#undef U
}

void desk_home_picture(int x, int y, int w, int h)
{
    draw_rect(x, y, w, h, colors()->wall);
    draw_rect(x, y + h - 30, w, 30, colors()->front);
    if (modern()) modern_bed(x + w / 2, y + h - 26, 4);
    else draw_bed_icon(x + w / 2, y + h - 26, 4);
}
