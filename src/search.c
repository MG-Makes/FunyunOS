#include "search.h"

#include "computer.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "character.h"
#include "desk.h"
#include "sound.h"
#include "style.h"

/* The same layout and buttons as Onion's own keyboard (kbinput in Onion's
 * SearchFilter): ten columns, four rows of characters in three layers, and
 * a row of controls. A types, X is space, Y deletes, B closes, L1/R1 move
 * the cursor, L2 is shift (twice quickly for caps lock), R2 symbols, START
 * goes. Up from the top row moves into the results. */
#define DEL '\b'
#define K_SHIFT 1
#define K_SYMBOLS 2
#define K_LEFT 3
#define K_RIGHT 4
#define K_OK 5
#define COLS 10
#define ROW_COUNT 5

static const char LAYERS[3][4][COLS + 1] = {
    {"1234567890", "qwertyuiop", "asdfghjkl\b", "zxcvbnm,./"},
    {"!@#$%^&*()", "QWERTYUIOP", "ASDFGHJKL\b", "ZXCVBNM-_?"},
    {"1234567890", "%\\|=[]<>{}", "@#$_&-+()\b", "*\"':;!?`~/"},
};
/* The control row: space takes four columns, OK two. */
static const char CONTROLS[COLS] = {K_SHIFT, K_SYMBOLS, K_LEFT, K_RIGHT, ' ', ' ', ' ', ' ', K_OK, K_OK};

#define UNIT 60
#define KEY_H 30
#define KB_X ((SCREEN_W - COLS * UNIT) / 2 + 3)
#define KB_Y 278

static char key_at(const Search *s, int row, int col)
{
    return row < 4 ? LAYERS[s->layer][row][col] : CONTROLS[col];
}

/* Lower case letters and digits only: "Kinetic Knight: The 2nd" -> "kinetic knight the 2nd" */
static void normalize(const char *in, char *out, size_t size)
{
    size_t n = 0;
    bool space = false;
    for (; *in && n + 1 < size; in++) {
        unsigned char c = (unsigned char)*in;
        if (isalnum(c)) {
            if (space && n > 0) out[n++] = ' ';
            out[n++] = (char)tolower(c);
            space = false;
        } else {
            space = true;
        }
    }
    out[n] = 0;
}

/* 0: the name starts with the query. 1: a word starts with it.
 * 2: it's somewhere inside. -1: no match. */
static int score(const char *name, const char *query)
{
    char n[256];
    normalize(name, n, sizeof n);
    size_t q = strlen(query);
    if (!strncmp(n, query, q)) return 0;
    if (!strstr(n, query)) return -1;
    for (const char *p = n; (p = strstr(p, query)); p++) {
        if (p > n && p[-1] == ' ') return 1;
    }
    return 2;
}

static void free_thumbs(Search *s)
{
    for (int i = 0; i < s->hit_count; i++) {
        image_free(s->hits[i].thumb);
        s->hits[i].thumb = NULL;
    }
}

static bool better(const Search *s, const SearchHit *a, const SearchHit *b)
{
    if (a->score != b->score) return a->score < b->score;
    bool ap = a->console == s->prefer_console, bp = b->console == s->prefer_console;
    if (ap != bp) return ap;
    const char *an = s->lib->consoles[a->console].games[a->game].name;
    const char *bn = s->lib->consoles[b->console].games[b->game].name;
    return strcasecmp(an, bn) < 0;
}

static void run_query(Search *s)
{
    free_thumbs(s);
    s->hit_count = 0;
    s->total = 0;
    s->selected = 0;
    char q[64];
    normalize(s->query, q, sizeof q);
    if (!q[0] || s->naming) return;
    for (int c = 0; c < s->lib->count; c++) {
        const Console *con = &s->lib->consoles[c];
        for (int g = 0; g < con->count; g++) {
            int sc = score(con->games[g].name, q);
            if (sc < 0) continue;
            s->total++;
            SearchHit h = {c, g, sc, NULL};
            /* Keep the best few, in order. */
            int at = s->hit_count;
            while (at > 0 && better(s, &h, &s->hits[at - 1])) at--;
            if (at >= SEARCH_MAX_RESULTS) continue;
            int last = s->hit_count < SEARCH_MAX_RESULTS ? s->hit_count : SEARCH_MAX_RESULTS - 1;
            memmove(&s->hits[at + 1], &s->hits[at], sizeof(SearchHit) * (size_t)(last - at));
            s->hits[at] = h;
            if (s->hit_count < SEARCH_MAX_RESULTS) s->hit_count++;
        }
    }
    for (int i = 0; i < s->hit_count; i++) {
        const Game *g = &s->lib->consoles[s->hits[i].console].games[s->hits[i].game];
        s->hits[i].thumb = image_load_fit(g->img, 22, 28);
    }
}

