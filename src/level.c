#include "level.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tuning.h"

#define PIPE_W 48
#define PIPE_H 40
#define STAND_H 56   /* post under each game's box art */
#define PLATE 0x1A1A24
#define POST 0x5A4636

/* ---- building ----------------------------------------------------------- */

static char *dup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *d = malloc(n);
    memcpy(d, s, n);
    return d;
}

static Spot *add_spot(Level *lv, SpotKind kind, int x)
{
    if (lv->spot_count == lv->spot_cap) {
        lv->spot_cap = lv->spot_cap ? lv->spot_cap * 2 : 64;
        lv->spots = realloc(lv->spots, sizeof(Spot) * (size_t)lv->spot_cap);
    }
    Spot *s = &lv->spots[lv->spot_count++];
    memset(s, 0, sizeof *s);
    s->kind = kind;
    s->x = x;
    s->console = s->game = -1;
    return s;
}

static void add_sign(Level *lv, int x, int w, const char *title, const char *line1, const char *line2)
{
    if (lv->sign_count >= LEVEL_MAX_SIGNS) return;
    Sign *s = &lv->signs[lv->sign_count++];
    s->x = x;
    s->w = w;
    snprintf(s->title, sizeof s->title, "%s", title ? title : "");
    snprintf(s->line1, sizeof s->line1, "%s", line1 ? line1 : "");
    snprintf(s->line2, sizeof s->line2, "%s", line2 ? line2 : "");
}

static int compare_int(const void *a, const void *b)
{
    return *(const int *)a - *(const int *)b;
}

static void finish(Level *lv)
{
    lv->stop_count = lv->spot_count;
    lv->stops = malloc(sizeof(int) * (size_t)(lv->spot_count ? lv->spot_count : 1));
    for (int i = 0; i < lv->spot_count; i++) lv->stops[i] = lv->spots[i].x;
    qsort(lv->stops, (size_t)lv->stop_count, sizeof(int), compare_int);
    player_place(&lv->player, (float)lv->start_x, lv->width);
    lv->focus = -1;
}

/* The first part of a folder path: "TinyBest/Action" -> "TinyBest". */
static void top_folder(const char *folder, char *out, size_t size)
{
    snprintf(out, size, "%s", folder);
    char *slash = strchr(out, '/');
    if (slash) *slash = 0;
}

static Theme cave_theme(Theme t)
{
    Theme c = t;
    c.sky_top = 0x120E18;
    c.sky_bottom = 0x2A2234;
    c.hills = 0x3A3046;
    c.ground = 0x4A3E52;
    c.ground_dark = 0x3A3042;
    return c;
}

void level_build_hub(Level *lv, const Library *lib)
{
    memset(lv, 0, sizeof *lv);
    lv->kind = LEVEL_HUB;
    lv->lib = lib;
    lv->console = -1;
    snprintf(lv->head_id, sizeof lv->head_id, "HUB");
    lv->theme = theme_for("HUB");
    snprintf(lv->title, sizeof lv->title, "FunyunOS");

    add_sign(lv, 30, 260, "FunyunOS", "Doors lead to consoles", "Select: search anywhere");
    lv->start_x = 230;
    lv->open_until = 290;
    Spot *tube = add_spot(lv, SPOT_TUBE, 340);
    snprintf(tube->label, sizeof tube->label, "Search");

    int x = 440;
    int recents = 0;
    for (int i = 0; i < lib->recent_count; i++) {
        if (lib->recents[i].console >= 0) recents++;
    }
    if (recents > 0) {
        add_sign(lv, x, 130, "Recent", "", "");
        x += 210;
        for (int i = 0; i < lib->recent_count; i++) {
            const Recent *r = &lib->recents[i];
            if (r->console < 0) continue;
            Spot *s = add_spot(lv, SPOT_GAME, x);
            s->console = r->console;
            s->game = r->game;
            x += GAME_SPACING;
        }
        x += 60;
    }

    add_sign(lv, x, 150, "Consoles", "", "");
    x += 240;
    for (int c = 0; c < lib->count; c++) {
        Spot *d = add_spot(lv, SPOT_DOOR, x);
        d->console = c;
        snprintf(d->label, sizeof d->label, "%s", lib->consoles[c].label);
        d->count = lib->consoles[c].count;
        x += 150;
    }
    lv->width = x + 160;
    finish(lv);
}

