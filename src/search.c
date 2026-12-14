#include "search.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "character.h"
#include "style.h"

/* A QWERTY keyboard. Widths are in key units; offset shifts a row right. */
typedef struct { const char *label; char ch; float w; } Key;
typedef struct { float offset; int count; Key keys[11]; } KeyRow;

#define DEL '\b'
#define GO '\n'

static const KeyRow ROWS[] = {
    {0, 10, {{"1", '1', 1}, {"2", '2', 1}, {"3", '3', 1}, {"4", '4', 1}, {"5", '5', 1},
             {"6", '6', 1}, {"7", '7', 1}, {"8", '8', 1}, {"9", '9', 1}, {"0", '0', 1}}},
    {0, 10, {{"Q", 'q', 1}, {"W", 'w', 1}, {"E", 'e', 1}, {"R", 'r', 1}, {"T", 't', 1},
             {"Y", 'y', 1}, {"U", 'u', 1}, {"I", 'i', 1}, {"O", 'o', 1}, {"P", 'p', 1}}},
    {0.5f, 9, {{"A", 'a', 1}, {"S", 's', 1}, {"D", 'd', 1}, {"F", 'f', 1}, {"G", 'g', 1},
               {"H", 'h', 1}, {"J", 'j', 1}, {"K", 'k', 1}, {"L", 'l', 1}}},
    {0.5f, 8, {{"Z", 'z', 1}, {"X", 'x', 1}, {"C", 'c', 1}, {"V", 'v', 1}, {"B", 'b', 1},
               {"N", 'n', 1}, {"M", 'm', 1}, {"Del", DEL, 2}}},
    {0, 2, {{"Space", ' ', 6}, {"Go", GO, 4}}},
};
#define ROW_COUNT 5
#define UNIT 60
#define KEY_H 30
#define KB_X ((SCREEN_W - 10 * UNIT) / 2 + 3)
#define KB_Y 278

static float key_left(int row, int k)
{
    float x = ROWS[row].offset;
    for (int i = 0; i < k; i++) x += ROWS[row].keys[i].w;
    return x;
}

/* The key in another row closest to the middle of the current key. */
static int key_nearest(int from_row, int k, int to_row)
{
    float mid = key_left(from_row, k) + ROWS[from_row].keys[k].w / 2;
    int best = 0;
    float best_d = 1e9f;
    for (int i = 0; i < ROWS[to_row].count; i++) {
        float m = key_left(to_row, i) + ROWS[to_row].keys[i].w / 2;
        float d = m > mid ? m - mid : mid - m;
        if (d < best_d) { best_d = d; best = i; }
    }
    return best;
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
    if (!q[0]) return;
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
    s->row = 1; /* start on Q */
    platform_text_mode(true);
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
    s->len = (int)strlen(s->query);
    run_query(s);
}

static void type_char(Search *s, char c)
{
    if (c == DEL) {
        if (s->len > 0) s->query[--s->len] = 0;
    } else if (s->len < (int)sizeof s->query - 1) {
        s->query[s->len++] = c;
        s->query[s->len] = 0;
    }
    run_query(s);
}

SearchOutcome search_update(Search *s, const Input *in, int *console, int *game)
{
    for (int i = 0; i < in->text_len; i++) {
        s->typed = true;
        type_char(s, in->text[i]);
    }

    if (in->pressed[BTN_SELECT] || in->pressed[BTN_MENU]) return SEARCH_CANCEL;

    /* Picking a result */
    bool go = in->pressed[BTN_START];
    if (in->pressed[BTN_R1] || (s->typed && in->pressed[BTN_DOWN])) {
        if (s->selected + 1 < s->hit_count) s->selected++;
    } else if (in->pressed[BTN_L1] || (s->typed && in->pressed[BTN_UP])) {
        if (s->selected > 0) s->selected--;
    } else if (!s->typed) {
        /* Moving around the on-screen keyboard, wrapping at the edges */
        if (in->pressed[BTN_UP] || in->pressed[BTN_DOWN]) {
            int to = (s->row + (in->pressed[BTN_UP] ? ROW_COUNT - 1 : 1)) % ROW_COUNT;
            s->col = key_nearest(s->row, s->col, to);
            s->row = to;
        }
        int n = ROWS[s->row].count;
        if (in->pressed[BTN_LEFT]) s->col = (s->col + n - 1) % n;
        if (in->pressed[BTN_RIGHT]) s->col = (s->col + 1) % n;
    }

    if (in->pressed[BTN_A] && !s->typed) {
        char ch = ROWS[s->row].keys[s->col].ch;
        if (ch == GO) go = true;
        else type_char(s, ch);
    }
    if (in->pressed[BTN_B]) {
        if (s->len == 0) return SEARCH_CANCEL;
        type_char(s, DEL);
    }

    if (go && s->hit_count > 0) {
        *console = s->hits[s->selected].console;
        *game = s->hits[s->selected].game;
        return SEARCH_GO;
    }
    return SEARCH_STAY;
}