void search_open(Search *s, const Library *lib, int prefer_console)
{
    memset(s, 0, sizeof *s);
    s->lib = lib;
    s->prefer_console = prefer_console;
    s->row = 1; /* start on Q, as Onion does on its letters */
    platform_text_mode(true);
}

void search_open_name(Search *s, const char *current)
{
    search_open(s, NULL, -1);
    s->naming = true;
    s->shift = 2; /* names are shown in capitals: start with caps lock on */
    s->layer = 1;
    snprintf(s->query, sizeof s->query, "%s", current);
    s->len = s->cur = (int)strlen(s->query);
}

void search_close(Search *s)
{
    free_thumbs(s);
    s->hit_count = 0;
    platform_text_mode(false);
}

void search_set_query(Search *s, const char *q)
{
    snprintf(s->query, sizeof s->query, "%s", q);
    s->len = s->cur = (int)strlen(s->query);
    run_query(s);
}

/* Types at the cursor, or deletes the letter before it. */
static void type_char(Search *s, char c)
{
    if (c == DEL) {
        if (s->cur == 0) return;
        memmove(s->query + s->cur - 1, s->query + s->cur, (size_t)(s->len - s->cur + 1));
        s->cur--;
        s->len--;
    } else if (s->len < (s->naming ? NAME_TYPED_MAX : (int)sizeof s->query - 1)) {
        memmove(s->query + s->cur + 1, s->query + s->cur, (size_t)(s->len - s->cur + 1));
        s->query[s->cur++] = c;
        s->len++;
        /* a one-letter shift ends after the letter */
        if (s->shift == 1 && c != ' ') { s->shift = 0; if (s->layer == 1) s->layer = 0; }
    } else if (s->naming) { /* full: say so */
        s->bonk = c;
        s->bonk_at = platform_time();
        sound_play(SND_BONK);
    }
    run_query(s);
}

static void press_shift(Search *s)
{
    double now = platform_time();
    if (s->layer == 2) s->layer = 0;
    if (s->shift == 0) s->shift = 1;
    else if (s->shift == 1 && now - s->shift_at < 0.4) s->shift = 2;
    else s->shift = 0;
    s->shift_at = now;
    s->layer = s->shift ? 1 : 0;
}

static void press_symbols(Search *s)
{
    s->layer = s->layer == 2 ? (s->shift ? 1 : 0) : 2;
}

/* What a control or character key does when pressed. */
static bool press_key(Search *s, char k)
{
    switch (k) {
    case K_SHIFT: press_shift(s); break;
    case K_SYMBOLS: press_symbols(s); break;
    case K_LEFT: if (s->cur > 0) s->cur--; break;
    case K_RIGHT: if (s->cur < s->len) s->cur++; break;
    case K_OK: return true;
    default: type_char(s, k); break;
    }
    return false;
}