/* Splits the games (sorted) into letter sections. Games starting with a
 * number or symbol get a "0-9" section of their own. */
#define NO_SECTIONS_UP_TO 24 /* small levels just line their games up */
#define MIN_SECTION 10

static int make_sections(const Console *c, const int *games, int n, int starts[], char labels[][8])
{
    int count = 0, i = 0;
    if (n <= NO_SECTIONS_UP_TO) return 0;
    if (n > 0 && c->games[games[0]].sort_key == '#') {
        starts[count] = 0;
        snprintf(labels[count++], 8, "0-9");
        while (i < n && c->games[games[i]].sort_key == '#') i++;
    }
    int letters = n - i;
    int target = (letters + TARGET_SECTIONS - 1) / TARGET_SECTIONS;
    if (target < MIN_SECTION) target = MIN_SECTION;
    while (i < n && count < LEVEL_MAX_SECTIONS) {
        starts[count] = i;
        char first = c->games[games[i]].sort_key, last = first;
        int k = 0;
        while (i < n) {
            char key = c->games[games[i]].sort_key;
            if (key != last && k >= target) break;
            last = key;
            i++;
            k++;
        }
        if (count == LEVEL_MAX_SECTIONS - 1 && i < n) {
            last = c->games[games[n - 1]].sort_key;
            i = n;
        }
        if (first == last) snprintf(labels[count], 8, "%c", first);
        else snprintf(labels[count], 8, "%c-%c", first, last);
        count++;
    }
    return count;
}

void level_build_world(Level *lv, const Library *lib, int console, const char *folder)
{
    memset(lv, 0, sizeof *lv);
    const Console *c = &lib->consoles[console];
    lv->kind = folder ? LEVEL_CAVE : LEVEL_WORLD;
    lv->lib = lib;
    lv->console = console;
    lv->folder = folder ? dup(folder) : NULL;
    snprintf(lv->head_id, sizeof lv->head_id, "%s", c->id);
    lv->theme = folder ? cave_theme(theme_for(c->id)) : theme_for(c->id);
    if (folder) snprintf(lv->title, sizeof lv->title, "%s / %s", c->label, folder);
    else snprintf(lv->title, sizeof lv->title, "%s", c->label);

    /* Which games live in this level, and which subfolders get doors. */
    int *games = malloc(sizeof(int) * (size_t)(c->count ? c->count : 1));
    int n = 0;
    char folders[32][64];
    int folder_counts[32] = {0};
    int folder_count = 0;
    for (int g = 0; g < c->count; g++) {
        const char *f = c->games[g].folder;
        char top[64] = "";
        if (f) top_folder(f, top, sizeof top);
        if (folder) {
            if (f && !strcmp(top, folder)) games[n++] = g;
            continue;
        }
        if (!f) { games[n++] = g; continue; }
        int k = 0;
        while (k < folder_count && strcmp(folders[k], top)) k++;
        if (k == folder_count && folder_count < 32) {
            snprintf(folders[folder_count], 64, "%s", top);
            folder_count++;
        }
        if (k < 32) folder_counts[k]++;
    }

    char line[64];
    snprintf(line, sizeof line, "%d games", folder ? n : c->count);
    add_sign(lv, 30, 250, folder ? folder : c->label, line,
             folder ? "B: back outside" : (folder_count ? "Pipes: letters. Doors: folders" : "Pipes go to letters"));
    lv->start_x = 230;
    lv->open_until = 290;
    Spot *tube = add_spot(lv, SPOT_TUBE, 340);
    snprintf(tube->label, sizeof tube->label, "Search");

    int starts[LEVEL_MAX_SECTIONS];
    char labels[LEVEL_MAX_SECTIONS][8];
    int sections = make_sections(c, games, n, starts, labels);

    /* Lobby: a pipe per section, then a door per subfolder */
    int x = 470;
    int lobby_pipe[LEVEL_MAX_SECTIONS];
    for (int s = 0; s < sections; s++) {
        Spot *p = add_spot(lv, SPOT_PIPE, x);
        snprintf(p->label, sizeof p->label, "%s", labels[s]);
        lobby_pipe[s] = lv->spot_count - 1;
        x += 110;
    }
    if (folder_count) x += 40;
    for (int k = 0; k < folder_count; k++) {
        Spot *d = add_spot(lv, SPOT_DOOR, x);
        d->folder = dup(folders[k]);
        snprintf(d->label, sizeof d->label, "%s", folders[k]);
        d->count = folder_counts[k];
        x += 140;
    }
    x += 180;

    /* A small level: the games, straight after the lobby */
    if (sections == 0) {
        for (int i = 0; i < n; i++) {
            Spot *g = add_spot(lv, SPOT_GAME, x);
            g->console = console;
            g->game = games[i];
            x += GAME_SPACING;
        }
    }

    /* Sections of games */
    for (int s = 0; s < sections; s++) {
        int end = s + 1 < sections ? starts[s + 1] : n;
        lv->sections[lv->section_count].x = x;
        snprintf(lv->sections[lv->section_count].label, 8, "%s", labels[s]);
        lv->section_count++;
        add_sign(lv, x + 20, 100, labels[s], "", "");
        Spot *back = add_spot(lv, SPOT_PIPE, x + 170);
        back->is_return = true;
        snprintf(back->label, sizeof back->label, "Lobby");
        back->dest_x = lv->spots[lobby_pipe[s]].x;
        lv->spots[lobby_pipe[s]].dest_x = back->x;
        int gx = x + SECTION_GAP;
        for (int i = starts[s]; i < end; i++) {
            Spot *g = add_spot(lv, SPOT_GAME, gx);
            g->console = console;
            g->game = games[i];
            gx += GAME_SPACING;
        }
        x = gx;
    }
    lv->width = x + 200;
    free(games);
    finish(lv);
}

