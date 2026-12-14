#include "level.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "scenery.h"
#include "style.h"
#include "tuning.h"

#define PIPE_W 62
#define PIPE_H 56
#define PIPE_TOP (GROUND_Y - PIPE_H)
#define STAND_H 56   /* post under each game's box art */
#define LEDGE_STAND 46 /* on a ledge: a short post, so the art clears the character */
#define LEDGE_STEP 32 /* each recent game's platform is this much higher */
#define PLAYER_HEAD "MMP"

#define EXIT_PLAY 0.26f
#define EXIT_DOOR 0.36f

#define DIE_SIZE 40
#define DIE_BOTTOM (GROUND_Y - 122) /* a jump from under it hits it with the head */
#define DIE_ROLL 0.6f
#define HEAD_TOP 64                 /* from the feet to the top of the head */
#define DOOR_ICON 1.4f              /* size of the console on top of a door */
#define SIGN_ICON 1.6f              /* ... and on top of a world's sign */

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
    s->y = GROUND_Y;
    s->console = s->game = -1;
    return s;
}

static void add_platform(Level *lv, int x0, int x1, int y)
{
    if (lv->plat_count == lv->plat_cap) {
        lv->plat_cap = lv->plat_cap ? lv->plat_cap * 2 : 16;
        lv->plats = realloc(lv->plats, sizeof(Platform) * (size_t)lv->plat_cap);
    }
    lv->plats[lv->plat_count++] = (Platform){x0, x1, y};
}

/* The door back to the overworld, at the start of every world, cave and
 * the favorites room. You came in by a door, so you go out by one. */
static Spot *add_hub_door(Level *lv, int x)
{
    Spot *d = add_spot(lv, SPOT_HUB, x);
    snprintf(d->label, sizeof d->label, "Overworld");
    return d;
}

/* A pipe is something to stand on: jump onto it, then press Down. */
static Spot *add_pipe(Level *lv, int x)
{
    Spot *p = add_spot(lv, SPOT_PIPE, x);
    p->y = PIPE_TOP;
    add_platform(lv, x - PIPE_W / 2 - 5, x + PIPE_W / 2 + 5, PIPE_TOP);
    return p;
}

static Sign *new_sign(Level *lv, int x, int w, const char *title)
{
    if (lv->sign_count >= LEVEL_MAX_SIGNS) return NULL;
    Sign *s = &lv->signs[lv->sign_count++];
    memset(s, 0, sizeof *s);
    s->x = x;
    s->w = w;
    s->base = GROUND_Y;
    snprintf(s->title, sizeof s->title, "%s", title);
    return s;
}

/* A small name board, standing on the floor at base. */
static void add_small_sign(Level *lv, int x, int w, int base, const char *title)
{
    Sign *s = new_sign(lv, x, w, title);
    if (!s) return;
    s->small = true;
    s->base = base;
}

static void add_stat(Sign *s, IconId icon, const char *text, const char *extra)
{
    if (s->stat_count >= 4) return;
    Stat *st = &s->stats[s->stat_count++];
    st->icon = icon;
    snprintf(st->text, sizeof st->text, "%s", text);
    snprintf(st->extra, sizeof st->extra, "%s", extra ? extra : "");
}

/* 1000 -> "1,000" */
static void fmt_count(int n, char *out, size_t size)
{
    if (n >= 1000) snprintf(out, size, "%d,%03d", n / 1000, n % 1000);
    else snprintf(out, size, "%d", n);
}

/* Seconds -> "41h 20m", "334h", "35m" */
static void fmt_time(long secs, char *out, size_t size)
{
    long h = secs / 3600, m = (secs % 3600) / 60;
    if (h >= 100) snprintf(out, size, "%ldh", h);
    else if (h > 0) snprintf(out, size, "%ldh %ldm", h, m);
    else snprintf(out, size, "%ldm", m > 0 ? m : 1);
}

/* The numbers on a big sign: games (and consoles in the hub), then, when
 * Onion has recorded any play time, how many were played and for how long,
 * and the most played game. */
static void fill_stats(Sign *s, const Library *lib, int games, int consoles, int played, long secs,
                       const char *most)
{
    char a[24], b[16];
    fmt_count(games, a, sizeof a);
    add_stat(s, ICON_GAMES, a, NULL);
    if (consoles > 0) {
        snprintf(a, sizeof a, "%d", consoles);
        add_stat(s, ICON_CONSOLES, a, NULL);
    }
    if (!lib->has_play_data || played == 0) return;
    fmt_count(played, a, sizeof a);
    int pct = games > 0 ? (played * 100 + games / 2) / games : 0;
    if (pct == 0) snprintf(b, sizeof b, "<1%%");
    else snprintf(b, sizeof b, "%d%%", pct);
    add_stat(s, ICON_PLAYED, a, b);
    fmt_time(secs, a, sizeof a);
    add_stat(s, ICON_TIME, a, NULL);
    if (most) snprintf(s->most, sizeof s->most, "%s", most);
}

static void finish(Level *lv)
{
    /* Glide stops: every spot, plus the starting point */
    lv->stop_count = lv->spot_count + 1;
    lv->stops = malloc(sizeof(Stop) * (size_t)lv->stop_count);
    for (int i = 0; i < lv->spot_count; i++) lv->stops[i] = (Stop){lv->spots[i].x, lv->spots[i].y};
    lv->stops[lv->spot_count] = (Stop){lv->start_x, GROUND_Y};
    player_place(&lv->player, (float)lv->start_x, GROUND_Y, lv->width);
    lv->focus = -1;
    lv->exit_t = -1;
    lv->die_t = -1;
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
    c.scene = SCENE_PLAIN;
    c.sky_top = 0x120E18;
    c.sky_bottom = 0x2A2234;
    c.hills = 0x3A3046;
    c.ground = 0x5A4E62;
    c.ground_dark = 0x463C50;
    return c;
}