static void key_cell(int x, int y, int w, int h, const char *label, bool on)
{
    fill_round_rect(x - 2, y - 2, w + 4, h + 4, 7, on ? GOLD : OUTLINE);
    fill_round_rect(x, y, w, h, 5, on ? GOLD_LIGHT : PANEL_LIGHT);
    draw_rect(x + 4, y + h - 3, w - 8, 2, on ? GOLD : PANEL);
    Text *t = text_render(label, FONT_SMALL, on ? INK : CREAM);
    draw_text(t, x + w / 2 - text_w(t) / 2, y + h / 2 - text_h(t) / 2 + 2);
    text_free(t);
}

void search_draw(Search *s)
{
    draw_rect(0, 0, SCREEN_W, SCREEN_H, 0x1C1828);

    /* Query box with a magnifier */
    panel(16, 12, SCREEN_W - 32, 38, true);
    fill_ellipse(38, 29, 10, 10, OUTLINE);
    fill_ellipse(38, 29, 8, 8, ORANGE);
    fill_ellipse(38, 29, 5, 5, GLASS);
    for (int i = 0; i < 6; i++) draw_rect(44 + i, 35 + i, 4, 4, OUTLINE);
    char line[80];
    bool caret = ((int)(platform_time() * 2)) % 2 == 0;
    if (s->len == 0) {
        draw_text_now("Type part of a name", FONT_MEDIUM, 0x8A86A0, 62, 16);
    } else {
        snprintf(line, sizeof line, "%s%s", s->query, caret ? "_" : " ");
        draw_text_now(line, FONT_MEDIUM, CREAM, 62, 16);
    }

    /* Results */
    int y = 64;
    if (s->len > 0 && s->hit_count == 0) draw_text_now("No games match", FONT_SMALL, 0x9A96B0, 28, y + 8);
    for (int i = 0; i < s->hit_count; i++) {
        const SearchHit *h = &s->hits[i];
        const Console *c = &s->lib->consoles[h->console];
        const Game *g = &c->games[h->game];
        bool sel = i == s->selected;
        panel(18, y, SCREEN_W - 36, 32, sel);
        if (h->thumb) draw_image(h->thumb, 30, y + 16 - image_h(h->thumb) / 2);
        else console_icon_draw(c->id, 42, y + 30, 1);
        Text *lab = text_render(c->label, FONT_SMALL, sel ? GOLD_LIGHT : 0xB0ACC8);
        int lw = text_w(lab);
        draw_text(lab, SCREEN_W - 28 - lw, y + 16 - text_h(lab) / 2 + 2);
        text_free(lab);
        Text *name = text_render(g->name, FONT_SMALL, sel ? GOLD_LIGHT : CREAM);
        draw_text(name, 66, y + 16 - text_h(name) / 2 + 2);
        text_free(name);
        y += 38;
    }
    if (s->total > s->hit_count) {
        snprintf(line, sizeof line, "%d more. Keep typing to narrow it down.", s->total - s->hit_count);
        draw_text_now(line, FONT_SMALL, 0x8A86A0, 24, 64 + 38 * SEARCH_MAX_RESULTS + 1);
    }

    /* On-screen keyboard */
    for (int r = 0; r < ROW_COUNT; r++) {
        for (int k = 0; k < ROWS[r].count; k++) {
            const Key *key = &ROWS[r].keys[k];
            int x = KB_X + (int)(key_left(r, k) * UNIT);
            int w = (int)(key->w * UNIT) - 6;
            key_cell(x, KB_Y + r * (KEY_H + 4), w, KEY_H, key->label,
                     !s->typed && s->row == r && s->col == k);
        }
    }

    const char *pad[] = {"A", "Type", "B", "Delete", "L1/R1", "Pick", "START", "Go", "SELECT", "Close", NULL};
    const char *keys[] = {"UP", "Pick", "DOWN", "Pick", "ENTER", "Go", "ESC", "Close", NULL};
    hint_bar(s->typed ? keys : pad);
}