void level_free(Level *lv)
{
    for (int i = 0; i < lv->spot_count; i++) {
        image_free(lv->spots[i].art);
        text_free(lv->spots[i].title);
        free(lv->spots[i].folder);
    }
    free(lv->spots);
    free(lv->stops);
    free(lv->folder);
    memset(lv, 0, sizeof *lv);
}

/* ---- finding things ----------------------------------------------------- */

int level_find_game(const Level *lv, int console, int game)
{
    for (int i = 0; i < lv->spot_count; i++) {
        const Spot *s = &lv->spots[i];
        if (s->kind == SPOT_GAME && s->console == console && s->game == game) return i;
    }
    return -1;
}

int level_find_door(const Level *lv, int console, const char *folder)
{
    for (int i = 0; i < lv->spot_count; i++) {
        const Spot *s = &lv->spots[i];
        if (s->kind != SPOT_DOOR) continue;
        if (folder && s->folder && !strcmp(s->folder, folder)) return i;
        if (!folder && !s->folder && s->console == console) return i;
    }
    return -1;
}

void level_stand_at(Level *lv, int spot)
{
    if (spot < 0 || spot >= lv->spot_count) return;
    player_place(&lv->player, (float)lv->spots[spot].x, lv->width);
}

static int spot_near(const Level *lv, float x, float range)
{
    int best = -1;
    float best_d = range;
    for (int i = 0; i < lv->spot_count; i++) {
        float d = fabsf(lv->spots[i].x - x);
        if (d <= best_d) { best_d = d; best = i; }
    }
    return best;
}

static int section_at(const Level *lv, float x)
{
    int s = -1;
    for (int i = 0; i < lv->section_count; i++) {
        if (x >= lv->sections[i].x) s = i;
    }
    return s;
}

static int lobby_pipe_for(const Level *lv, int section)
{
    int n = 0;
    for (int i = 0; i < lv->spot_count; i++) {
        if (lv->spots[i].kind == SPOT_PIPE && !lv->spots[i].is_return) {
            if (n == section) return i;
            n++;
        }
    }
    return -1;
}

static int return_pipe_for(const Level *lv, int section)
{
    int n = 0;
    for (int i = 0; i < lv->spot_count; i++) {
        if (lv->spots[i].kind == SPOT_PIPE && lv->spots[i].is_return) {
            if (n == section) return i;
            n++;
        }
    }
    return -1;
}

/* ---- update ------------------------------------------------------------- */