void level_build_hub(Level *lv, const Library *lib)
{
    memset(lv, 0, sizeof *lv);
    lv->kind = LEVEL_HUB;
    lv->lib = lib;
    lv->console = -1;
    snprintf(lv->head_id, sizeof lv->head_id, "%s", PLAYER_HEAD);
    lv->theme = theme_for("HUB");
    snprintf(lv->title, sizeof lv->title, "The RetrOverworld");

    lv->start_x = 110;
    add_spot(lv, SPOT_DIE, 210);
    Sign *sign = new_sign(lv, 290, 350, "The RetrOverworld");
    if (sign) {
        const char *most = lib->most_console >= 0 ? lib->consoles[lib->most_console].games[lib->most_game].name : NULL;
        fill_stats(sign, lib, lib->games, lib->count, lib->played, lib->play_time, most);
    }
    add_spot(lv, SPOT_SEARCH, 730);

    int x = 900;
    int shown = 0, favs = 0;
    for (int i = 0; i < lib->recent_count; i++) {
        if (lib->recents[i].console >= 0) shown++;
    }
    for (int i = 0; i < lib->favorite_count; i++) {
        if (lib->favorites[i].console >= 0) favs++;
    }
    if (favs > 0) {
        /* a tunnel to the favorites room: a door with no console */
        Spot *t = add_spot(lv, SPOT_DOOR, x);
        snprintf(t->label, sizeof t->label, "Favorites");
        t->count = favs;
        x += 220;
    }
    if (shown > 0) {
        add_small_sign(lv, x, 150, GROUND_Y, "Recent");
        x += 230;
        /* Each recent game on its own floating island, climbing like stairs */
        int floor_y = GROUND_Y;
        for (int i = 0; i < lib->recent_count; i++) {
            const Recent *r = &lib->recents[i];
            if (r->console < 0) continue;
            floor_y -= LEDGE_STEP;
            Spot *s = add_spot(lv, SPOT_GAME, x);
            s->console = r->console;
            s->game = r->game;
            s->y = floor_y;
            add_platform(lv, x - 50, x + 50, floor_y);
            x += 130;
        }
        x += 100;
    }

    add_small_sign(lv, x, 170, GROUND_Y, "Consoles");
    x += 300;
    for (int c = 0; c < lib->count; c++) {
        Spot *d = add_spot(lv, SPOT_DOOR, x);
        d->console = c;
        snprintf(d->label, sizeof d->label, "%s", lib->consoles[c].label);
        d->count = lib->consoles[c].count;
        x += 170;
    }
    lv->width = x + 120;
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
    snprintf(lv->head_id, sizeof lv->head_id, "%s", PLAYER_HEAD);
    lv->theme = folder ? cave_theme(theme_for(c->id)) : theme_for(c->id);
    if (folder) snprintf(lv->title, sizeof lv->title, "%s / %s", c->name, folder);
    else snprintf(lv->title, sizeof lv->title, "%s", c->name);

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

    /* Entrance: the door to the overworld, start, the die, the world's sign, search */
    add_hub_door(lv, 100);
    lv->start_x = 210;
    add_spot(lv, SPOT_DIE, 300);
    Sign *sign = new_sign(lv, 390, 300, folder ? folder : c->name);
    if (sign) {
        snprintf(sign->console_id, sizeof sign->console_id, "%s", c->id);
        if (!folder) {
            fill_stats(sign, lib, c->count, 0, c->played, c->play_time,
                       c->most_played >= 0 ? c->games[c->most_played].name : NULL);
        } else {
            int played = 0, best = -1;
            long secs = 0;
            for (int i = 0; i < n; i++) {
                int t = c->games[games[i]].play_time;
                if (t <= 0) continue;
                played++;
                secs += t;
                if (best < 0 || t > c->games[best].play_time) best = games[i];
            }
            fill_stats(sign, lib, n, 0, played, secs, best >= 0 ? c->games[best].name : NULL);
        }
    }
    add_spot(lv, SPOT_SEARCH, 780);

    int starts[LEVEL_MAX_SECTIONS];
    char labels[LEVEL_MAX_SECTIONS][8];
    int sections = make_sections(c, games, n, starts, labels);

    /* A pipe per section, then a door per subfolder */
    int x = 880;
    int entrance_pipe[LEVEL_MAX_SECTIONS];
    for (int s = 0; s < sections; s++) {
        Spot *p = add_pipe(lv, x);
        snprintf(p->label, sizeof p->label, "%s", labels[s]);
        entrance_pipe[s] = lv->spot_count - 1;
        x += 110;
    }
    if (folder_count) x += 80;
    for (int k = 0; k < folder_count; k++) {
        Spot *d = add_spot(lv, SPOT_DOOR, x);
        d->folder = dup(folders[k]);
        snprintf(d->label, sizeof d->label, "%s", folders[k]);
        d->count = folder_counts[k];
        x += 190;
    }
    x += 160;

    /* A small level: the games, straight after the entrance */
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
        /* the pipe back first, well clear of the first game, then the sign */
        Spot *back = add_pipe(lv, x + 60);
        back->is_return = true;
        snprintf(back->label, sizeof back->label, "Entrance");
        back->dest_x = lv->spots[entrance_pipe[s]].x;
        lv->spots[entrance_pipe[s]].dest_x = back->x;
        add_small_sign(lv, x + 120, 110, GROUND_Y, labels[s]);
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

void level_build_favorites(Level *lv, const Library *lib)
{
    memset(lv, 0, sizeof *lv);
    lv->kind = LEVEL_FAVORITES;
    lv->lib = lib;
    lv->console = -1;
    snprintf(lv->head_id, sizeof lv->head_id, "%s", PLAYER_HEAD);
    /* a warm cave, like a treasure room */
    lv->theme = (Theme){0x1A1220, 0x3E2A2E, 0x5A4430, 0x7A5A34, 0x5E4428, GOLD, SCENE_PLAIN};
    snprintf(lv->title, sizeof lv->title, "Favorites");

    add_hub_door(lv, 100);
    lv->start_x = 210;
    Sign *sign = new_sign(lv, 290, 300, "Favorites");
    int n = 0, played = 0, best_c = -1, best_g = -1;
    long secs = 0;
    for (int i = 0; i < lib->favorite_count; i++) {
        const Recent *r = &lib->favorites[i];
        if (r->console < 0) continue;
        n++;
        int t = lib->consoles[r->console].games[r->game].play_time;
        if (t > 0) {
            played++;
            secs += t;
            if (best_c < 0 || t > lib->consoles[best_c].games[best_g].play_time) { best_c = r->console; best_g = r->game; }
        }
    }
    if (sign) snprintf(sign->console_id, sizeof sign->console_id, "*");
    if (sign) fill_stats(sign, lib, n, 0, played, secs, best_c >= 0 ? lib->consoles[best_c].games[best_g].name : NULL);

    int x = 760;
    for (int i = 0; i < lib->favorite_count; i++) {
        const Recent *r = &lib->favorites[i];
        if (r->console < 0) continue;
        Spot *g = add_spot(lv, SPOT_GAME, x);
        g->console = r->console;
        g->game = r->game;
        x += GAME_SPACING;
    }
    lv->width = x + 200;
    finish(lv);
}

void level_free(Level *lv)
{
    for (int i = 0; i < lv->spot_count; i++) {
        image_free(lv->spots[i].art);
        text_free(lv->spots[i].title);
        text_free(lv->spots[i].title2);
        free(lv->spots[i].folder);
    }
    free(lv->spots);
    free(lv->stops);
    free(lv->plats);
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
    player_place(&lv->player, (float)lv->spots[spot].x, (float)lv->spots[spot].y, lv->width);
}

/* The closest spot on the floor at height y, within range. */
static int spot_near(const Level *lv, float x, float y, float range)
{
    int best = -1;
    float best_d = range;
    for (int i = 0; i < lv->spot_count; i++) {
        if (fabsf(lv->spots[i].y - y) > 2.0f) continue;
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

static int pipe_for(const Level *lv, int section, bool is_return)
{
    int n = 0;
    for (int i = 0; i < lv->spot_count; i++) {
        if (lv->spots[i].kind == SPOT_PIPE && lv->spots[i].is_return == is_return) {
            if (n == section) return i;
            n++;
        }
    }
    return -1;
}

/* ---- the search magnifier floats here ---------------------------------- */

static int magnifier_y(void)
{
    return GROUND_Y - 122 + (int)(5 * sinf((float)platform_time() * 3.0f));
}

/* ---- update ------------------------------------------------------------- */

static void start_exit(Level *lv, int spot, ActionKind act)
{
    lv->exit_t = 0;
    lv->exit_spot = spot;
    lv->exit_act = act;
    lv->exit_x0 = lv->player.x;
    lv->exit_y0 = lv->player.y;
    lv->player.vx = lv->player.vy = 0;
    lv->focus = spot;
}

static float exit_time(const Level *lv)
{
    switch (lv->exit_act) {
    case ACT_PLAY: return EXIT_PLAY;
    default: return EXIT_DOOR;
    }
}

/* Moves the player through the going-in animation. */
static void animate_exit(Level *lv)
{
    Player *p = &lv->player;
    const Spot *s = &lv->spots[lv->exit_spot];
    float u = lv->exit_t;
    p->on_ground = false;
    switch (lv->exit_act) {
    case ACT_PLAY: /* a happy hop on the spot */
        p->y = lv->exit_y0 - 160 * u * (1 - u);
        break;
    default:
        /* walk into the doorway */
        p->x = lv->exit_x0 + (s->x - lv->exit_x0) * fminf(1, u * 2);
        p->y = GROUND_Y;
        p->on_ground = true;
        break;
    }
    if (p->x > lv->exit_x0 + 1) p->facing = 1;
    if (p->x < lv->exit_x0 - 1) p->facing = -1;
}

Action level_update(Level *lv, const Input *in, float dt)
{
    Action act = {ACT_NONE, -1};
    Player *p = &lv->player;

    if (lv->exit_t >= 0) {
        lv->exit_t += dt / exit_time(lv);
        if (lv->exit_t >= 1) {
            lv->exit_t = 1;
            animate_exit(lv);
            lv->exit_t = -1;
            return (Action){lv->exit_act, lv->exit_spot};
        }
        animate_exit(lv);
        return act;
    }

    if (!player_busy(p)) {
        if (in->pressed[BTN_SELECT]) return (Action){ACT_SEARCH, -1};

        int sec = section_at(lv, p->x);
        if (in->pressed[BTN_R1] && lv->section_count > 0) {
            int next = sec + 1 < lv->section_count ? sec + 1 : sec;
            int pipe = pipe_for(lv, next, true);
            if (pipe >= 0) player_warp(p, (float)lv->spots[pipe].x, PIPE_TOP, false);
            return act;
        }
        if (in->pressed[BTN_L1] && lv->section_count > 0 && sec >= 0) {
            int pipe = sec > 0 ? pipe_for(lv, sec - 1, true) : pipe_for(lv, 0, false);
            if (pipe >= 0) player_warp(p, (float)lv->spots[pipe].x, PIPE_TOP, false);
            return act;
        }
        if (in->pressed[BTN_B]) {
            if (sec >= 0) {
                int pipe = pipe_for(lv, sec, false);
                if (pipe >= 0) player_warp(p, (float)lv->spots[pipe].x, PIPE_TOP, false);
                return act;
            }
            if (lv->kind != LEVEL_HUB) return (Action){ACT_BACK, -1};
        }

        int near = p->on_ground && fabsf(p->vx) < 120.0f ? spot_near(lv, p->x, p->y, FOCUS_RANGE) : -1;
        if (near >= 0) {
            Spot *s = &lv->spots[near];
            bool up = in->pressed[BTN_UP] || in->pressed[BTN_X];
            if (s->kind == SPOT_PIPE && in->pressed[BTN_DOWN]) {
                p->x = (float)s->x;
                player_warp(p, (float)s->dest_x, PIPE_TOP, true);
                return act;
            }
            if (s->kind == SPOT_GAME && up) { start_exit(lv, near, ACT_PLAY); return act; }
            if (s->kind == SPOT_DOOR && up) { start_exit(lv, near, ACT_DOOR); return act; }
            if (s->kind == SPOT_HUB && up) { start_exit(lv, near, ACT_HUB); return act; }
        }
    }

    player_update(p, in, dt, lv->stops, lv->stop_count, lv->plats, lv->plat_count);
    if (lv->to_hub && p->warp != WARP_SINK) {
        lv->to_hub = false;
        return (Action){ACT_HUB, -1};
    }

    /* The die block: hit it from below and it rolls, then picks a game */
    if (lv->die_t >= 0) {
        lv->die_t += dt / DIE_ROLL;
        if (lv->die_t >= 1) {
            lv->die_t = -1;
            return (Action){ACT_RANDOM, lv->die_spot};
        }
    } else if (!p->on_ground && p->vy < 0 && !player_busy(p)) {
        float head = p->y - HEAD_TOP;
        for (int i = 0; i < lv->spot_count; i++) {
            const Spot *s = &lv->spots[i];
            if (s->kind == SPOT_DIE && fabsf(p->x - s->x) < 30 && head <= DIE_BOTTOM && head > DIE_BOTTOM - 28) {
                p->vy = 120; /* bonk */
                lv->die_t = 0;
                lv->die_spot = i;
                break;
            }
        }
    }

    /* Jumping into the magnifier opens search */
    if (p->on_ground) lv->search_touched = false;
    if (!p->on_ground && !player_busy(p) && !lv->search_touched) {
        int my = magnifier_y();
        for (int i = 0; i < lv->spot_count; i++) {
            const Spot *s = &lv->spots[i];
            if (s->kind == SPOT_SEARCH && fabsf(p->x - s->x) < 26 && p->y - 64 < my + 14 && p->y > my) {
                lv->search_touched = true;
                if (p->vy < 0) p->vy = 0; /* bonk, then fall back down */
                return (Action){ACT_SEARCH, i};
            }
        }
    }

    lv->focus = (!player_busy(p) && p->on_ground && fabsf(p->vx) < 120.0f)
                    ? spot_near(lv, p->x, p->y, FOCUS_RANGE) : -1;
    return act;
}

/* ---- drawing: scenery ---------------------------------------------------- */

static void draw_background(const Level *lv)
{
    scenery_back(&lv->theme, lv->kind == LEVEL_CAVE || lv->kind == LEVEL_FAVORITES, lv->player.camera);
}

/* The ground between screen x0 and x1. */
static void draw_ground_span(const Level *lv, int x0, int x1)
{
    scenery_ground(&lv->theme, x0, x1, lv->player.camera);
}

/* ---- drawing: signs ---------------------------------------------------- */

static void post(int x, int top, int bottom)
{
    draw_rect(x - 2, top, 10, bottom - top, OUTLINE);
    draw_rect(x, top, 6, bottom - top, WOOD_DARK);
    draw_rect(x, top, 2, bottom - top, WOOD);
}

static void nail(int x, int y)
{
    draw_rect(x - 1, y - 1, 4, 4, OUTLINE);
    draw_rect(x, y, 2, 2, 0xC8C0B8);
}

/* Text that fits in max_w: the largest size that fits, then shortened. */
static Text *fit_text(const char *s, FontSize size, Color c, int max_w)
{
    for (int sz = size; sz >= FONT_SMALL; sz--) {
        Text *t = text_render(s, (FontSize)sz, c);
        if (!t || text_w(t) <= max_w || sz == FONT_SMALL) {
            if (!t || text_w(t) <= max_w) return t;
            /* still too wide at the smallest size: cut it with "..." */
            char buf[256];
            int len = (int)strlen(s);
            if (len > 200) len = 200;
            while (len > 1 && text_w(t) > max_w) {
                len--;
                while (len > 1 && s[len - 1] == ' ') len--;
                snprintf(buf, sizeof buf, "%.*s...", len, s);
                text_free(t);
                t = text_render(buf, FONT_SMALL, c);
            }
            return t;
        }
        text_free(t);
    }
    return NULL;
}

static void draw_sign(const Sign *s, int sx)
{
    if (s->small) {
        /* a small board on two posts */
        int top = s->base - 150, h = 52, w = s->w;
        post(sx + 16, top + h, s->base);
        post(sx + w - 22, top + h, s->base);
        box(sx, top, w, h, 4, WOOD);
        draw_rect(sx + 3, top + h / 2, w - 6, 2, WOOD_DARK);
        nail(sx + 6, top + 6);
        nail(sx + w - 8, top + 6);
        Text *t = fit_text(s->title, FONT_LARGE, CREAM, w - 24);
        draw_text(t, sx + w / 2 - text_w(t) / 2, top + h / 2 - text_h(t) / 2 + 3);
        text_free(t);
        return;
    }
    /* The big sign: title, then the stats two to a row with icons, then
     * the most played game. Numbers only; the icons say what they are. */
    Text *title = fit_text(s->title, FONT_LARGE, CREAM, s->w - 32);
    int rows = (s->stat_count + 1) / 2;
    int h = 12 + text_h(title) + 12 + rows * 32 + (s->most[0] ? 32 : 0) + 6;
    int top = GROUND_Y - 64 - h;
    post(sx + 22, top + h, GROUND_Y);
    post(sx + s->w - 28, top + h, GROUND_Y);
    box(sx, top, s->w, h, 4, WOOD);
    nail(sx + 6, top + 6);
    nail(sx + s->w - 8, top + 6);
    nail(sx + 6, top + h - 10);
    nail(sx + s->w - 8, top + h - 10);
    if (!strcmp(s->console_id, "*")) icon_draw(ICON_STAR, sx + s->w / 2 - 14, top - 14, 4);
    else if (s->console_id[0]) console_icon_draw(s->console_id, sx + s->w / 2, top + 2, SIGN_ICON);

    int y = top + 10;
    draw_text(title, sx + s->w / 2 - text_w(title) / 2, y);
    y += text_h(title) + 4;
    text_free(title);
    draw_rect(sx + 12, y, s->w - 24, 2, WOOD_DARK);
    y += 8;
    int col_w = (s->w - 32) / 2;
    for (int i = 0; i < s->stat_count; i++) {
        const Stat *st = &s->stats[i];
        int cx = sx + 18 + (i % 2) * col_w, cy = y + (i / 2) * 32 + 15;
        int iw = icon_draw((IconId)st->icon, cx, cy, 3);
        Text *t = text_render(st->text, FONT_MEDIUM, INK);
        int tx = cx + iw + 8;
        draw_text(t, tx, cy - text_h(t) / 2 + 2);
        tx += text_w(t) + 6;
        text_free(t);
        if (st->extra[0]) {
            Text *e = text_render(st->extra, FONT_SMALL, mix(WOOD_DARK, INK, 0.6f));
            draw_text(e, tx, cy - text_h(e) / 2 + 3);
            text_free(e);
        }
    }
    y += rows * 32;
    if (s->most[0]) {
        draw_rect(sx + 12, y, s->w - 24, 2, WOOD_DARK);
        int cy = y + 17;
        int iw = icon_draw(ICON_TROPHY, sx + 18, cy, 2);
        Text *t = fit_text(s->most, FONT_SMALL, INK, s->w - 36 - iw - 8);
        draw_text(t, sx + 18 + iw + 8, cy - text_h(t) / 2 + 2);
        text_free(t);
    }
}

/* ---- drawing: pipes, the tube, the magnifier ----------------------------- */

#define PIPE_COLOR 0x4F8FBF

static void draw_pipe_body(int sx)
{
    int top = PIPE_TOP;
    box(sx - PIPE_W / 2, top + 12, PIPE_W, PIPE_H - 12, 0, PIPE_COLOR);
    draw_rect(sx - PIPE_W / 2 + 6, top + 14, 6, PIPE_H - 16, lighter(PIPE_COLOR, 0.4f));
    draw_rect(sx + PIPE_W / 2 - 10, top + 14, 4, PIPE_H - 16, darker(PIPE_COLOR, 0.2f));
    box(sx - PIPE_W / 2 - 6, top, PIPE_W + 12, 14, 3, PIPE_COLOR);
    draw_rect(sx - PIPE_W / 2 - 1, top + 3, 6, 8, lighter(PIPE_COLOR, 0.45f));
}

static void draw_pipe(int sx)
{
    draw_pipe_body(sx);
    /* the dark opening, seen from above */
    draw_rect(sx - PIPE_W / 2, PIPE_TOP + 1, PIPE_W, 3, darker(PIPE_COLOR, 0.6f));
}

/* The label as a plaque on the pipe's front. Drawn after the player, so
 * standing on the pipe or in front of it never hides it. */
static void draw_pipe_plaque(const Spot *s, int sx, bool lit)
{
    plate(s->label, FONT_SMALL, sx, PIPE_TOP + 20, lit);
}

static void draw_magnifier(const Level *lv, int sx, bool lit)
{
    int cy = magnifier_y();
    /* a soft pulsing glow, blended toward the sky behind it */
    float pulse = 0.5f + 0.5f * sinf((float)platform_time() * 4.0f);
    Color sky = mix(lv->theme.sky_top, lv->theme.sky_bottom, (float)cy / GROUND_Y);
    int r = 34 + (int)(pulse * 4);
    fill_ellipse(sx, cy, r, r, mix(sky, GOLD_LIGHT, 0.22f));
    fill_ellipse(sx, cy, r - 7, r - 7, mix(sky, GOLD_LIGHT, 0.42f));
    fill_ellipse(sx, cy, r - 13, r - 13, mix(sky, GOLD_LIGHT, 0.65f));
    /* sparkles circling it */
    float a = (float)platform_time() * 1.6f;
    for (int k = 0; k < 3; k++) {
        int px = sx + (int)(cosf(a + k * 2.09f) * 46), py = cy + (int)(sinf(a + k * 2.09f) * 30);
        draw_rect(px - 1, py - 4, 2, 8, GOLD_LIGHT);
        draw_rect(px - 4, py - 1, 8, 2, GOLD_LIGHT);
    }
    float flap = sinf((float)platform_time() * 12.0f);
    /* wings: three feathers each side, flapping */
    for (int side = -1; side <= 1; side += 2) {
        for (int f = 0; f < 3; f++) {
            int lift = (int)(flap * (6 + f * 3));
            int fx = sx + side * (26 + f * 11);
            int fy = cy - 4 - f * 3 - lift;
            fill_ellipse(fx, fy, 13 - f, 8 - f, OUTLINE);
        }
        for (int f = 0; f < 3; f++) {
            int lift = (int)(flap * (6 + f * 3));
            int fx = sx + side * (26 + f * 11);
            int fy = cy - 4 - f * 3 - lift;
            fill_ellipse(fx, fy, 11 - f, 6 - f, f == 0 ? 0xFFFFFF : 0xE6ECFF);
        }
    }
    /* handle, then the lens */
    for (int i = 0; i < 14; i++) {
        draw_rect(sx + 10 + i, cy + 10 + i, 7, 7, OUTLINE);
    }
    for (int i = 0; i < 12; i++) draw_rect(sx + 12 + i, cy + 12 + i, 3, 3, WOOD_DARK);
    fill_ellipse(sx, cy, 20, 20, OUTLINE);
    fill_ellipse(sx, cy, 18, 18, lit ? GOLD : ORANGE);
    fill_ellipse(sx, cy, 13, 13, GLASS);
    fill_ellipse(sx - 4, cy - 5, 5, 4, GLASS_LIGHT);
    plate("Search", FONT_SMALL, sx, cy - 60, lit);
    /* a little shadow on the ground */
    fill_ellipse(sx, GROUND_Y + 2, 14, 3, darker(0x5DAA56, 0.3f));
}

/* ---- drawing: the die block ---------------------------------------------- */

static void draw_die(const Level *lv, int index, int sx, bool lit)
{
    bool rolling = lv->die_t >= 0 && lv->die_spot == index;
    int bump = rolling ? (int)(-12 * sinf(fminf(1, lv->die_t * 4) * 3.14159f)) : 0;
    int face = rolling ? 1 + (int)(platform_time() * 16) % 6 : 1 + (int)(platform_time() / 1.4) % 6;
    int x = sx - DIE_SIZE / 2, y = DIE_BOTTOM - DIE_SIZE + bump;
    fill_ellipse(sx, GROUND_Y + 2, 16, 3, darker(scenery_tint(lv->theme.ground), 0.3f));
    if (lit) fill_round_rect(x - 5, y - 5, DIE_SIZE + 10, DIE_SIZE + 10, 12, GOLD);
    box(x, y, DIE_SIZE, DIE_SIZE, 9, CREAM);
    /* pips on a 3x3 grid: bit k = cell k, row by row */
    static const int faces[7] = {0, 0x010, 0x101, 0x111, 0x145, 0x155, 0x16D};
    for (int k = 0; k < 9; k++) {
        if (!((faces[face] >> k) & 1)) continue;
        int px = sx + (k % 3 - 1) * 11, py = y + DIE_SIZE / 2 - 1 + (k / 3 - 1) * 11;
        fill_round_rect(px - 4, py - 4, 8, 8, 3, OUTLINE);
        fill_round_rect(px - 3, py - 3, 6, 6, 2, face == 1 ? 0xE04462 : 0x3A2A48);
    }
    plate("Random", FONT_SMALL, sx, y - 30, lit || rolling);
}

/* ---- drawing: doors --------------------------------------------------------- */

static void mini_world(int x, int y, int w, int h, const char *id)
{
    Theme t = theme_for(id);
    draw_rect(x, y, w, h, t.sky_top);
    draw_rect(x, y + h / 3, w, h / 3, t.sky_bottom);
    fill_ellipse(x + w / 3, y + h - h / 4, w / 3, h / 4, t.hills);
    draw_rect(x, y + h - h / 4, w, h / 4, t.ground);
    draw_rect(x, y + h - h / 4, w, 2, lighter(t.ground, 0.35f));
}

#define DOOR_W 30                  /* half the door's width */
#define DOOR_H 104                 /* height above the ground */
#define DOOR_TOP (GROUND_Y - DOOR_H)
#define DOOR_ARCH 30               /* height of the rounded top */
#define DOOR_LEAN 6                /* the top leans this far right of the bottom */
#define DOOR_FRAME 9
#define FRAME_WOOD 0x6A3E26
#define TUNNEL_TOP (GROUND_Y - 104)

static bool is_tunnel(const Level *lv, const Spot *s)
{
    return lv->kind == LEVEL_HUB && s->kind == SPOT_DOOR && s->console < 0;
}

/* The top of a door's frame, or of the tunnel's rock. */
static int spot_top(const Level *lv, const Spot *s)
{
    if (is_tunnel(lv, s)) return TUNNEL_TOP;
    return DOOR_TOP - DOOR_FRAME;
}

/* One row of the door's shape, grown by pad on every side: a rounded top,
 * a lean to the right and a slight bulge in the middle, so it's never quite
 * straight, like a cartoon castle door. */
static bool door_span(int sx, int y, int pad, int *l, int *r)
{
    int top = DOOR_TOP - pad;
    if (y < top || y >= GROUND_Y) return false;
    float t = (float)(y - DOOR_TOP) / (float)DOOR_H;
    if (t < 0) t = 0;
    float cx = (float)sx + DOOR_LEAN * (0.5f - t);
    float half = (float)(DOOR_W + pad) + 2.5f * sinf(3.14159f * t);
    int arch = DOOR_ARCH + pad;
    if (y < top + arch) {
        float d = (float)(top + arch - y) / (float)arch;
        half *= sqrtf(fmaxf(0.0f, 1.0f - d * d));
    }
    *l = (int)(cx - half);
    *r = (int)(cx + half);
    return *r > *l;
}

static void door_fill(int sx, int pad, Color c)
{
    for (int y = DOOR_TOP - pad; y < GROUND_Y; y += 2) {
        int l, r;
        if (door_span(sx, y, pad, &l, &r)) draw_rect(l, y, r - l, 2, c);
    }
}

/* The wooden door itself: planks that follow the bend, two black hinges
 * and a round gold knob. Hinged on the left; open: 0 shut .. 1 open. */
static void door_leaf(int sx, Color wood, float open)
{
    if (open >= 0.97f) return;
    Color groove = darker(wood, 0.35f), shine = lighter(wood, 0.25f);
    for (int y = DOOR_TOP; y < GROUND_Y; y += 2) {
        int l, r;
        if (!door_span(sx, y, 0, &l, &r)) continue;
        int w = (int)((float)(r - l) * (1 - open));
        if (w <= 0) continue;
        draw_rect(l, y, w, 2, wood);
        draw_rect(l, y, w < 4 ? w : 4, 2, shine);
        for (int k = 1; k < 4; k++) {
            int gx = l + (r - l) * k / 4;
            if (gx < l + w - 1) draw_rect(gx, y, 2, 2, groove);
        }
    }
    /* hinges */
    for (int k = 0; k < 2; k++) {
        int y = k == 0 ? DOOR_TOP + 34 : GROUND_Y - 26, l, r;
        if (!door_span(sx, y, 0, &l, &r)) continue;
        int w = (int)((float)(r - l) * (1 - open));
        int hw = w < 16 ? w : 16;
        draw_rect(l - 2, y, hw + 2, 7, OUTLINE);
        draw_rect(l, y + 2, hw - 2, 3, 0x5A5468);
    }
    /* knob */
    int ky = DOOR_TOP + 64, l, r;
    if (open < 0.4f && door_span(sx, ky, 0, &l, &r)) {
        int kx = l + (int)((float)(r - l) * (1 - open)) - 11;
        fill_ellipse(kx, ky, 5, 5, OUTLINE);
        fill_ellipse(kx, ky, 3, 3, GOLD);
        draw_rect(kx - 1, ky - 2, 2, 2, GOLD_LIGHT);
    }
}

/* A cartoon wooden door in a thick wooden frame. In the overworld it leads
 * to a console's world, which shows inside as it opens, and the console sits
 * on top. The door back to the overworld has a little house on top.
 * leaf_only: just the door (closing over the player). */
static void draw_door(const Level *lv, const Spot *s, int sx, bool lit, float open, bool leaf_only)
{
    bool hub = lv->kind == LEVEL_HUB;
    bool home = s->kind == SPOT_HUB;
    const char *id = hub ? lv->lib->consoles[s->console].id : NULL;
    Color wood = hub ? mix(0xB8783E, theme_for(id).accent, 0.18f) : home ? 0xC0703A : 0xB8783E;
    if (leaf_only) {
        door_leaf(sx, wood, open);
        return;
    }
    /* doorstep */
    box(sx - DOOR_W - DOOR_FRAME - 6, GROUND_Y - 6, 2 * (DOOR_W + DOOR_FRAME) + 12, 10, 2, 0x8A8494);
    if (lit) door_fill(sx, DOOR_FRAME + 6, GOLD);
    door_fill(sx, DOOR_FRAME + 2, OUTLINE);
    door_fill(sx, DOOR_FRAME, FRAME_WOOD);
    door_fill(sx, DOOR_FRAME - 3, lighter(FRAME_WOOD, 0.15f));
    door_fill(sx, 2, OUTLINE);
    door_fill(sx, 0, 0x14101A);
    if (hub && open > 0) mini_world(sx - DOOR_W + 6, DOOR_TOP + DOOR_ARCH, 2 * DOOR_W - 12, DOOR_H - DOOR_ARCH - 4, id);
    door_leaf(sx, wood, open);

    int top = spot_top(lv, s), cx = sx + DOOR_LEAN / 2, label_y = top - 40;
    if (home) {
        icon_draw(ICON_HOUSE, cx - 20, top - 19, 4);
        plate(s->label, FONT_MEDIUM, cx, top - 40 - 30, lit);
        return;
    }
    if (hub) {
        console_icon_draw(id, cx, top + 2, DOOR_ICON);
        label_y = top - (int)(DOOR_ICON * console_icon_h(id)) - 34;
    }
    char count[32];
    snprintf(count, sizeof count, "%d games", s->count);
    plate(count, FONT_SMALL, cx, label_y, lit);
    plate(s->label, FONT_MEDIUM, cx, label_y - 38, lit);
}

/* A round-topped shape: a circle of radius r on top of a rectangle down
 * to bottom. */
static void arch_shape(int cx, int cy, int r, int bottom, Color c)
{
    fill_ellipse(cx, cy, r, r, c);
    draw_rect(cx - r, cy, 2 * r + 1, bottom - cy, c);
}

/* The tunnel to the favorites room: a dark mouth in a rocky mound with a
 * gold star over it. dark_only: just the darkness (swallowing the player). */
static void draw_ground_span(const Level *lv, int x0, int x1);

static void draw_tunnel(const Level *lv, const Spot *s, int sx, bool lit, bool dark_only)
{
    int cy = GROUND_Y - 30, r = 30;
    if (!dark_only) {
        Color rock = scenery_tint(0x8A7E70), grass = scenery_tint(0x6CC04A);
        if (lit) fill_ellipse(sx, GROUND_Y, 104, 104, GOLD);
        fill_ellipse(sx, GROUND_Y, 102, 102, OUTLINE);
        fill_ellipse(sx, GROUND_Y, 100, 100, rock);
        fill_ellipse(sx + 30, GROUND_Y - 10, 60, 70, darker(rock, 0.1f));
        fill_ellipse(sx - 30, GROUND_Y - 62, 40, 20, lighter(rock, 0.12f));
        /* a few stones */
        static const int st[][3] = {{-74, -26, 12}, {56, -44, 10}, {-50, -66, 9}, {40, -76, 11}, {78, -14, 9}, {-82, -6, 8}};
        for (size_t k = 0; k < sizeof st / sizeof st[0]; k++) {
            int x = sx + st[k][0], y = GROUND_Y + st[k][1], w = st[k][2];
            fill_round_rect(x - 1, y - 1, w + 2, w * 2 / 3 + 2, 3, darker(rock, 0.35f));
            fill_round_rect(x, y, w, w * 2 / 3, 3, lighter(rock, 0.2f));
        }
        /* grass cap */
        fill_ellipse(sx, GROUND_Y - 96, 50, 9, OUTLINE);
        fill_ellipse(sx, GROUND_Y - 97, 48, 7, grass);
        draw_rect(sx - 32, GROUND_Y - 103, 64, 2, lighter(grass, 0.3f));
        /* the half below the ground isn't seen */
        draw_ground_span(lv, sx - 106, sx + 106);
        icon_draw(ICON_STAR, sx - 14, cy - r - 18, 4);
    }
    /* the mouth, darker further in */
    arch_shape(sx, cy, r + 2, GROUND_Y, OUTLINE);
    arch_shape(sx, cy, r, GROUND_Y, 0x3A2A30);
    arch_shape(sx, cy + 4, r - 6, GROUND_Y, 0x24181E);
    arch_shape(sx, cy + 8, r - 12, GROUND_Y, 0x120C10);
    if (dark_only) return;
    char count[32];
    snprintf(count, sizeof count, "%d games", s->count);
    int label_y = TUNNEL_TOP - 34;
    plate(count, FONT_SMALL, sx, label_y, lit);
    plate(s->label, FONT_MEDIUM, sx, label_y - 38, lit);
}

/* ---- drawing: games ------------------------------------------------------ */

static const Game *spot_game(const Level *lv, const Spot *s)
{
    return &lv->lib->consoles[s->console].games[s->game];
}

/* Splits a game's name over two lines that fit max_w. */
static void make_titles(Spot *s, const char *name, int max_w)
{
    Text *one = text_render(name, FONT_SMALL, CREAM);
    if (!one || text_w(one) <= max_w) { s->title = one; return; }
    text_free(one);
    /* the most words that fit on the first line */
    char first[128] = "";
    int len = (int)strlen(name), cut = 0;
    for (int i = 1; i <= len; i++) {
        if (name[i] == ' ' || name[i] == 0) {
            char buf[128];
            snprintf(buf, sizeof buf, "%.*s", i, name);
            Text *t = text_render(buf, FONT_SMALL, CREAM);
            bool fits = t && text_w(t) <= max_w;
            text_free(t);
            if (!fits) break;
            cut = i;
            snprintf(first, sizeof first, "%s", buf);
        }
    }
    if (cut == 0) { s->title = fit_text(name, FONT_SMALL, CREAM, max_w); return; }
    const char *rest = name + cut;
    while (*rest == ' ') rest++;
    s->title = text_render(first, FONT_SMALL, CREAM);
    s->title2 = fit_text(rest, FONT_SMALL, CREAM, max_w);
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
            if (!s->title) make_titles(s, g->name, GAME_SPACING - 16);
        } else if (x < cam - 2000 || x > cam + SCREEN_W + 2000) {
            if (s->art) { image_free(s->art); s->art = NULL; }
            text_free(s->title);
            text_free(s->title2);
            s->title = s->title2 = NULL;
        }
    }
}

/* A recent game's ledge: a small floating island, grass on top and a
 * rocky underside tapering to a point, with a couple of hanging vines. */
static void draw_ledge(const Level *lv, const Platform *pl, int cam)
{
    (void)lv;
    int x = pl->x0 - cam, w = pl->x1 - pl->x0, y = pl->y;
    Color rock = scenery_tint(0x8E8698), shade = scenery_tint(0x6C6478), light = scenery_tint(0xB4ACBE);
    Color soil = scenery_tint(0x8A5A34), grass = scenery_tint(0x6CC04A);
    /* the rock, in steps that narrow downwards */
    static const int inset[] = {2, 8, 16, 26, 38};
    for (int i = 4; i >= 0; i--) {
        int ry = y + 10 + i * 7, a = x + inset[i], b = w - 2 * inset[i];
        draw_rect(a - 2, ry, b + 4, 9, OUTLINE);
    }
    for (int i = 0; i < 5; i++) {
        int ry = y + 10 + i * 7, a = x + inset[i], b = w - 2 * inset[i];
        draw_rect(a, ry, b, 7, rock);
        draw_rect(a + b * 2 / 3, ry, b - b * 2 / 3, 7, shade);
        if (i < 3) draw_rect(a + 6 + i * 9, ry + 2, 6, 2, light);
    }
    draw_rect(x + 2, y + 8, w - 4, 5, soil);
    /* vines */
    for (int k = 0; k < 2; k++) {
        int vx = x + (k ? w - 30 : 22), len = k ? 16 : 24;
        draw_rect(vx, y + 12, 2, len, scenery_tint(0x3E8A3A));
        draw_rect(vx - 2, y + 12 + len / 2, 3, 3, grass);
        draw_rect(vx + 1, y + 12 + len - 3, 3, 3, grass);
    }
    /* grass on top, hanging a little over the edge */
    box(x - 2, y, w + 4, 10, 4, grass);
    for (int k = 4; k < w - 4; k += 10) draw_rect(x + k, y + 9, 4, 3, grass);
}

static void draw_game(const Level *lv, const Spot *s, int sx, bool focused, bool flash)
{
    bool ledge = s->y < GROUND_Y - 1;
    int lift = focused ? 8 : 0;
    int stand = ledge ? LEDGE_STAND : STAND_H;
    int art_bottom = s->y - stand - lift;
    post(sx - 3, art_bottom, s->y);
    box(sx - 14, s->y - 8, 28, 8, 2, WOOD_DARK);

    int iw = s->art ? image_w(s->art) : ART_W, ih = s->art ? image_h(s->art) : ART_H;
    int ix = sx - iw / 2, iy = art_bottom - ih;
    fill_round_rect(ix - 6, iy - 6, iw + 12, ih + 12, 5, OUTLINE);
    bool fav = spot_game(lv, s)->favorite;
    fill_round_rect(ix - 4, iy - 4, iw + 8, ih + 8, 4, focused ? (fav ? GOLD_LIGHT : GOLD) : (fav ? 0xD9A21E : PANEL));
    if (s->art) {
        draw_image(s->art, ix, iy);
    } else {
        /* No box art: a card in the console's colours with its head on it */
        const Console *c = &lv->lib->consoles[s->console];
        Theme t = theme_for(c->id);
        draw_rect(ix, iy, iw, ih, t.sky_top);
        draw_rect(ix, iy + ih - 22, iw, 22, t.ground);
        console_icon_draw(c->id, sx, iy + ih - 26, 1.0f);
    }
    if (flash && ((int)(platform_time() * 20)) % 2 == 0) draw_rect(ix, iy, iw, ih, 0xFFFFFF);
    if (fav) icon_draw(ICON_STAR, ix - 9, iy - 2, 2);

    if (s->title) {
        int w1 = text_w(s->title), w2 = s->title2 ? text_w(s->title2) : 0;
        int w = (w1 > w2 ? w1 : w2) + 12, th = text_h(s->title);
        int lines = s->title2 ? 2 : 1;
        int h = th * lines - (lines - 1) * 4 + 4;
        int ty = iy - h - 12;
        panel(sx - w / 2, ty, w, h, focused);
        draw_text(s->title, sx - w1 / 2, ty + 2);
        if (s->title2) draw_text(s->title2, sx - w2 / 2, ty + 2 + th - 4);
    }
    if (spot_game(lv, s)->folder && (lv->kind == LEVEL_HUB || lv->kind == LEVEL_FAVORITES)) {
        fill_ellipse(ix + iw - 2, iy + 2, 6, 6, OUTLINE);
        fill_ellipse(ix + iw - 2, iy + 2, 4, 4, 0xD05A9A);
    }
}

/* A bouncing arrow pointing down at the thing you can use */
static void draw_marker(int x, int bottom)
{
    int bob = (int)(4 * sinf((float)platform_time() * 8));
    int y = bottom - 16 + bob;
    for (int i = 0; i < 8; i++) {
        draw_rect(x - 9 + i, y + i - 1, 18 - 2 * i, 2, OUTLINE);
    }
    for (int i = 0; i < 7; i++) {
        draw_rect(x - 7 + i, y + i, 14 - 2 * i, 1, GOLD);
    }
}

/* ---- drawing: the HUD ------------------------------------------------------ */

static void draw_top_left(const Level *lv)
{
    char line[160];
    if (lv->focus >= 0) {
        const Spot *s = &lv->spots[lv->focus];
        switch (s->kind) {
        case SPOT_GAME: {
            const Game *g = spot_game(lv, s);
            if (lv->kind == LEVEL_HUB || lv->kind == LEVEL_FAVORITES)
                snprintf(line, sizeof line, "%s (%s)", g->name, lv->lib->consoles[s->console].label);
            else snprintf(line, sizeof line, "%s", g->name);
            break;
        }
        case SPOT_PIPE:
            if (s->is_return) snprintf(line, sizeof line, "Pipe back to the entrance");
            else snprintf(line, sizeof line, "Pipe to %s", s->label);
            break;
        case SPOT_DOOR: snprintf(line, sizeof line, "%s", s->label); break;
        case SPOT_SEARCH: snprintf(line, sizeof line, "Jump into it to search"); break;
        case SPOT_HUB: snprintf(line, sizeof line, "Back to The RetrOverworld"); break;
        case SPOT_DIE:
            if (lv->kind == LEVEL_HUB) snprintf(line, sizeof line, "Random game from any console");
            else if (lv->kind == LEVEL_CAVE) snprintf(line, sizeof line, "Random game from %s", lv->folder);
            else snprintf(line, sizeof line, "Random %s game", lv->lib->consoles[lv->console].name);
            break;
        }
    } else {
        int sec = section_at(lv, lv->player.x);
        if (sec >= 0) snprintf(line, sizeof line, "%s / %s", lv->title, lv->sections[sec].label);
        else if (lv->kind == LEVEL_HUB || lv->kind == LEVEL_FAVORITES) snprintf(line, sizeof line, "%s", lv->title);
        else snprintf(line, sizeof line, "%s / Entrance", lv->title);
    }
    Text *t = fit_text(line, FONT_MEDIUM, CREAM, SCREEN_W - 170);
    panel(8, 8, text_w(t) + 16, 34, lv->focus >= 0);
    draw_text(t, 16, 25 - text_h(t) / 2 + 1);
    text_free(t);
}

static void draw_hints(const Level *lv)
{
    const char *hub[] = {"A", "Jump", "UP", "Go in", "L2/R2", "Consoles", "SELECT", "Search", NULL};
    const char *sections[] = {"A", "Jump", "UP", "Play", "DOWN", "Pipe", "L1/R1", "Section", "B", "Back", NULL};
    const char *entrance[] = {"A", "Jump", "UP", "Play", "DOWN", "Pipe", "B", "Back", "SELECT", "Search", NULL};
    const char *small[] = {"A", "Jump", "UP", "Play", "B", "Back", "L2/R2", "Consoles", NULL};
    if (lv->kind == LEVEL_HUB) hint_bar(hub);
    else if (section_at(lv, lv->player.x) >= 0) hint_bar(sections);
    else if (lv->section_count) hint_bar(entrance);
    else hint_bar(small);
}

void level_draw(Level *lv)
{
    manage_assets(lv);
    scenery_begin(&lv->theme, lv->kind == LEVEL_CAVE || lv->kind == LEVEL_FAVORITES);
    draw_background(lv);
    draw_ground_span(lv, 0, SCREEN_W);

    int cam = (int)lv->player.camera;
    for (int i = 0; i < lv->sign_count; i++) {
        int sx = lv->signs[i].x - cam;
        if (sx > -lv->signs[i].w - 40 && sx < SCREEN_W + 20) draw_sign(&lv->signs[i], sx);
    }
    if (lv->kind == LEVEL_HUB) {
        for (int i = 0; i < lv->plat_count; i++) draw_ledge(lv, &lv->plats[i], cam);
    }

    bool exiting = lv->exit_t >= 0;
    for (int i = 0; i < lv->spot_count; i++) {
        const Spot *s = &lv->spots[i];
        int sx = s->x - cam;
        if (sx < -160 || sx > SCREEN_W + 160) continue;
        bool focused = i == lv->focus;
        bool mine = exiting && i == lv->exit_spot;
        switch (s->kind) {
        case SPOT_GAME: draw_game(lv, s, sx, focused, mine && lv->exit_act == ACT_PLAY); break;
        case SPOT_PIPE: draw_pipe(sx); break;
        case SPOT_HUB:
        case SPOT_DOOR:
            if (is_tunnel(lv, s)) draw_tunnel(lv, s, sx, focused, false);
            else draw_door(lv, s, sx, focused, mine ? fminf(1, lv->exit_t * 3) : 0, false);
            break;
        case SPOT_SEARCH: draw_magnifier(lv, sx, focused); break;
        case SPOT_DIE: draw_die(lv, i, sx, focused); break;
        }
    }

    player_draw(&lv->player, lv->head_id, lv->theme.sky_bottom);

    /* Things drawn in front of the player while they go into them */
    int px = (int)lv->player.x - cam;
    if (player_sink(&lv->player) > 0) {
        draw_pipe_body(px);
        draw_ground_span(lv, px - PIPE_W, px + PIPE_W);
    }
    if (exiting) {
        const Spot *s = &lv->spots[lv->exit_spot];
        if (is_tunnel(lv, s)) {
            if (lv->exit_t > 0.6f) draw_tunnel(lv, s, s->x - cam, true, true);
        } else if ((s->kind == SPOT_DOOR || s->kind == SPOT_HUB) && lv->exit_t > 0.55f) {
            draw_door(lv, s, s->x - cam, true, 1 - (lv->exit_t - 0.55f) / 0.45f, true);
        }
    }
    for (int i = 0; i < lv->spot_count; i++) {
        const Spot *s = &lv->spots[i];
        int sx = s->x - cam;
        if (sx < -100 || sx > SCREEN_W + 100) continue;
        if (s->kind == SPOT_PIPE) draw_pipe_plaque(s, sx, i == lv->focus);
    }

    if (lv->focus >= 0 && !exiting) {
        const Spot *s = &lv->spots[lv->focus];
        int top = -1;
        switch (s->kind) {
        case SPOT_GAME: top = s->y - (s->y < GROUND_Y - 1 ? LEDGE_STAND : STAND_H) - ART_H - 8 - 62; break;
        case SPOT_DOOR:
            if (is_tunnel(lv, s)) top = TUNNEL_TOP - 34 - 52;
            else if (lv->kind == LEVEL_HUB)
                top = spot_top(lv, s) - (int)(DOOR_ICON * console_icon_h(lv->lib->consoles[s->console].id)) - 34 - 52;
            else top = spot_top(lv, s) - 92;
            break;
        case SPOT_HUB: top = spot_top(lv, s) - 40 - 30 - 52; break;
        default: break; /* pipes and search: no arrow */
        }
        if (top > 50) draw_marker(s->x - cam, top);
    }

    draw_top_left(lv);
    draw_hints(lv);
}