SearchOutcome search_update(Search *s, const Input *in, int *console, int *game)
{
    for (int i = 0; i < in->text_len; i++) {
        if (!s->naming) s->typed = true;
        type_char(s, in->text[i]);
    }

    if (in->pressed[BTN_SELECT] || in->pressed[BTN_MENU]) return SEARCH_CANCEL;
    bool go = in->pressed[BTN_START];

    if (s->typed) {
        /* a real keyboard: Up and Down pick a result */
        if (in->pressed[BTN_DOWN] && s->selected + 1 < s->hit_count) s->selected++;
        if (in->pressed[BTN_UP] && s->selected > 0) s->selected--;
        if (in->pressed[BTN_B]) {
            if (s->len == 0) return SEARCH_CANCEL;
            type_char(s, DEL);
        }
    } else if (s->in_results) {
        /* Up and Down through the results, A or START to go, B or Down
         * past the last one back to the keyboard */
        if (in->pressed[BTN_UP] && s->selected > 0) s->selected--;
        if (in->pressed[BTN_DOWN]) {
            if (s->selected + 1 < s->hit_count) s->selected++;
            else s->in_results = false;
        }
        if (in->pressed[BTN_B]) s->in_results = false;
        if (in->pressed[BTN_A]) go = true;
        if (s->hit_count == 0) s->in_results = false;
    } else {
        /* Onion's keyboard: wrapping at every edge, except that Up from
         * the top row goes into the results */
        if (in->pressed[BTN_UP]) {
            if (s->row == 0 && s->hit_count > 0) { s->in_results = true; s->selected = s->hit_count - 1; }
            else s->row = (s->row + ROW_COUNT - 1) % ROW_COUNT;
        }
        if (in->pressed[BTN_DOWN]) s->row = (s->row + 1) % ROW_COUNT;
        bool space = s->row == 4 && s->col >= 4 && s->col <= 7, ok = s->row == 4 && s->col >= 8;
        if (in->pressed[BTN_RIGHT]) s->col = space ? 8 : ok ? 0 : (s->col + 1) % COLS;
        if (in->pressed[BTN_LEFT]) s->col = space ? 3 : ok ? 7 : (s->col + COLS - 1) % COLS;
        if (in->pressed[BTN_A] && press_key(s, key_at(s, s->row, s->col))) go = true;
        if (in->pressed[BTN_X]) type_char(s, ' ');
        if (in->pressed[BTN_Y]) type_char(s, DEL);
        if (in->pressed[BTN_L1]) press_key(s, K_LEFT);
        if (in->pressed[BTN_R1]) press_key(s, K_RIGHT);
        if (in->pressed[BTN_L2]) press_shift(s);
        if (in->pressed[BTN_R2]) press_symbols(s);
        if (in->pressed[BTN_B]) return SEARCH_CANCEL;
    }

    if (go && s->naming) return SEARCH_GO;
    if (go && s->hit_count > 0) {
        *console = s->hits[s->selected].console;
        *game = s->hits[s->selected].game;
        return SEARCH_GO;
    }
    return SEARCH_STAY;
}

#define BONK_TIME 0.35
/* Beside the backpack (or tote bag), which shows the name as you type it. */
static void draw_naming(const Search *s)
{
    const ComputerColors *c = computer_colors();
    computer_window(8, 52, SCREEN_W - 16, 214, NULL);
    draw_text_now("Whose room is this?", FONT_MEDIUM, c->title, 28, 82);
    draw_text_now("Customize your experience!", FONT_SMALL, c->text, 28, 114);
    draw_text_now("Your name goes on the", FONT_SMALL, c->text, 28, 146);
    draw_text_now(desk_room == ROOM_MODERN ? "tote bag and the computer." : "backpack and the computer.", FONT_SMALL, c->text, 28, 170);
    draw_text_now("Up to 8 characters.", FONT_SMALL, c->quiet, 28, 202);
    draw_text_now(s->first ? "You can add it later in Setup." : "OK saves it.", FONT_SMALL, c->quiet, 28, 226);
    desk_name_preview(s->query, 344, 74, 264, 172, c->quiet);
}