Action level_update(Level *lv, const Input *in, float dt)
{
    Action act = {ACT_NONE, -1};
    Player *p = &lv->player;

    if (!player_busy(p)) {
        if (in->pressed[BTN_SELECT]) return (Action){ACT_SEARCH, -1};

        int sec = section_at(lv, p->x);
        if (in->pressed[BTN_R1] && lv->section_count > 0) {
            int next = sec + 1 < lv->section_count ? sec + 1 : sec;
            int pipe = return_pipe_for(lv, next);
            if (pipe >= 0) player_warp(p, (float)lv->spots[pipe].x, false);
            return act;
        }
        if (in->pressed[BTN_L1] && lv->section_count > 0) {
            if (sec > 0) player_warp(p, (float)lv->spots[return_pipe_for(lv, sec - 1)].x, false);
            else player_warp(p, (float)lv->start_x, false);
            return act;
        }
        if (in->pressed[BTN_B]) {
            if (sec >= 0) {
                player_warp(p, (float)lv->spots[lobby_pipe_for(lv, sec)].x, false);
                return act;
            }
            if (lv->kind != LEVEL_HUB) return (Action){ACT_BACK, -1};
        }

        int near = p->on_ground && fabsf(p->vx) < 120.0f ? spot_near(lv, p->x, FOCUS_RANGE) : -1;
        if (near >= 0) {
            Spot *s = &lv->spots[near];
            bool up = in->pressed[BTN_UP] || in->pressed[BTN_X];
            if (s->kind == SPOT_PIPE && in->pressed[BTN_DOWN]) {
                p->x = (float)s->x;
                player_warp(p, (float)s->dest_x, true);
                return act;
            }
            if (s->kind == SPOT_TUBE && (up || in->pressed[BTN_DOWN])) return (Action){ACT_SEARCH, near};
            if (s->kind == SPOT_GAME && up) return (Action){ACT_PLAY, near};
            if (s->kind == SPOT_DOOR && up) return (Action){ACT_DOOR, near};
        }
    }

    player_update(p, in, dt, lv->stops, lv->stop_count, lv->open_until);
    lv->focus = (!player_busy(p) && p->on_ground && fabsf(p->vx) < 120.0f) ? spot_near(lv, p->x, FOCUS_RANGE) : -1;
    return act;
}

/* ---- drawing ------------------------------------------------------------ */

static Color mix(Color a, Color b, float t)
{
    int r = (int)(((a >> 16) & 0xff) * (1 - t) + ((b >> 16) & 0xff) * t);
    int g = (int)(((a >> 8) & 0xff) * (1 - t) + ((b >> 8) & 0xff) * t);
    int bl = (int)((a & 0xff) * (1 - t) + (b & 0xff) * t);
    return (Color)((r << 16) | (g << 8) | bl);
}

/* Centred text on a rounded plate. */
static void plate(const char *s, FontSize size, Color fg, Color bg, int cx, int y)
{
    Text *t = text_render(s, size, fg);
    if (!t) return;
    fill_round_rect(cx - text_w(t) / 2 - 7, y - 2, text_w(t) + 14, text_h(t) + 4, 5, bg);
    draw_text(t, cx - text_w(t) / 2, y);
    text_free(t);
}

static void draw_background(const Level *lv)
{
    const Theme *t = &lv->theme;
    for (int i = 0; i < 12; i++) {
        draw_rect(0, i * 34, SCREEN_W, 34, mix(t->sky_top, t->sky_bottom, i / 11.0f));
    }
    int cam_far = (int)(lv->player.camera * 0.12f);
    if (lv->kind == LEVEL_CAVE) {
        /* Stalactites hanging from the ceiling */
        for (int i = -1; i < 12; i++) {
            int base = cam_far / 60 + i;
            int cx = base * 60 - cam_far;
            int len = 30 + (base * 37 % 50 + 50) % 50;
            for (int k = 0; k < len; k += 6) {
                int w = 22 - k * 20 / len;
                draw_rect(cx - w / 2, k, w, 6, t->hills);
            }
        }
    } else {
        for (int i = -1; i < 6; i++) {
            int base = (cam_far / 180) + i;
            int cx = base * 180 - cam_far + (base * 53 % 70);
            int cy = 60 + (base * 37 % 90 + 90) % 90;
            Color cloud = mix(t->sky_bottom, 0xFFFFFF, 0.65f);
            fill_ellipse(cx + 30, cy, 34, 11, cloud);
            fill_ellipse(cx + 22, cy - 8, 18, 12, cloud);
            fill_ellipse(cx + 42, cy - 5, 14, 9, cloud);
        }
    }
    int cam_mid = (int)(lv->player.camera * 0.35f);
    for (int col = -1; col < SCREEN_W / 16 + 2; col++) {
        int wx = (cam_mid / 16 + col);
        float h = 70 + 40 * sinf(wx * 0.11f) + 25 * sinf(wx * 0.37f + 1.3f);
        if (lv->kind == LEVEL_CAVE) h += 60;
        draw_rect(col * 16 - cam_mid % 16, GROUND_Y - (int)h, 16, (int)h, t->hills);
        draw_rect(col * 16 - cam_mid % 16, GROUND_Y - (int)h, 16, 4, mix(t->hills, 0xFFFFFF, 0.15f));
    }
}

