#include "search.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "character.h"

#define COLS 10
#define ROWS 4
#define KEY_SPACE 6
#define KEY_DEL 7
#define KEY_GO 8 /* and 9 */

static const char *KEYS[ROWS] = {"ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ0123", "456789"};

#define PLATE 0x1A1A24
#define ACCENT 0xF2C230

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
    const char *hit = strstr(n, query);
    if (!hit) return -1;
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
        s->hits[i].thumb = image_load_fit(g->img, 26, 36);
    }
}

void search_open(Search *s, const Library *lib, int prefer_console)
{
    memset(s, 0, sizeof *s);
    s->lib = lib;
    s->prefer_console = prefer_console;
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
    if (c == '\b') {
        if (s->len > 0) s->query[--s->len] = 0;
    } else if (s->len < (int)sizeof s->query - 1) {
        s->query[s->len++] = c;
        s->query[s->len] = 0;
    }
    run_query(s);
}

static int row_len(int row) { return row == ROWS - 1 ? COLS : (int)strlen(KEYS[row]); }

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
        if (in->pressed[BTN_UP]) s->row = (s->row + ROWS - 1) % ROWS;
        if (in->pressed[BTN_DOWN]) s->row = (s->row + 1) % ROWS;
        if (in->pressed[BTN_LEFT]) s->col = (s->col + COLS - 1) % COLS;
        if (in->pressed[BTN_RIGHT]) s->col = (s->col + 1) % COLS;
        if (s->col >= row_len(s->row)) s->col = row_len(s->row) - 1;
    }

    if (in->pressed[BTN_A] && !s->typed) {
        if (s->row == ROWS - 1 && s->col >= KEY_SPACE) {
            if (s->col == KEY_SPACE) type_char(s, ' ');
            else if (s->col == KEY_DEL) type_char(s, '\b');
            else go = true;
        } else {
            type_char(s, (char)tolower((unsigned char)KEYS[s->row][s->col]));
        }
    }
    if (in->pressed[BTN_B]) {
        if (s->len == 0) return SEARCH_CANCEL;
        type_char(s, '\b');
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
    fill_round_rect(x, y, w, h, 6, on ? ACCENT : 0x34344A);
    Text *t = text_render(label, FONT_MEDIUM, on ? PLATE : 0xFFFFFF);
    draw_text(t, x + w / 2 - text_w(t) / 2, y + h / 2 - text_h(t) / 2);
    text_free(t);
}

void search_draw(Search *s)
{
    draw_rect(0, 0, SCREEN_W, SCREEN_H, 0x14141C);
    draw_rect(0, 0, SCREEN_W, 4, 0xF07A2A);

    /* Query box */
    fill_round_rect(20, 16, SCREEN_W - 40, 44, 8, 0x8FD8F2);
    fill_round_rect(23, 19, SCREEN_W - 46, 38, 6, PLATE);
    fill_ellipse(46, 37, 9, 9, 0xF07A2A);
    fill_ellipse(46, 37, 5, 5, PLATE);
    for (int i = 0; i < 5; i++) draw_rect(52 + i, 43 + i, 3, 3, 0xF07A2A);
    char line[80];
    bool caret = ((int)(platform_time() * 2)) % 2 == 0;
    snprintf(line, sizeof line, "%s%s", s->query, caret ? "_" : " ");
    if (s->len == 0) draw_text_now("Type part of a name", FONT_MEDIUM, 0x777788, 70, 27);
    else draw_text_now(line, FONT_MEDIUM, 0xFFFFFF, 70, 27);

    /* Results */
    int y = 72;
    if (s->len > 0 && s->hit_count == 0) draw_text_now("No games match", FONT_MEDIUM, 0x999999, 30, y + 10);
    for (int i = 0; i < s->hit_count; i++) {
        const SearchHit *h = &s->hits[i];
        const Console *c = &s->lib->consoles[h->console];
        const Game *g = &c->games[h->game];
        bool sel = i == s->selected;
        fill_round_rect(20, y, SCREEN_W - 40, 34, 6, sel ? ACCENT : 0x22222E);
        if (h->thumb) draw_image(h->thumb, 30, y + 17 - image_h(h->thumb) / 2);
        else console_icon_draw(c->id, 44, y + 29, 1);
        Text *name = text_render(g->name, FONT_MEDIUM, sel ? PLATE : 0xFFFFFF);
        draw_text(name, 74, y + 17 - text_h(name) / 2);
        text_free(name);
        Text *lab = text_render(c->label, FONT_SMALL, sel ? PLATE : 0xAAAAAA);
        draw_text(lab, SCREEN_W - 32 - text_w(lab), y + 17 - text_h(lab) / 2);
        text_free(lab);
        y += 38;
    }
    if (s->total > s->hit_count) {
        snprintf(line, sizeof line, "%d more. Keep typing to narrow it down.", s->total - s->hit_count);
        draw_text_now(line, FONT_SMALL, 0x888899, 24, 72 + 38 * SEARCH_MAX_RESULTS - 2);
    }

    /* On-screen keyboard */
    int ky = 318, kw = 56, kh = 30, gap = 4;
    int kx = (SCREEN_W - (COLS * kw + (COLS - 1) * gap)) / 2;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < (int)strlen(KEYS[r]); c++) {
            char lab[2] = {KEYS[r][c], 0};
            key_cell(kx + c * (kw + gap), ky + r * (kh + gap), kw, kh, lab, !s->typed && s->row == r && s->col == c);
        }
    }
    int r = ROWS - 1, x0 = kx + KEY_SPACE * (kw + gap), yy = ky + r * (kh + gap);
    bool on = !s->typed && s->row == r;
    key_cell(x0, yy, kw, kh, "Space", on && s->col == KEY_SPACE);
    key_cell(x0 + (kw + gap), yy, kw, kh, "Del", on && s->col == KEY_DEL);
    key_cell(x0 + 2 * (kw + gap), yy, kw * 2 + gap, kh, "Go", on && s->col >= KEY_GO);

    draw_rect(0, SCREEN_H - 24, SCREEN_W, 24, PLATE);
    draw_text_now(s->typed ? "Type  Up/Down: pick  Enter: go  Esc: close"
                           : "A: type  B: delete  L1/R1: pick  Start: go  Select: close",
                  FONT_SMALL, 0xAAAAAA, 12, SCREEN_H - 20);
}