void search_draw(Search *s)
{
    /* Query box with a magnifier, or a person when naming */
    const ComputerColors *look = computer_colors();
    int ty = computer_text_y();
    computer_screen(s->naming ? HEAD_NAME : HEAD_SEARCH, NULL);
    char line[80];
    bool caret = ((int)(platform_time() * 2)) % 2 == 0;
    if (s->len == 0) draw_text_now(s->naming ? "Type your name" : "Type part of a name", FONT_MEDIUM, look->input_quiet, SCREEN_TEXT_X, ty);
    else draw_text_now(s->query, FONT_MEDIUM, look->input, SCREEN_TEXT_X, ty);
    if (caret || s->len == 0) { /* a bar at the cursor */
        snprintf(line, sizeof line, "%.*s", s->cur, s->query);
        Text *before = text_render(line, FONT_MEDIUM, CREAM);
        int cx = 62 + (s->cur ? text_w(before) : 0);
        text_free(before);
        draw_rect(cx, ty - 2, 2, 24, look->input);
    }

    /* Results */
    int y = 64;
    if (s->naming)
        draw_naming(s);
    else if (s->len > 0 && s->hit_count == 0) draw_text_now("No games match", FONT_SMALL, look->quiet, 28, y + 8);
    for (int i = 0; i < s->hit_count; i++) {
        const SearchHit *h = &s->hits[i];
        const Console *c = &s->lib->consoles[h->console];
        const Game *g = &c->games[h->game];
        bool sel = i == s->selected; /* START goes here */
        computer_row(18, y, SCREEN_W - 36, 32, sel);
        if (h->thumb) draw_image(h->thumb, 30, y + 16 - image_h(h->thumb) / 2);
        else console_icon_draw(c->id, 42, console_icon_h(c->id) > 36 ? y + 28 : y + 30, console_icon_h(c->id) > 36 ? 0.5f : 1);
        Text *lab = text_render(c->label, FONT_SMALL, sel ? look->picked : look->value);
        int lw = text_w(lab);
        draw_text(lab, SCREEN_W - 28 - lw, y + 16 - text_h(lab) / 2 + 2);
        text_free(lab);
        Text *name = text_render(g->name, FONT_SMALL, sel ? look->picked : look->text);
        draw_text(name, 66, y + 16 - text_h(name) / 2 + 2);
        text_free(name);
        y += 38;
    }
    if (s->total > s->hit_count) {
        snprintf(line, sizeof line, "%d more. Keep typing to narrow it down.", s->total - s->hit_count);
        draw_text_now(line, FONT_SMALL, look->quiet, 24, 64 + 38 * SEARCH_MAX_RESULTS + 1);
    }

    /* On-screen keyboard */
    for (int r = 0; r < ROW_COUNT; r++) {
        for (int c = 0; c < COLS; c++) {
            char k = key_at(s, r, c);
            int span = 1;
            if (r == 4 && k == ' ') { if (c != 4) continue; span = 4; }
            if (r == 4 && k == K_OK) { if (c != 8) continue; span = 2; }
            char one[2] = {k, 0};
            const char *label = one;
            if (k == DEL) label = "Del";
            else if (k == K_SHIFT) label = s->shift == 2 ? "CAPS" : "Aa";
            else if (k == K_SYMBOLS) label = s->layer == 2 ? "abc" : "?#";
            else if (k == K_LEFT) label = "<";
            else if (k == K_RIGHT) label = ">";
            else if (k == ' ') label = "Space";
            else if (k == K_OK) label = "OK";
            bool on = !s->typed && !s->in_results && s->row == r && s->col >= c && s->col < c + span;
            bool lit = k == K_SHIFT && s->shift; /* shift is on: the key stays gold-edged */
            computer_key(KB_X + c * UNIT, KB_Y + r * (KEY_H + 4), span * UNIT - 6, KEY_H, label, on || lit,
                         k == s->bonk && platform_time() - s->bonk_at < BONK_TIME);
        }
    }

    const char *pad[] = {"A", "Type", "X", "Space", "Y", "Del", "L2", "Shift", "START", "Go", "B", "Close", NULL};
    const char *list[] = {"A", "Go", "UP", "Pick", "B", "Keyboard", NULL};
    const char *keys[] = {"UP", "Pick", "DOWN", "Pick", "ENTER", "Go", "ESC", "Close", NULL};
    if (s->naming) {
        pad[9] = "Save";
        if (s->first) pad[11] = "Skip";
        keys[0] = "ENTER"; keys[1] = "Save"; keys[2] = "ESC"; keys[3] = s->first ? "Skip" : "Close"; keys[4] = NULL;
    }
    computer_hints(s->typed ? keys : s->in_results ? list : pad);
}