static void draw_ground(const Level *lv)
{
    const Theme *t = &lv->theme;
    int cam = (int)lv->player.camera;
    draw_rect(0, GROUND_Y, SCREEN_W, SCREEN_H - GROUND_Y, t->ground);
    draw_rect(0, GROUND_Y, SCREEN_W, 6, mix(t->ground, 0xFFFFFF, 0.35f));
    int tile = 32;
    for (int i = -1; i < SCREEN_W / tile + 2; i++) {
        int wx = cam / tile + i;
        if (wx % 2 == 0) continue;
        draw_rect(i * tile - cam % tile, GROUND_Y + 6, tile, 24, t->ground_dark);
        draw_rect(i * tile - cam % tile + tile / 2, GROUND_Y + 30, tile, 24, t->ground_dark);
    }
}

static void draw_sign(const Level *lv, const Sign *s, int sx)
{
    bool big = s->line1[0] || s->line2[0];
    int h = big ? 120 : 60;
    int top = GROUND_Y - (big ? 230 : 170);
    draw_rect(sx + 16, top + h, 8, GROUND_Y - top - h, POST);
    draw_rect(sx + s->w - 24, top + h, 8, GROUND_Y - top - h, POST);
    fill_round_rect(sx - 3, top - 3, s->w + 6, h + 6, 10, lv->theme.accent);
    fill_round_rect(sx, top, s->w, h, 8, PLATE);
    if (big) {
        draw_text_now(s->title, FONT_LARGE, 0xFFFFFF, sx + 16, top + 12);
        draw_text_now(s->line1, FONT_MEDIUM, 0xCCCCCC, sx + 16, top + 52);
        draw_text_now(s->line2, FONT_SMALL, 0xAAAAAA, sx + 16, top + 84);
    } else {
        Text *t = text_render(s->title, FONT_LARGE, 0xFFFFFF);
        draw_text(t, sx + s->w / 2 - text_w(t) / 2, top + h / 2 - text_h(t) / 2);
        text_free(t);
    }
}

#define PIPE_COLOR 0x5C7C9C
#define PIPE_LIGHT 0x8EAECC
#define PIPE_DARK 0x2E3E50

static void draw_pipe_body(int sx, bool lit)
{
    int top = GROUND_Y - PIPE_H;
    draw_rect(sx - PIPE_W / 2 - 2, top + 10, PIPE_W + 4, PIPE_H - 10, PIPE_DARK);
    draw_rect(sx - PIPE_W / 2, top + 12, PIPE_W, PIPE_H - 12, PIPE_COLOR);
    draw_rect(sx - PIPE_W / 2 + 6, top + 12, 6, PIPE_H - 12, PIPE_LIGHT);
    fill_round_rect(sx - PIPE_W / 2 - 7, top - 2, PIPE_W + 14, 18, 4, PIPE_DARK);
    fill_round_rect(sx - PIPE_W / 2 - 5, top, PIPE_W + 10, 14, 3, lit ? 0xF2C230 : PIPE_COLOR);
    draw_rect(sx - PIPE_W / 2 + 1, top + 2, 6, 10, lit ? 0xFFE58A : PIPE_LIGHT);
}

static void draw_pipe(const Spot *s, int sx, bool lit)
{
    draw_pipe_body(sx, lit);
    plate(s->label, FONT_MEDIUM, 0xFFFFFF, PLATE, sx, GROUND_Y - PIPE_H - 34);
}

static void draw_tube(int sx, bool lit, double t)
{
    int h = 120, w = 44, top = GROUND_Y - h;
    fill_round_rect(sx - w / 2 - 3, top - 3, w + 6, h + 6, 20, PIPE_DARK);
    fill_round_rect(sx - w / 2, top, w, h, 18, lit ? 0xBDF0FF : 0x8FD8F2);
    /* bubbles rising in the glass */
    for (int i = 0; i < 4; i++) {
        float y = fmodf((float)t * 40.0f + i * 30.0f, (float)(h - 30));
        fill_ellipse(sx - 8 + (i * 7) % 16, GROUND_Y - 14 - (int)y, 3, 3, 0xE8FBFF);
    }
    draw_rect(sx - w / 2 + 7, top + 16, 5, h - 30, 0xE8FBFF);
    fill_round_rect(sx - w / 2 - 6, GROUND_Y - 16, w + 12, 16, 3, 0xF07A2A);
    /* magnifying glass on top */
    int my = top - 26;
    fill_ellipse(sx, my, 15, 15, PIPE_DARK);
    fill_ellipse(sx, my, 11, 11, 0xF07A2A);
    fill_ellipse(sx, my, 7, 7, 0xBDF0FF);
    for (int i = 0; i < 8; i++) draw_rect(sx + 9 + i, my + 9 + i, 4, 4, PIPE_DARK);
    plate("Search", FONT_MEDIUM, 0xFFFFFF, PLATE, sx, top - 72);
}

static void draw_door(const Level *lv, const Spot *s, int sx, bool lit)
{
    char count[32];
    snprintf(count, sizeof count, "%d games", s->count);
    if (lv->kind == LEVEL_HUB) {
        Theme t = theme_for(lv->lib->consoles[s->console].id);
        int w = 76, h = 104, top = GROUND_Y - h;
        fill_round_rect(sx - w / 2 - 8, top - 8, w + 16, h + 16, 30, lit ? 0xF2C230 : 0x3A2E26);
        draw_rect(sx - w / 2 - 8, GROUND_Y - 20, w + 16, 20, lit ? 0xF2C230 : 0x3A2E26);
        fill_round_rect(sx - w / 2, top, w, h, 26, t.sky_top);
        draw_rect(sx - w / 2, GROUND_Y - 30, w, 30, t.sky_top);
        /* the console's world, seen through the door */
        draw_rect(sx - w / 2, GROUND_Y - 26, w, 26, t.ground);
        fill_ellipse(sx - 14, GROUND_Y - 30, 20, 12, t.hills);
        console_icon_draw(lv->lib->consoles[s->console].id, sx, top - 10, 1);
        plate(count, FONT_SMALL, 0xCCCCCC, PLATE, sx, top - 80);
        plate(s->label, FONT_MEDIUM, 0xFFFFFF, PLATE, sx, top - 110);
    } else {
        /* A cave mouth in the rock */
        int w = 70, h = 92, top = GROUND_Y - h;
        fill_ellipse(sx, top + 30, w / 2 + 20, 46, lit ? 0xF2C230 : 0x6A5A50);
        draw_rect(sx - w / 2 - 20, top + 30, w + 40, h - 30, lit ? 0xF2C230 : 0x6A5A50);
        fill_ellipse(sx, top + 30, w / 2, 32, 0x100C14);
        draw_rect(sx - w / 2, top + 30, w, h - 30, 0x100C14);
        for (int i = 0; i < 5; i++) fill_ellipse(sx - 40 + i * 20, top + 2 + (i % 2) * 6, 9, 7, 0x8A7A6E);
        plate(s->label, FONT_MEDIUM, 0xFFFFFF, PLATE, sx, top - 62);
        plate(count, FONT_SMALL, 0xCCCCCC, PLATE, sx, top - 34);
    }
}

static Text *render_fitted(const char *s, FontSize size, Color c, int max_w)
{
    Text *t = text_render(s, size, c);
    if (!t || text_w(t) <= max_w) return t;
    char buf[256];
    int len = (int)strlen(s);
    if (len > 200) len = 200;
    while (len > 1) {
        len--;
        while (len > 1 && s[len - 1] == ' ') len--;
        snprintf(buf, sizeof buf, "%.*s...", len, s);
        text_free(t);
        t = text_render(buf, size, c);
        if (!t || text_w(t) <= max_w) break;
    }
    return t;
}

static const Game *spot_game(const Level *lv, const Spot *s)
{
    return &lv->lib->consoles[s->console].games[s->game];
}

static void manage_assets(Level *lv)
{
    float cam = lv->player.camera;
    for (int i = 0; i < lv->spot_count; i++) {
        Spot *s = &lv->spots[i];
        if (s->kind != SPOT_GAME) continue;
        float x = (float)s->x;
        if (x >= cam - 500 && x <= cam + SCREEN_W + 500) {
            const Game *g = spot_game(lv, s);
            if (!s->art && !s->art_missing) {
                s->art = image_load_fit(g->img, ART_W, ART_H);
                if (!s->art) s->art_missing = true;
            }
            if (!s->title) s->title = render_fitted(g->name, FONT_SMALL, 0xFFFFFF, GAME_SPACING - 12);
        } else if (x < cam - 2000 || x > cam + SCREEN_W + 2000) {
            if (s->art) { image_free(s->art); s->art = NULL; }
            if (s->title) { text_free(s->title); s->title = NULL; }
        }
    }
}

static void draw_game(const Level *lv, const Spot *s, int sx, bool focused)
{
    int lift = focused ? 10 : 0;
    int art_top = GROUND_Y - STAND_H - ART_H - lift;
    Color frame = focused ? 0xF2C230 : PLATE;
    draw_rect(sx - 3, art_top + ART_H, 6, GROUND_Y - (art_top + ART_H), POST);
    fill_round_rect(sx - 14, GROUND_Y - 8, 28, 8, 3, POST);

    if (s->art) {
        int iw = image_w(s->art), ih = image_h(s->art);
        int iy = art_top + ART_H - ih;
        fill_round_rect(sx - iw / 2 - 4, iy - 4, iw + 8, ih + 8, 4, frame);
        draw_image(s->art, sx - iw / 2, iy);
    } else {
        /* No box art: a card in the console's colours with its head on it */
        const Console *c = &lv->lib->consoles[s->console];
        Theme t = theme_for(c->id);
        fill_round_rect(sx - ART_W / 2 - 4, art_top - 4, ART_W + 8, ART_H + 8, 4, frame);
        draw_rect(sx - ART_W / 2, art_top, ART_W, ART_H, t.sky_top);
        draw_rect(sx - ART_W / 2, art_top + ART_H - 22, ART_W, 22, t.ground);
        console_icon_draw(c->id, sx, art_top + ART_H - 26, 1);
    }

    if (s->title) {
        int tw = text_w(s->title), th = text_h(s->title);
        int ty = art_top - th - 10;
        fill_round_rect(sx - tw / 2 - 6, ty - 3, tw + 12, th + 6, 5, frame);
        draw_text(s->title, sx - tw / 2, ty);
    }
    if (spot_game(lv, s)->folder && lv->kind == LEVEL_HUB) {
        fill_ellipse(sx + ART_W / 2 - 4, art_top + 4, 5, 5, 0xD05A9A);
    }
}

static void draw_marker(int x, int top)
{
    int bob = (int)(4 * sinf((float)platform_time() * 8));
    top += bob;
    draw_rect(x - 9, top, 18, 6, 0xF2C230);
    draw_rect(x - 5, top - 6, 10, 6, 0xF2C230);
    draw_rect(x - 1, top - 10, 2, 4, 0xF2C230);
}

static void draw_top_bar(const Level *lv)
{
    draw_rect(0, 0, SCREEN_W, 44, PLATE);
    draw_rect(0, 44, SCREEN_W, 3, lv->theme.accent);
    if (lv->focus >= 0) {
        const Spot *s = &lv->spots[lv->focus];
        char line[160];
        const char *action = "";
        switch (s->kind) {
        case SPOT_GAME: {
            const Game *g = spot_game(lv, s);
            if (lv->kind == LEVEL_HUB) snprintf(line, sizeof line, "%s  (%s)", g->name, lv->lib->consoles[s->console].label);
            else snprintf(line, sizeof line, "%s", g->name);
            action = "Up: play";
            break;
        }
        case SPOT_PIPE:
            if (s->is_return) snprintf(line, sizeof line, "Pipe back to the lobby");
            else snprintf(line, sizeof line, "Pipe to %s", s->label);
            action = "Down: go";
            break;
        case SPOT_DOOR:
            snprintf(line, sizeof line, "%s  (%d games)", s->label, s->count);
            action = "Up: enter";
            break;
        case SPOT_TUBE:
            snprintf(line, sizeof line, "Search every console");
            action = "Up: search";
            break;
        }
        Text *t = render_fitted(line, FONT_MEDIUM, 0xFFFFFF, SCREEN_W - 150);
        draw_text(t, 14, 12);
        text_free(t);
        Text *a = text_render(action, FONT_MEDIUM, 0xF2C230);
        draw_text(a, SCREEN_W - text_w(a) - 14, 12);
        text_free(a);
    } else {
        int sec = section_at(lv, lv->player.x);
        char line[160];
        if (sec >= 0) snprintf(line, sizeof line, "%s  /  %s", lv->title, lv->sections[sec].label);
        else if (lv->kind == LEVEL_HUB) snprintf(line, sizeof line, "FunyunOS");
        else snprintf(line, sizeof line, "%s  /  Lobby", lv->title);
        draw_text_now(line, FONT_MEDIUM, 0xFFFFFF, 14, 12);
        if (fabsf(lv->player.vx) > 1100) draw_text_now("BOOST", FONT_MEDIUM, 0xF07A2A, SCREEN_W - 94, 12);
    }
}

static void draw_hints(const Level *lv)
{
    draw_rect(0, SCREEN_H - 24, SCREEN_W, 24, PLATE);
    const char *h;
    if (lv->kind == LEVEL_HUB) h = "Run  A: jump  Up: play / enter  L2/R2: consoles  Select: search";
    else if (lv->section_count) h = "A: jump  Up: play  Down: pipe  L1/R1: section  L2/R2: console  B: back";
    else h = "Run  A: jump  Up: play / enter  L2/R2: console  B: back  Select: search";
    draw_text_now(h, FONT_SMALL, 0xAAAAAA, 12, SCREEN_H - 20);
}

void level_draw(Level *lv)
{
    manage_assets(lv);
    draw_background(lv);
    draw_ground(lv);

    int cam = (int)lv->player.camera;
    for (int i = 0; i < lv->sign_count; i++) {
        int sx = lv->signs[i].x - cam;
        if (sx > -lv->signs[i].w - 20 && sx < SCREEN_W + 20) draw_sign(lv, &lv->signs[i], sx);
    }

    double now = platform_time();
    for (int i = 0; i < lv->spot_count; i++) {
        const Spot *s = &lv->spots[i];
        int sx = s->x - cam;
        if (sx < -160 || sx > SCREEN_W + 160) continue;
        bool focused = i == lv->focus;
        switch (s->kind) {
        case SPOT_GAME: draw_game(lv, s, sx, focused); break;
        case SPOT_PIPE: draw_pipe(s, sx, focused); break;
        case SPOT_DOOR: draw_door(lv, s, sx, focused); break;
        case SPOT_TUBE: draw_tube(sx, focused, now); break;
        }
    }

    player_draw(&lv->player, lv->head_id, lv->theme.sky_bottom);
    if (player_sink(&lv->player) > 0) draw_pipe_body((int)lv->player.x - cam, false);

    if (lv->focus >= 0) {
        const Spot *s = &lv->spots[lv->focus];
        int top;
        switch (s->kind) {
        case SPOT_GAME: top = GROUND_Y - STAND_H - ART_H - 10 - 60; break;
        case SPOT_DOOR: top = GROUND_Y - (lv->kind == LEVEL_HUB ? 244 : 176); break;
        case SPOT_TUBE: top = GROUND_Y - 230; break;
        default: top = GROUND_Y - PIPE_H - 54; break;
        }
        draw_marker(s->x - cam, top);
    }

    draw_top_bar(lv);
    draw_hints(lv);
}
