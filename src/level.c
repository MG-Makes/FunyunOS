#include "level.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "scenery.h"
#include "style.h"
#include "sound.h"
#include "sprites.h"
#include "tuning.h"

#define PIPE_W 72
#define PIPE_H 70
#define PIPE_TOP (GROUND_Y - PIPE_H)
/* Each section's pair of plugs (the entrance and the way back) share one
 * cable colour, so the colour tells you where it comes out. 20 colours,
 * ordered so neighbours differ, then they repeat. */
static const Color CABLE_COLORS[] = {
    0xD8504A, 0x4A80DC, 0xE8C23A, 0x8858CC, 0x58B45A, 0xEE8A3A, 0x48C8E8, 0xE466A6, 0xA8D048, 0x5864C8,
    0xF0A878, 0x38B4AC, 0xD058C8, 0xA8704A, 0x5AA0F0, 0x9C3A4A, 0x5CD0A0, 0xB070E0, 0x8890A0, 0x4A4658,
};
#define CABLE_COLOR_COUNT ((int)(sizeof CABLE_COLORS / sizeof CABLE_COLORS[0]))
static Color cable_color(int section) { return CABLE_COLORS[section % CABLE_COLOR_COUNT]; }

#define STAND_H 56   /* post under each game's box art */
/* the big game panel opens once you're slower than this (px/s), and grows
 * out of the game's sign in this many seconds */
#define CARD_OPEN_SPEED 40
#define CARD_GROW_TIME 0.16f
#define LEDGE_STAND 46 /* on a ledge: a short post, so the art clears the character */
#define LEDGE_STEP 32 /* each recent game's platform is this much higher */
#define PLAYER_HEAD "MMP"

#define EXIT_PLAY 0.26f
#define EXIT_DOOR 0.84f /* walk in 0.24 s, then a waddle with his back to you */

#define DIE_SIZE 40
#define DIE_ABOVE 122 /* the die's bottom, above its floor: a jump from under it hits it with the head */
#define DIE_ISLAND 150 /* the die's island, above the ground: needs a double jump to reach */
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
    lv->plats[lv->plat_count++] = (Platform){x0, x1, y, false};
}

static void add_island(Level *lv, int x0, int x1, int y)
{
    add_platform(lv, x0, x1, y);
    lv->plats[lv->plat_count - 1].island = true;
}

/* The die floats over a small island you have to double-jump onto, so a
 * random game takes a little effort. */
static void add_die(Level *lv, int x)
{
    int floor_y = GROUND_Y - DIE_ISLAND;
    add_island(lv, x - 55, x + 55, floor_y);
    Spot *d = add_spot(lv, SPOT_DIE, x);
    d->y = floor_y;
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
static Spot *add_pipe(Level *lv, int x, Color color)
{
    Spot *p = add_spot(lv, SPOT_PIPE, x);
    p->y = PIPE_TOP;
    p->color = color;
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
    lv->player.edge = (float)lv->edge;
    lv->player.home_x = (float)lv->start_x;
    lv->focus = -1;
    lv->exit_t = -1;
    lv->die_t = -1;
    lv->asking = false;
    lv->card_spot = -1;
}

/* A folder's name for doors and titles, without a last " (...)", which
 * usually repeats the console: "All but the Best (SNES)" -> "All but the
 * Best". Nested folders keep only their own name. */
static void folder_label(const char *folder, char *out, size_t size)
{
    const char *slash = strrchr(folder, '/');
    snprintf(out, size, "%s", slash ? slash + 1 : folder);
    size_t n = strlen(out);
    if (n > 2 && out[n - 1] == ')') {
        char *open = strrchr(out, '(');
        if (open && open > out + 1 && open[-1] == ' ') open[-1] = 0;
    }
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
    lv->theme = theme_for("HUB");
    snprintf(lv->title, sizeof lv->title, "The RetrOverworld");

    lv->start_x = 110;
    add_spot(lv, SPOT_SEARCH, 210);
    Sign *sign = new_sign(lv, 290, 350, "The RetrOverworld");
    if (sign) {
        const char *most = lib->most_console >= 0 ? lib->consoles[lib->most_console].games[lib->most_game].name : NULL;
        fill_stats(sign, lib, lib->games, lib->count, lib->played, lib->play_time, most);
    }
    add_die(lv, 740);

    int x = 900;
    int shown = 0, favs = 0;
    for (int i = 0; i < lib->recent_count; i++) {
        if (lib->recents[i].console >= 0) shown++;
    }
    for (int i = 0; i < lib->favorite_count; i++) {
        if (lib->favorites[i].console >= 0) favs++;
    }
    if (favs > 0) {
        /* a door to the favorites room: a door with no console */
        Spot *t = add_spot(lv, SPOT_DOOR, x);
        snprintf(t->label, sizeof t->label, "Favorites");
        t->count = favs;
        x += STEP_AFTER_DOOR;
    }
    if (shown > 0) {
        add_small_sign(lv, x, 210, GROUND_Y, "Recent games");
        x += 210 + STEP_AFTER_SIGN;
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
            add_island(lv, x - 50, x + 50, floor_y);
            x += STEP_ISLAND;
        }
        x += STEP_AFTER_DOOR - STEP_ISLAND;
    }

    add_small_sign(lv, x, 170, GROUND_Y, "Consoles");
    x += 170 + STEP_AFTER_SIGN;
    for (int c = 0; c < lib->count; c++) {
        Spot *d = add_spot(lv, SPOT_DOOR, x);
        d->console = c;
        snprintf(d->label, sizeof d->label, "%s", lib->consoles[c].label);
        d->count = lib->consoles[c].count;
        x += STEP_DOOR;
    }
    lv->edge = x - STEP_DOOR + DESK_PAST_DOOR;
    lv->width = lv->edge + 200; /* a bit of room beyond, to see the drop */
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
    lv->theme = folder ? cave_theme(theme_for(c->id)) : theme_for(c->id);
    if (folder) {
        char name[128];
        folder_label(folder, name, sizeof name);
        snprintf(lv->title, sizeof lv->title, "%s / %s", c->name, name);
    }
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
    add_spot(lv, SPOT_SEARCH, 300);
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
    add_die(lv, 790);

    int starts[LEVEL_MAX_SECTIONS];
    char labels[LEVEL_MAX_SECTIONS][8];
    int sections = make_sections(c, games, n, starts, labels);

    /* A pipe per section, then a door per subfolder */
    int x = 880;
    int entrance_pipe[LEVEL_MAX_SECTIONS];
    for (int s = 0; s < sections; s++) {
        Spot *p = add_pipe(lv, x, cable_color(s));
        snprintf(p->label, sizeof p->label, "%s", labels[s]);
        entrance_pipe[s] = lv->spot_count - 1;
        x += STEP_PIPE;
    }
    if (folder_count) x += STEP_DOOR - STEP_PIPE;
    for (int k = 0; k < folder_count; k++) {
        Spot *d = add_spot(lv, SPOT_DOOR, x);
        d->folder = dup(folders[k]);
        folder_label(folders[k], d->label, sizeof d->label);
        d->count = folder_counts[k];
        x += STEP_DOOR;
    }
    x += STEP_AFTER_DOOR;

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
        Spot *back = add_pipe(lv, x + 60, cable_color(s));
        back->is_return = true;
        snprintf(back->label, sizeof back->label, "HOME");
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

static void card_close(Level *lv);

void level_free(Level *lv)
{
    card_close(lv);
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
    lv->player.edge = (float)lv->edge;
    lv->player.home_x = (float)lv->start_x;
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
    if (act != ACT_PLAY) sound_play(SND_DOOR); /* a chosen game gets its own sound */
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
    case ACT_PLAY: /* a happy hop on the spot, with a cheer */
        p->y = lv->exit_y0 - 160 * u * (1 - u);
        p->force_anim = ANIM_CELEBRATE;
        p->force_frame = (int)(u * 6.99f);
        break;
    default:
        /* walk into the doorway */
        p->x = lv->exit_x0 + (s->x - lv->exit_x0) * fminf(1, u / 0.29f);
        p->y = GROUND_Y;
        p->on_ground = true;
        if (u < 0.29f) {
            p->force_anim = ANIM_WALK;
            p->force_frame = (int)(u * 70) % 12;
        } else { /* turned away, waddling into the warm light */
            p->force_anim = ANIM_DOORIN;
            p->force_frame = (int)((u - 0.29f) / 0.71f * 8.99f);
        }
        /* fade out from partway in, so he is gone by the time he reaches the back */
        {
            float f = (u - 0.4f) / 0.5f;
            p->fade = f <= 0 ? 255 : f >= 1 ? 0 : (int)(255 * (1 - f));
        }
        break;
    }
    if (p->x > lv->exit_x0 + 1) p->facing = 1;
    if (p->x < lv->exit_x0 - 1) p->facing = -1;
}

/* One of the recent games? */
static bool is_recent(const Library *lib, int console, int game)
{
    for (int i = 0; i < lib->recent_count; i++)
        if (lib->recents[i].console == console && lib->recents[i].game == game) return true;
    return false;
}

/* The die's pick: any game from everything (hub), this console (world) or
 * this subfolder (cave). Sets rand_console and rand_game, or -1. */
static void pick_random(Level *lv)
{
    const Library *lib = lv->lib;
    lv->rand_console = lv->rand_game = -1;
    if (lv->kind == LEVEL_HUB) {
        if (lib->games <= 0) return;
        int r = rand() % lib->games;
        for (int c = 0; c < lib->count && lv->rand_console < 0; c++) {
            if (r < lib->consoles[c].count) { lv->rand_console = c; lv->rand_game = r; }
            else r -= lib->consoles[c].count;
        }
        return;
    }
    const Console *c = &lib->consoles[lv->console];
    lv->rand_console = lv->console;
    if (lv->kind != LEVEL_CAVE) {
        lv->rand_game = c->count > 0 ? rand() % c->count : -1;
        return;
    }
    int n = 0;
    size_t len = strlen(lv->folder);
    for (int g = 0; g < c->count; g++) {
        const char *f = c->games[g].folder;
        if (!f || strncmp(f, lv->folder, len) || (f[len] && f[len] != '/')) continue;
        if (rand() % ++n == 0) lv->rand_game = g; /* each one equally likely */
    }
}

static void card_open(Level *lv, int spot);

Action level_update(Level *lv, const Input *in, float dt)
{
    if (fabsf(lv->player.vx) > 1 || !lv->player.on_ground) lv->still_t = 0;
    else if (lv->still_t < 100) lv->still_t += dt;

    /* the big panel: open once stopped at a game, closed on stepping off */
    int want = -1;
    SpotKind fk = lv->focus >= 0 ? lv->spots[lv->focus].kind : SPOT_PIPE;
    if ((fk == SPOT_GAME || fk == SPOT_DOOR || fk == SPOT_HUB) && lv->player.on_ground &&
        fabsf(lv->player.vx) < CARD_OPEN_SPEED && lv->exit_t < 0 && !lv->asking)
        want = lv->focus;
    if (want != lv->card_spot) {
        card_close(lv);
        if (want >= 0) card_open(lv, want);
    }
    if (lv->card_spot >= 0 && lv->card_t < 1) lv->card_t = fminf(1, lv->card_t + dt / CARD_GROW_TIME);
    Action act = {ACT_NONE, -1};
    Player *p = &lv->player;

    /* After the die: A (or Up or X) goes to a random game, B stays here.
     * The player still falls back onto the island meanwhile. */
    if (lv->asking) {
        lv->ask_t += dt;
        Input none;
        memset(&none, 0, sizeof none);
        player_update(p, &none, dt, lv->stops, lv->stop_count, lv->plats, lv->plat_count);
        if (lv->ask_t > 0.15f && (in->pressed[BTN_A] || in->pressed[BTN_UP] || in->pressed[BTN_X])) {
            lv->asking = false;
            return (Action){ACT_RANDOM, lv->die_spot};
        }
        if (in->pressed[BTN_B]) lv->asking = false;
        return act;
    }

    if (lv->exit_t >= 0) {
        lv->exit_t += dt / exit_time(lv);
        if (lv->exit_t >= 1) {
            lv->exit_t = 1;
            lv->player.force_anim = -1;
            lv->player.fade = 255;
            animate_exit(lv);
            lv->player.fade = 255;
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
            pick_random(lv);
            lv->asking = lv->rand_game >= 0; /* make sure before going anywhere */
            lv->ask_t = 0;
            sound_play(SND_OPEN);
        }
    } else if (!p->on_ground && p->vy < 0 && !player_busy(p)) {
        float head = p->y - HEAD_TOP;
        for (int i = 0; i < lv->spot_count; i++) {
            const Spot *s = &lv->spots[i];
            int bottom = s->y - DIE_ABOVE;
            if (s->kind == SPOT_DIE && fabsf(p->x - s->x) < 30 && head <= bottom && head > bottom - 28) {
                p->vy = 120; /* bonk */
                p->punch_t = 0.5f;
                lv->die_t = 0;
                sound_play(SND_DIE);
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

    int was = lv->focus;
    lv->focus = (!player_busy(p) && p->on_ground && fabsf(p->vx) < 120.0f)
                    ? spot_near(lv, p->x, p->y, FOCUS_RANGE) : -1;
    if (lv->focus >= 0 && lv->focus != was) sound_play(SND_TICK);
    return act;
}

/* ---- drawing: scenery ---------------------------------------------------- */

/* A trial of the desk overworld's background (design/theme/DESK_GUIDE.md), so
 * it can be felt while running. The pictures are only in the browser build;
 * without them the hub looks as before. Always daytime for now. */
/* The desk things (from D_GLOBE on) are listed left to right. */
enum {
    D_SKY, D_NEAR, D_WINDOW1, D_POSTER, D_WINDOW2,
    D_GLOBE, D_LAMP, D_CLOCK, D_BOOKS, D_COMICS, D_CARS, D_DINO, D_BAG, D_MITT, D_HOMEWORK, D_CASSETTE,
    D_COUNT
};

static const char *const DESK_FILES[D_COUNT] = {
    "/desk/sky.png",   "/desk/near.png",   "/desk/window1.png",  "/desk/poster.png", "/desk/window2.png",
    "/desk/globe.png", "/desk/lamp.png",   "/desk/clock.png",    "/desk/books.png",  "/desk/comics.png",
    "/desk/cars.png",  "/desk/dino.png",   "/desk/bag.png",      "/desk/mitt.png",   "/desk/homework.png",
    "/desk/cassette.png",
};
static Image *desk[D_COUNT];

static bool desk_hub(const Level *lv)
{
    static bool tried = false;
    if (lv->kind != LEVEL_HUB) return false;
    if (!tried) {
        tried = true;
        for (int i = 0; i < D_COUNT; i++) desk[i] = image_load(DESK_FILES[i]);
    }
    for (int i = 0; i < D_COUNT; i++)
        if (!desk[i]) return false;
    return true;
}

/* Striped wallpaper from screen y to y + h, between x0 and x1. The stripes
 * move with the wall ("off"). */
static void wallpaper(int off, int x0, int x1, int y, int h)
{
    if (x0 < 0) x0 = 0;
    if (x1 > SCREEN_W) x1 = SCREEN_W;
    if (x1 <= x0) return;
    draw_rect(x0, y, x1 - x0, h, 0xFFEED0);
    for (int x = off % 39 - 39; x < x1; x += 39) {
        int a = x < x0 ? x0 : x, b = x + 18 > x1 ? x1 : x + 18;
        if (b > a) draw_rect(a, y, b - a, h, 0xFFF3DB);
    }
}

/* How fast a layer scrolls, compared with the play plane. "slow" is what a long
 * hub gets. A short hub speeds up, up to "fast", so that "need" pixels of the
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

static int later(int a, int b) { return a > b ? a : b; }

static void draw_desk(const Level *lv)
{
    float cam = lv->player.camera;
    draw_image(desk[D_SKY], -(int)(cam * 0.01f), 0);
    draw_image(desk[D_NEAR], -(int)(cam * 0.03f), 0);

    /* the wall: one window at the start of the hub and one at the end */
    float speed = layer_speed(lv, 1100, 0.06f, 0.12f);
    int off = -(int)(cam * speed), span = layer_span(lv, speed);
    int x1 = 34, x2 = later(x1 + image_w(desk[D_WINDOW1]) + 300, span - image_w(desk[D_WINDOW2]) - 30);
    int poster = (x1 + image_w(desk[D_WINDOW1]) + x2 - image_w(desk[D_POSTER])) / 2;
    /* wallpaper everywhere except behind the windows' glass, where the sky shows */
    int g1 = off + x1 + 34, g2 = off + x2 + 22; /* each glass starts here and is 270 x 230 */
    wallpaper(off, 0, SCREEN_W, 0, 60);
    wallpaper(off, 0, g1, 60, 230);
    wallpaper(off, g1 + 270, g2, 60, 230);
    wallpaper(off, g2 + 270, SCREEN_W, 60, 230);
    wallpaper(off, 0, SCREEN_W, 290, SCREEN_H - 290); /* also seen past the desk's edge */
    draw_image(desk[D_WINDOW1], off + x1, 0);
    draw_image(desk[D_POSTER], off + poster, 0);
    draw_image(desk[D_WINDOW2], off + x2, 0);

    /* The desk things: always the same speed. A longer hub has room for more,
     * one at a time, in this order. They keep their places from left to right
     * and stand in three piles. */
    static const int order[] = {D_BAG,  D_MITT,   D_HOMEWORK, D_CASSETTE, D_DINO, D_CARS,
                                D_COMICS, D_GLOBE, D_LAMP,   D_BOOKS,    D_CLOCK};
    const int things = (int)(sizeof order / sizeof *order);
    speed = 0.13f;
    off = -(int)(cam * speed);
    const int first = 40, within = -40; /* things in a pile overlap a little */
    /* stop short of where the desk's edge is on screen at the far end */
    int room = layer_span(lv, speed) - 190 - first;
    bool shown[D_COUNT] = {false};
    int used = 0;
    for (int k = 0; k < things; k++) {
        int w = image_w(desk[order[k]]) + (k ? within : 0);
        if (k && used + w > room) break;
        shown[order[k]] = true;
        used += w;
    }
    /* what's left over goes between the piles */
    int piles = 0, last = -1;
    for (int i = D_GLOBE; i < D_COUNT; i++) {
        if (!shown[i]) continue;
        int pile = i <= D_BOOKS ? 0 : i <= D_DINO ? 1 : 2;
        if (pile != last) piles++;
        last = pile;
    }
    int spare = piles > 1 && room > used ? (room - used) / (piles - 1) : 0;
    int x = first;
    last = -1;
    for (int i = D_GLOBE; i < D_COUNT; i++) {
        if (!shown[i]) continue;
        int pile = i <= D_BOOKS ? 0 : i <= D_DINO ? 1 : 2;
        if (last >= 0 && pile != last) x += spare;
        draw_image(desk[i], off + x, 0);
        x += image_w(desk[i]) + within;
        last = pile;
    }
}

static void draw_background(const Level *lv)
{
    if (desk_hub(lv)) {
        draw_desk(lv);
        return;
    }
    scenery_back(&lv->theme, lv->kind == LEVEL_CAVE || lv->kind == LEVEL_FAVORITES, lv->player.camera);
}

/* The ground between screen x0 and x1. */
static void draw_ground_span(const Level *lv, int x0, int x1)
{
    if (desk_hub(lv)) { /* the desk top, up to its edge */
        int end = lv->edge + 16 - (int)lv->player.camera;
        if (end < x1) x1 = end;
        if (x1 <= x0) return;
        draw_rect(x0, GROUND_Y, x1 - x0, SCREEN_H - GROUND_Y, 0xCE8C5A);
        draw_rect(x0, GROUND_Y, x1 - x0, 20, 0xF6BE7C);
        draw_rect(x0, GROUND_Y, x1 - x0, 2, OUTLINE);
        draw_rect(x0, GROUND_Y + 20, x1 - x0, 2, 0x965E44);
        if (x1 == end) draw_rect(end - 4, GROUND_Y, 4, SCREEN_H - GROUND_Y, OUTLINE);
        return;
    }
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
    if (!strcmp(s->console_id, "*")) draw_star_cart(sx + s->w / 2, top + 2);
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

#define USB_SILVER 0xC6CEDC
#define USB_HOLE   0x2A2838
#define USB_INK    0x2A2838
#define USB_PLATE  0xFBECC8
#define USB_PLATE_SHADE 0xE4C990

/* A rectangle in plug pixels (2x2 screen pixels) around x = cx, from y0. */
static void pr(int cx, int y0, int x, int y, int w, int h, Color c)
{
    draw_rect(cx + x * 2, y0 + y * 2, w * 2, h * 2, c);
}

/* An outline rectangle with its four corners cut by one plug pixel. */
static void pr_round(int cx, int y0, int x, int y, int w, int h, Color c)
{
    pr(cx, y0, x + 1, y, w - 2, h, c);
    pr(cx, y0, x, y + 1, w, h - 2, c);
}

/* A USB-A plug standing in the ground, seen face on: silver shell with the
 * two ports, a plastic body in the cable's colour with the label on it, then
 * the cable going down. You stand on the top of the shell. */
static void draw_plug(int sx, Color col, const char *label, bool lit)
{
    int y0 = PIPE_TOP - 2;                       /* the shell's top outline */
    Color body = col, body_l = lighter(col, 0.28f), body_d = darker(col, 0.32f), body_h = lighter(col, 0.55f);
    Color cab = darker(col, 0.12f), cab_l = lighter(col, 0.3f);

    /* shell: 34 wide, 12 tall (outline included) */
    pr_round(sx, y0, -17, 0, 34, 12, OUTLINE);
    pr(sx, y0, -16, 1, 32, 10, USB_SILVER);
    pr(sx, y0, -16, 1, 32, 2, lighter(USB_SILVER, 0.6f));
    pr(sx, y0, 12, 3, 4, 8, darker(USB_SILVER, 0.25f));
    pr(sx, y0, -16, 10, 32, 1, darker(USB_SILVER, 0.25f));
    pr(sx, y0, -11, 4, 5, 4, USB_HOLE);
    pr(sx, y0, 6, 4, 5, 4, USB_HOLE);
    pr(sx, y0, -1, 9, 3, 1, USB_HOLE);

    /* plastic body, wider than the shell */
    int ot = 11;
    pr_round(sx, y0, -20, ot, 40, 16, OUTLINE);
    pr(sx, y0, -19, ot + 1, 38, 14, body);
    pr(sx, y0, -19, ot + 1, 4, 14, body_l);
    pr(sx, y0, -19, ot + 1, 38, 1, body_h);
    pr(sx, y0, 12, ot + 2, 7, 13, body_d);
    pr(sx, y0, -19, ot + 14, 38, 1, body_d);

    /* strain relief, then a short cable into the ground */
    int cable_top = 36 - 3;                      /* plug pixels below y0 */
    int relief_h = cable_top - (ot + 16);
    pr(sx, y0, -8, ot + 15, 16, cable_top - (ot + 15) + 1, OUTLINE);
    pr(sx, y0, -7, ot + 16, 14, relief_h, body);
    pr(sx, y0, -7, ot + 16, 3, relief_h, body_l);
    pr(sx, y0, 3, ot + 16, 4, relief_h, body_d);
    pr(sx, y0, -4, cable_top, 8, 3, OUTLINE);
    pr(sx, y0, -3, cable_top, 6, 3, cab);
    pr(sx, y0, -3, cable_top, 1, 3, cab_l);

    /* the label: a cream plate with dark letters, set into the body */
    Text *t = text_render(label, FONT_SMALL, USB_INK);
    if (t) {
        int tw = text_w(t), th = text_h(t);
        int fw = tw + 12 < 52 ? 52 : tw + 12;
        if (fw > 72) fw = 72;
        int fh = 20, fx = sx - fw / 2, fy = y0 + (ot + 3) * 2;
        int pad = (th - 9 * 2) / 2;              /* the text picture's own outline margin */
        draw_rect(fx - 2, fy - 2, fw + 4, fh + 4, OUTLINE);
        draw_rect(fx, fy, fw, fh, lit ? 0xFFE58A : USB_PLATE);
        draw_rect(fx, fy + fh - 2, fw, 2, lit ? 0xE8B84A : USB_PLATE_SHADE);
        draw_text(t, sx - tw / 2, fy + 2 - pad);   /* 2 px above and below the letters */
        text_free(t);
    }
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
    int floor_y = lv->spots[index].y;
    int x = sx - DIE_SIZE / 2, y = floor_y - DIE_ABOVE - DIE_SIZE + bump;
    fill_ellipse(sx, floor_y + 2, 16, 3, darker(scenery_tint(0x6CC04A), 0.3f));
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

/* ---- door styles ----
 * Every door is a cartoon wooden door, never quite straight. Its shape,
 * hinges, knob, boards and wood come from a hash of its name (the console
 * folder or subfolder), so each door always looks the same, and a row of
 * them doesn't repeat: 6 shapes x 4 hinges x 4 knobs x 4 boards x 6 woods. */
typedef enum { TOP_ROUND, TOP_POINTED, TOP_FLAT } DoorTop;
typedef enum { HINGE_SHORT, HINGE_STRAP, HINGE_BANDS, HINGE_ROUND } DoorHinge;
typedef enum { KNOB_ROUND, KNOB_RING, KNOB_LEVER, KNOB_KEYHOLE } DoorKnob;
typedef enum { BOARDS_UP, BOARDS_ACROSS, BOARDS_BRACE, BOARDS_WINDOW } DoorBoards;

typedef struct {
    int w, h, arch; /* half width, height, height of the top's curve */
    DoorTop top;
    int lean;       /* the top leans this far right of the bottom (or left, if negative) */
    float bulge;    /* how much wider it gets in the middle */
    DoorHinge hinge;
    DoorKnob knob;
    DoorBoards boards;
    Color wood;
} DoorStyle;

#define DOOR_FRAME 9
#define FRAME_WOOD 0x6A3E26

static const struct { int w, h, arch; DoorTop top; } DOOR_SHAPES[] = {
    {30, 104, 30, TOP_ROUND},   /* plain round top */
    {36, 94, 36, TOP_ROUND},    /* wide and squat */
    {25, 112, 25, TOP_ROUND},   /* tall and narrow */
    {30, 110, 46, TOP_POINTED}, /* pointed arch */
    {32, 100, 10, TOP_FLAT},    /* flat top, rounded corners */
    {31, 102, 20, TOP_ROUND},   /* low curve */
};
static const Color DOOR_WOODS[] = {0xB8783E, 0xC8904E, 0x9A5A32, 0xD0A060, 0x8A5A3A, 0xB06A48};

static unsigned door_hash(const char *s)
{
    unsigned h = 2166136261u;
    for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    return h ^ (h >> 15);
}

static DoorStyle door_style(const char *name, Color accent)
{
    unsigned h = door_hash(name);
    int k = (int)(h % 6u);
    DoorStyle d;
    d.w = DOOR_SHAPES[k].w;
    d.h = DOOR_SHAPES[k].h;
    d.arch = DOOR_SHAPES[k].arch;
    d.top = DOOR_SHAPES[k].top;
    d.lean = (int)((h >> 4) % 5u) * 3 - 6;
    if (d.lean == 0) d.lean = 3;
    d.bulge = (float)((h >> 8) % 3u) * 1.5f;
    d.hinge = (DoorHinge)((h >> 11) % 4u);
    d.knob = (DoorKnob)((h >> 14) % 4u);
    d.boards = (DoorBoards)((h >> 17) % 4u);
    d.wood = mix(DOOR_WOODS[(h >> 20) % 6u], accent, 0.2f);
    return d;
}

/* The styles for the special doors */
static DoorStyle home_style(void)
{
    return (DoorStyle){30, 104, 30, TOP_ROUND, 5, 2.5f, HINGE_SHORT, KNOB_ROUND, BOARDS_UP, 0xC0703A};
}

static DoorStyle favorites_style(void)
{
    return (DoorStyle){34, 104, 34, TOP_ROUND, -4, 2.0f, HINGE_STRAP, KNOB_RING, BOARDS_WINDOW, 0xD8A040};
}

static bool is_favorites(const Level *lv, const Spot *s)
{
    return lv->kind == LEVEL_HUB && s->kind == SPOT_DOOR && s->console < 0;
}

static DoorStyle style_of(const Level *lv, const Spot *s)
{
    if (s->kind == SPOT_HUB) {
        /* the way back out is the same door you came in by */
        if (lv->kind == LEVEL_FAVORITES) return favorites_style();
        if (lv->console >= 0) {
            const char *id = lv->lib->consoles[lv->console].id;
            return door_style(id, theme_for(id).accent);
        }
        return home_style();
    }
    if (is_favorites(lv, s)) return favorites_style();
    if (lv->kind == LEVEL_HUB) {
        const char *id = lv->lib->consoles[s->console].id;
        return door_style(id, theme_for(id).accent);
    }
    return door_style(s->label, WOOD);
}

/* The top of a door's frame. */
static int spot_top(const Level *lv, const Spot *s)
{
    DoorStyle d = style_of(lv, s);
    return GROUND_Y - d.h - DOOR_FRAME;
}

/* One row of the door's shape, grown by pad on every side: its top, a lean
 * and a slight bulge in the middle, so it's never quite straight. */
static bool door_span(const DoorStyle *d, int sx, int y, int pad, int *l, int *r)
{
    int door_top = GROUND_Y - d->h, top = door_top - pad;
    if (y < top || y >= GROUND_Y) return false;
    float t = (float)(y - door_top) / (float)d->h;
    if (t < 0) t = 0;
    float cx = (float)sx + (float)d->lean * (0.5f - t);
    float half = (float)(d->w + pad) + d->bulge * sinf(3.14159f * t);
    int arch = d->arch + pad;
    if (y < top + arch) {
        float u = (float)(top + arch - y) / (float)arch;
        if (d->top == TOP_POINTED) half *= 1.0f - u * sqrtf(u);
        else half *= sqrtf(fmaxf(0.0f, 1.0f - u * u));
    }
    *l = (int)(cx - half);
    *r = (int)(cx + half);
    return *r > *l;
}

static void door_fill(const DoorStyle *d, int sx, int pad, Color c)
{
    for (int y = GROUND_Y - d->h - pad; y < GROUND_Y; y += 2) {
        int l, r;
        if (door_span(d, sx, y, pad, &l, &r)) draw_rect(l, y, r - l, 2, c);
    }
}

/* The leaf's visible part of row y: hinged on the left, so it shrinks
 * towards the left as it opens. */
static bool leaf_span(const DoorStyle *d, int sx, int y, float open, int *l, int *w)
{
    int r;
    if (!door_span(d, sx, y, 0, l, &r)) return false;
    *w = (int)((float)(r - *l) * (1 - open));
    return *w > 0;
}

static void door_leaf(const DoorStyle *d, int sx, float open)
{
    if (open >= 0.97f) return;
    Color wood = d->wood, groove = darker(wood, 0.35f), shine = lighter(wood, 0.25f), brace = darker(wood, 0.15f);
    int door_top = GROUND_Y - d->h;
    int band1 = door_top + d->arch + 6, band2 = GROUND_Y - 26;
    for (int y = door_top; y < GROUND_Y; y += 2) {
        int l, w;
        if (!leaf_span(d, sx, y, open, &l, &w)) continue;
        int full = (int)((float)w / (1 - open + 0.0001f));
        draw_rect(l, y, w, 2, wood);
        draw_rect(l, y, w < 4 ? w : 4, 2, shine);
        if (d->boards == BOARDS_ACROSS) {
            if ((y - door_top) % 14 == 12) draw_rect(l, y, w, 2, groove);
        } else {
            for (int k = 1; k < 4; k++) {
                int gx = l + full * k / 4;
                if (gx < l + w - 1) draw_rect(gx, y, 2, 2, groove);
            }
        }
        if (d->boards == BOARDS_BRACE && y > band1 && y < band2) {
            /* a diagonal board between the two cross boards */
            float u = (float)(y - band1) / (float)(band2 - band1);
            int bx = l + 4 + (int)((float)(full - 14) * (1 - u));
            if (bx + 8 < l + w) {
                draw_rect(bx, y, 10, 2, brace);
                draw_rect(bx, y, 1, 2, groove);
                draw_rect(bx + 9, y, 1, 2, groove);
            }
        }
    }
    if (d->boards == BOARDS_BRACE) {
        for (int b = 0; b < 2; b++) {
            int y = b ? band2 : band1, l, w;
            if (!leaf_span(d, sx, y, open, &l, &w)) continue;
            draw_rect(l, y - 4, w, 8, brace);
            draw_rect(l, y - 4, w, 1, groove);
            draw_rect(l, y + 3, w, 1, groove);
        }
    }
    /* The hardware sits on the leaf as it is now, so it swings with the door
     * (narrows) instead of staying the width of a shut door. */
    if (open > 0.6f) return;

    /* a little round window */
    int window_y = door_top + d->arch + 10;
    if (d->boards == BOARDS_WINDOW) {
        int wy = window_y, l, w;
        if (leaf_span(d, sx, wy, open, &l, &w) && w >= 24) {
            int wx = l + w / 2;
            fill_ellipse(wx, wy, 9, 9, OUTLINE);
            fill_ellipse(wx, wy, 7, 7, 0x8AD0FF);
            draw_rect(wx - 7, wy - 1, 14, 2, OUTLINE);
            draw_rect(wx - 1, wy - 7, 2, 14, OUTLINE);
            draw_rect(wx - 5, wy - 5, 3, 3, 0xFFFFFF);
        }
    }

    /* hinges */
    int hy[2] = {door_top + d->arch + 8, GROUND_Y - 24};
    if (d->boards == BOARDS_BRACE) { hy[0] = band1 - 3; hy[1] = band2 - 3; }
    if (d->boards == BOARDS_WINDOW) hy[0] = window_y + 14; /* below the window, never over it */
    for (int k = 0; k < 2; k++) {
        int l, w;
        if (!leaf_span(d, sx, hy[k], open, &l, &w) || w < 12) continue;
        switch (d->hinge) {
        case HINGE_SHORT:
            draw_rect(l - 2, hy[k], 18, 7, OUTLINE);
            draw_rect(l, hy[k] + 2, 14, 3, 0x5A5468);
            break;
        case HINGE_STRAP: { /* long iron strap with a round end */
            int len = w * 2 / 3;
            draw_rect(l - 2, hy[k], len, 7, OUTLINE);
            draw_rect(l, hy[k] + 2, len - 4, 3, 0x5A5468);
            fill_ellipse(l + len - 2, hy[k] + 3, 5, 5, OUTLINE);
            fill_ellipse(l + len - 2, hy[k] + 3, 3, 3, 0x5A5468);
            break;
        }
        case HINGE_BANDS: /* iron bands most of the way across, with rivets */
            draw_rect(l, hy[k], w - 10, 6, OUTLINE);
            for (int x = l + 4; x < l + w - 13; x += 9) draw_rect(x, hy[k] + 2, 2, 2, 0x8A8494);
            break;
        case HINGE_ROUND:
            fill_ellipse(l + 2, hy[k] + 3, 6, 6, OUTLINE);
            fill_ellipse(l + 2, hy[k] + 3, 4, 4, GOLD);
            draw_rect(l + 1, hy[k] + 2, 2, 2, GOLD_LIGHT);
            break;
        }
    }

    /* knob */
    int ky = door_top + d->h * 3 / 5, l, w;
    if (!leaf_span(d, sx, ky, open, &l, &w) || w < 16) return;
    int kx = l + w - 11;
    switch (d->knob) {
    case KNOB_ROUND:
        fill_ellipse(kx, ky, 5, 5, OUTLINE);
        fill_ellipse(kx, ky, 3, 3, GOLD);
        draw_rect(kx - 1, ky - 2, 2, 2, GOLD_LIGHT);
        break;
    case KNOB_RING:
        fill_ellipse(kx, ky - 4, 3, 3, OUTLINE);
        fill_ellipse(kx, ky + 3, 7, 7, OUTLINE);
        fill_ellipse(kx, ky + 3, 5, 5, 0x8A8494);
        fill_ellipse(kx, ky + 3, 3, 3, d->wood);
        break;
    case KNOB_LEVER:
        fill_ellipse(kx + 2, ky, 4, 4, OUTLINE);
        draw_rect(kx - 9, ky - 2, 13, 5, OUTLINE);
        draw_rect(kx - 8, ky - 1, 11, 3, GOLD);
        fill_ellipse(kx + 2, ky, 2, 2, GOLD_LIGHT);
        break;
    case KNOB_KEYHOLE:
        box(kx - 4, ky - 9, 9, 18, 2, 0xC8A050);
        draw_rect(kx - 1, ky + 1, 3, 3, OUTLINE);
        draw_rect(kx, ky + 3, 1, 4, OUTLINE);
        fill_ellipse(kx, ky - 4, 3, 3, OUTLINE);
        fill_ellipse(kx, ky - 4, 2, 2, GOLD_LIGHT);
        break;
    }
}

/* A cartoon wooden door in a thick wooden frame. In the overworld it leads
 * to a console's world, glows warm inside, and the console sits
 * on top. The favorites door has the gold cartridge on top, the door back to the
 * overworld the white handheld. leaf_only: just the door (closing over the player). */
/* door labels stay within a door's share of the row (doors are 190 apart) */
#define DOOR_LABEL_W 170
#define DOOR_GLOW 0xFFD27A /* inside every door: warm light */

static void draw_door(const Level *lv, const Spot *s, int sx, bool lit, float open, bool leaf_only)
{
    bool hub = lv->kind == LEVEL_HUB;
    bool home = s->kind == SPOT_HUB, fav = is_favorites(lv, s);
    const char *id = hub && !fav ? lv->lib->consoles[s->console].id : NULL;
    DoorStyle d = style_of(lv, s);
    if (leaf_only) {
        door_leaf(&d, sx, open);
        return;
    }
    if (lit) { /* warm light spilling out onto the ground */
        draw_blend_begin();
        for (int i = 0; i < 6; i++) {
            draw_blend_layer(130 - i * 18);
            int half = d.w + 2 + i * 6;
            draw_rect(sx - half, GROUND_Y + 4 + i * 2, half * 2, 2, 0xFFE7A0);
        }
        draw_blend_end();
    }
    box(sx - d.w - DOOR_FRAME - 6, GROUND_Y - 6, 2 * (d.w + DOOR_FRAME) + 12, 10, 2, 0x8A8494);
    if (lit) door_fill(&d, sx, DOOR_FRAME + 6, GOLD);
    door_fill(&d, sx, DOOR_FRAME + 2, OUTLINE);
    door_fill(&d, sx, DOOR_FRAME, FRAME_WOOD);
    door_fill(&d, sx, DOOR_FRAME - 3, lighter(FRAME_WOOD, 0.15f));
    door_fill(&d, sx, 2, OUTLINE);
    /* standing at it: warm light through the gap; going in: the world behind */
    bool peeking = lit && open <= 0.15f;
    door_fill(&d, sx, 0, DOOR_GLOW);
    if (peeking) open = 0.15f;
    door_leaf(&d, sx, open);

    int top = spot_top(lv, s), cx = sx + d.lean / 2, label_y = top - 40;
    if (home) {
        /* your own handheld: home */
        console_icon_draw(PLAYER_HEAD, cx, top + 2, DOOR_ICON);
        int y = top - (int)(DOOR_ICON * console_icon_h(PLAYER_HEAD)) - 34;
        /* the big panel covers the labels while it's open */
        if (lv->card_spot < 0) plate_fit(s->label, FONT_MEDIUM, cx, y, DOOR_LABEL_W, lit);
        return;
    }
    if (fav) {
        draw_star_cart(cx, top + 2);
        label_y = top - 44 - 34;
    } else if (id) {
        console_icon_draw(id, cx, top + 2, DOOR_ICON);
        label_y = top - (int)(DOOR_ICON * console_icon_h(id)) - 34;
    }
    if (lv->card_spot < 0) plate_fit(s->label, FONT_MEDIUM, cx, label_y, DOOR_LABEL_W, lit);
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
    int loads = 0; /* box art loads this frame: one at most, so running stays smooth */
    for (int i = 0; i < lv->spot_count; i++) {
        Spot *s = &lv->spots[i];
        if (s->kind != SPOT_GAME) continue;
        float x = (float)s->x;
        if (x >= cam - 500 && x <= cam + SCREEN_W + 500) {
            const Game *g = spot_game(lv, s);
            if (!s->art && !s->art_missing && loads++ == 0) {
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

    /* stopped at a game, the big panel shows it; until then just its name */
    if (s->title && lv->card_spot < 0) {
        /* plain outlined text, no plate, so a row of games stays calm
         * (hidden while the big panel is open over them) */
        int w1 = text_w(s->title), w2 = s->title2 ? text_w(s->title2) : 0, th = text_h(s->title);
        int h = s->title2 ? th * 2 - 6 : th;
        int ty = iy - h - 8;
        draw_text(s->title, sx - w1 / 2, ty);
        if (s->title2) draw_text(s->title2, sx - w2 / 2, ty + th - 6);
    }
    if (spot_game(lv, s)->folder && (lv->kind == LEVEL_HUB || lv->kind == LEVEL_FAVORITES)) {
        fill_ellipse(ix + iw - 2, iy + 2, 6, 6, OUTLINE);
        fill_ellipse(ix + iw - 2, iy + 2, 4, 4, 0xD05A9A);
    }
}

/* ---- the big game panel ---------------------------------------------------- */

#define CARD_X 16
#define CARD_Y 48
#define CARD_W (SCREEN_W - 32)
#define CARD_H 188
#define CARD_ART_W 132
#define CARD_ART_H 160
#define CARD_TEXT_X (CARD_X + CARD_ART_W + 32)
#define CARD_TEXT_W (CARD_X + CARD_W - 16 - CARD_TEXT_X)

/* Breaks a name into lines of at most max_w at this size. Returns how many
 * lines it made (up to max_lines), or 0 if a word alone is too wide or it
 * needs more lines. */
static int wrap_lines(const char *s, FontSize size, Color c, int max_w, Text **out, int max_lines)
{
    char line[160] = "", word[160];
    int n = 0;
    const char *p = s;
    while (*p) {
        while (*p == ' ') p++;
        int len = 0;
        while (p[len] && p[len] != ' ') len++;
        if (!len) break;
        snprintf(word, sizeof word, "%.*s", len, p);
        p += len;
        char test[320];
        snprintf(test, sizeof test, "%s%s%s", line, line[0] ? " " : "", word);
        Text *t = text_render(test, size, c);
        if (t && text_w(t) <= max_w) {
            snprintf(line, sizeof line, "%s", test);
            text_free(t);
            continue;
        }
        text_free(t);
        if (!line[0] || n == max_lines - 1) { while (n > 0) text_free(out[--n]); return 0; }
        out[n++] = text_render(line, size, c);
        snprintf(line, sizeof line, "%s", word);
    }
    if (line[0]) {
        Text *t = text_render(line, size, c);
        if (!t || text_w(t) > max_w || n == max_lines) { text_free(t); while (n > 0) text_free(out[--n]); return 0; }
        out[n++] = t;
    }
    return n;
}

enum { PIC_CONSOLE, PIC_STAR };

static void card_close(Level *lv)
{
    image_free(lv->card_art);
    lv->card_art = NULL;
    for (int i = 0; i < 8; i++) {
        text_free(lv->card_lines[i]);
        lv->card_lines[i] = NULL;
        lv->card_icons[i] = ICON_GAMES;
    }
    lv->card_spot = -1;
    lv->card_t = 0;
}

/* "Last played 3 days ago"; false when unknown or the clock can't be trusted. */
static bool fmt_ago(long when, char *buf, size_t size)
{
    if (when <= 0 || !scenery_clock_trusted()) return false;
    long days = ((long)time(NULL) - when) / 86400;
    if (days < 0) return false;
    if (days == 0) snprintf(buf, size, "Last played today");
    else if (days == 1) snprintf(buf, size, "Last played yesterday");
    else if (days < 14) snprintf(buf, size, "Last played %ld days ago", days);
    else if (days < 60) snprintf(buf, size, "Last played %ld weeks ago", days / 7);
    else if (days < 730) snprintf(buf, size, "Last played %ld months ago", days / 30);
    else snprintf(buf, size, "Last played %ld years ago", days / 365);
    return true;
}

static void card_line(Level *lv, int i, int icon, const char *s, Color c)
{
    lv->card_lines[i] = fit_text(s, FONT_SMALL, c, CARD_TEXT_W - 30);
    lv->card_icons[i] = icon;
    if (i == 7) snprintf(lv->card_last, sizeof lv->card_last, "%s", s);
}

/* The big name (lines 1-3): two large lines, or a smaller name when all
 * four info lines are in use. */
static void card_name(Level *lv, const char *name)
{
    int info = 0;
    for (int i = 4; i < 8; i++) info += lv->card_lines[i] != NULL;
    if (info == 4) {
        /* the fourth line sits beside the button hint: keep clear of it */
        text_free(lv->card_lines[7]);
        lv->card_lines[7] = fit_text(lv->card_last, FONT_SMALL, GOLD_LIGHT, CARD_TEXT_W - 30 - 160);
    }
    Text *nm[3] = {0};
    int n = wrap_lines(name, FONT_LARGE, CREAM, CARD_TEXT_W, nm, info == 4 ? 1 : 2);
    if (!n) n = wrap_lines(name, FONT_SMALL, CREAM, CARD_TEXT_W, nm, info == 4 ? 2 : 3);
    if (!n) { nm[0] = fit_text(name, FONT_SMALL, CREAM, CARD_TEXT_W); n = 1; }
    for (int i = 0; i < n; i++) lv->card_lines[1 + i] = nm[i];
}

/* Lines: 0 console, 1-3 the name, 4 play time, 5 last played, 6 folder, 7 marks */
static void card_open_game(Level *lv, int spot)
{
    const Spot *s = &lv->spots[spot];
    const Game *g = spot_game(lv, s);
    const Console *c = &lv->lib->consoles[s->console];
    lv->card_art = image_load_fit(g->img, CARD_ART_W, CARD_ART_H);
    lv->card_pic = PIC_CONSOLE;
    snprintf(lv->card_pic_id, sizeof lv->card_pic_id, "%s", c->id);
    lv->card_verb = "Play";
    lv->card_lines[0] = text_render(c->name, FONT_SMALL, GOLD_LIGHT);

    char buf[200];
    if (g->play_time > 0) {
        char t[24];
        fmt_time(g->play_time, t, sizeof t);
        if (g->sessions > 1) snprintf(buf, sizeof buf, "%s over %d plays", t, g->sessions);
        else snprintf(buf, sizeof buf, "%s, played once", t);
        card_line(lv, 4, ICON_TIME, buf, CREAM);
    } else {
        card_line(lv, 4, ICON_PLAYED, "Not played yet", CREAM);
    }
    bool when = fmt_ago(g->last_played, buf, sizeof buf);
    if (when) card_line(lv, 5, ICON_PLAYED, buf, CREAM);
    if (g->folder) {
        char f[128];
        folder_label(g->folder, f, sizeof f);
        snprintf(buf, sizeof buf, "In %s", f);
        card_line(lv, 6, ICON_GAMES, buf, 0xC8BEDA);
    }
    char rank[96] = "";
    if (g->rank == 1) snprintf(rank, sizeof rank, "Most played %s game", c->name);
    else if (g->rank > 1 && g->rank <= 5) snprintf(rank, sizeof rank, "#%d most played %s game", g->rank, c->name);
    else if (!when && is_recent(lv->lib, s->console, s->game)) snprintf(rank, sizeof rank, "Played recently");
    if (g->favorite || rank[0]) {
        snprintf(buf, sizeof buf, "%s%s%s", g->favorite ? "Favorite" : "", g->favorite && rank[0] ? ", " : "", rank);
        card_line(lv, 7, g->favorite ? ICON_STAR : ICON_TROPHY, buf, GOLD_LIGHT);
    }
    card_name(lv, g->name);
}

/* Adds one game to a door's totals. */
typedef struct { int games, played; long secs, last; int most_c, most_g, most_t; } Totals;
static void add_game(Totals *t, const Library *lib, int c, int g)
{
    const Game *gm = &lib->consoles[c].games[g];
    t->games++;
    if (gm->play_time > 0) t->played++;
    t->secs += gm->play_time;
    if (gm->last_played > t->last) t->last = gm->last_played;
    if (gm->play_time > t->most_t) { t->most_t = gm->play_time; t->most_c = c; t->most_g = g; }
}

/* A door: what's behind it, with the same panel as a game. */
static void card_open_door(Level *lv, int spot)
{
    const Spot *s = &lv->spots[spot];
    const Library *lib = lv->lib;
    Totals t = {0, 0, 0, 0, -1, -1, 0};
    const char *kicker = "", *name = s->label;
    char buf[200];
    lv->card_pic = PIC_CONSOLE;
    lv->card_verb = "Go in";

    if (s->kind == SPOT_HUB) {
        snprintf(lv->card_pic_id, sizeof lv->card_pic_id, "%s", PLAYER_HEAD);
        kicker = "Back to";
        name = "The RetrOverworld";
        for (int c = 0; c < lib->count; c++)
            for (int g = 0; g < lib->consoles[c].count; g++) add_game(&t, lib, c, g);
        snprintf(buf, sizeof buf, "%d consoles", lib->count);
        card_line(lv, 7, ICON_CONSOLES, buf, CREAM);
    } else if (is_favorites(lv, s)) {
        lv->card_pic = PIC_STAR;
        kicker = "Your";
        name = "Favorites";
        for (int i = 0; i < lib->favorite_count; i++)
            if (lib->favorites[i].console >= 0) add_game(&t, lib, lib->favorites[i].console, lib->favorites[i].game);
    } else if (lv->kind == LEVEL_HUB) {
        const Console *c = &lib->consoles[s->console];
        snprintf(lv->card_pic_id, sizeof lv->card_pic_id, "%s", c->id);
        kicker = strcmp(c->label, c->name) ? c->label : "Console";
        name = c->name;
        for (int g = 0; g < c->count; g++) add_game(&t, lib, s->console, g);
    } else {
        const Console *c = &lib->consoles[lv->console];
        snprintf(lv->card_pic_id, sizeof lv->card_pic_id, "%s", c->id);
        kicker = c->name;
        size_t len = s->folder ? strlen(s->folder) : 0;
        for (int g = 0; g < c->count; g++) {
            const char *f = c->games[g].folder;
            if (f && len && !strncmp(f, s->folder, len) && (f[len] == 0 || f[len] == '/'))
                add_game(&t, lib, lv->console, g);
        }
    }
    lv->card_lines[0] = text_render(kicker, FONT_SMALL, GOLD_LIGHT);

    char ng[16], np[16];
    fmt_count(t.games, ng, sizeof ng);
    fmt_count(t.played, np, sizeof np);
    if (t.played > 0) snprintf(buf, sizeof buf, "%s games, %s played", ng, np);
    else snprintf(buf, sizeof buf, t.games == 1 ? "%s game" : "%s games", ng);
    card_line(lv, 4, ICON_GAMES, buf, CREAM);
    if (t.secs > 0) {
        char tm[24];
        fmt_time(t.secs, tm, sizeof tm);
        snprintf(buf, sizeof buf, "%s played", tm);
        card_line(lv, 5, ICON_TIME, buf, CREAM);
    }
    if (!lv->card_lines[7] && t.most_c >= 0) {
        snprintf(buf, sizeof buf, "Most played: %s", lib->consoles[t.most_c].games[t.most_g].name);
        card_line(lv, 7, ICON_TROPHY, buf, GOLD_LIGHT);
    }
    if (fmt_ago(t.last, buf, sizeof buf)) card_line(lv, 6, ICON_PLAYED, buf, CREAM);
    card_name(lv, name);
}

static void card_open(Level *lv, int spot)
{
    card_close(lv);
    lv->card_spot = spot;
    lv->card_t = 0;
    if (lv->spots[spot].kind == SPOT_GAME) card_open_game(lv, spot);
    else card_open_door(lv, spot);
}

/* Where a game's sign or a door is on screen, for the panel to grow from. */
static void sign_rect(const Level *lv, const Spot *s, int *x, int *y, int *w, int *h)
{
    int sx = (int)(s->x - lv->player.camera);
    if (s->kind != SPOT_GAME) {
        DoorStyle d = style_of(lv, s);
        int top = spot_top(lv, s);
        /* include what stands on top of the door */
        if (s->kind == SPOT_HUB) top -= (int)(DOOR_ICON * console_icon_h(PLAYER_HEAD)) + 4;
        else if (is_favorites(lv, s)) top -= 48;
        else if (lv->kind == LEVEL_HUB) top -= (int)(DOOR_ICON * console_icon_h(lv->lib->consoles[s->console].id)) + 4;
        *x = sx - d.w - DOOR_FRAME;
        *y = top;
        *w = 2 * (d.w + DOOR_FRAME);
        *h = GROUND_Y - top;
        return;
    }
    int stand = s->y < GROUND_Y - 1 ? LEDGE_STAND : STAND_H;
    int iw = s->art ? image_w(s->art) : ART_W, ih = s->art ? image_h(s->art) : ART_H;
    *x = sx - iw / 2 - 6;
    *y = s->y - stand - 8 - ih - 6;
    *w = iw + 12;
    *h = ih + 12;
}

static void draw_card(const Level *lv)
{
    if (lv->card_spot < 0) return;
    const Spot *s = &lv->spots[lv->card_spot];
    bool fav = s->kind == SPOT_GAME && spot_game(lv, s)->favorite;
    int fx, fy, fw, fh;
    sign_rect(lv, s, &fx, &fy, &fw, &fh);

    /* grows out of the sign: from its frame to the full panel */
    if (lv->card_t < 1) {
        float k = 1 - (1 - lv->card_t) * (1 - lv->card_t) * (1 - lv->card_t);
        int x = fx + (int)((CARD_X - fx) * k), y = fy + (int)((CARD_Y - fy) * k);
        int w = fw + (int)((CARD_W - fw) * k), h = fh + (int)((CARD_H - fh) * k);
        fill_round_rect(x - 2, y - 2, w + 4, h + 4, 8, OUTLINE);
        fill_round_rect(x, y, w, h, 6, PANEL);
        draw_rect(x + 6, y, w - 12, 4, fav ? GOLD_LIGHT : GOLD);
        return;
    }
    int y = CARD_Y;

    /* a stem from the panel down to the sign, so it reads as coming out of it */
    int cx = fx + fw / 2, top = CARD_Y + CARD_H, bottom = fy;
    if (cx < CARD_X + 40) cx = CARD_X + 40;
    if (cx > CARD_X + CARD_W - 40) cx = CARD_X + CARD_W - 40;
    for (int r = top - 2; r < bottom; r += 2) {
        int half = 14 - (r - top) * 10 / (bottom - top > 0 ? bottom - top : 1);
        draw_rect(cx - half - 2, r, half * 2 + 4, 2, OUTLINE);
        draw_rect(cx - half, r, half * 2, 2, PANEL);
    }

    /* panel: dark outline, plum, a gold strip on top */
    fill_round_rect(CARD_X - 2, y - 2, CARD_W + 4, CARD_H + 4, 8, OUTLINE);
    fill_round_rect(CARD_X, y, CARD_W, CARD_H, 6, PANEL);
    draw_rect(CARD_X + 6, y, CARD_W - 12, 4, fav ? GOLD_LIGHT : GOLD);

    /* the picture, big, in a frame: box art, or the console (or star) */
    int aw = lv->card_art ? image_w(lv->card_art) : CARD_ART_W - 20;
    int ah = lv->card_art ? image_h(lv->card_art) : CARD_ART_H - 20;
    int ax = CARD_X + 16 + (CARD_ART_W - aw) / 2, ay = y + 14 + (CARD_ART_H - ah) / 2;
    fill_round_rect(ax - 6, ay - 6, aw + 12, ah + 12, 5, OUTLINE);
    fill_round_rect(ax - 4, ay - 4, aw + 8, ah + 8, 4, GOLD);
    if (lv->card_art) {
        draw_image(lv->card_art, ax, ay);
    } else if (lv->card_pic == PIC_STAR) {
        draw_rect(ax, ay, aw, ah, 0x3A2440);
        draw_rect(ax, ay + ah - 30, aw, 30, 0x5A3A50);
        draw_star_cart(ax + aw / 2, ay + ah - 34);
    } else {
        Theme t = theme_for(lv->card_pic_id);
        draw_rect(ax, ay, aw, ah, t.sky_top);
        draw_rect(ax, ay + ah - 30, aw, 30, t.ground);
        console_icon_draw(lv->card_pic_id, ax + aw / 2, ay + ah - 34, 2.0f);
    }

    /* the words: kicker, name, then a line each with an icon */
    int tx = CARD_TEXT_X, ty = y + 14;
    if (lv->card_lines[0]) { draw_text(lv->card_lines[0], tx, ty); ty += text_h(lv->card_lines[0]) + 2; }
    for (int i = 1; i <= 3; i++) {
        if (!lv->card_lines[i]) continue;
        draw_text(lv->card_lines[i], tx, ty);
        ty += text_h(lv->card_lines[i]) - 4;
    }
    ty += 8;
    for (int i = 4; i < 8; i++) {
        Text *t = lv->card_lines[i];
        if (!t) continue;
        icon_draw((IconId)lv->card_icons[i], tx, ty + text_h(t) / 2, 2);
        draw_text(t, tx + 30, ty);
        ty += text_h(t);
    }

    /* how to use it, bottom right: Up or X */
    Text *verb = text_render(lv->card_verb ? lv->card_verb : "Play", FONT_SMALL, CREAM);
    Text *or_ = text_render("/", FONT_SMALL, CREAM);
    int by = y + CARD_H - 20;
    int bx = CARD_X + CARD_W - 16 - text_w(verb);
    draw_text(verb, bx, by - text_h(verb) / 2 + 2);
    bx -= 6 + button_icon("X", 0, -1000); /* width only */
    button_icon("X", bx, by);
    bx -= 2 + text_w(or_);
    draw_text(or_, bx, by - text_h(or_) / 2 + 2);
    bx -= 4 + 22;
    button_icon("UP", bx, by);
    text_free(verb);
    text_free(or_);
}

/* ---- drawing: the HUD ------------------------------------------------------ */

/* "Go to <game>?" with A and B, after the die has rolled. */
static void draw_ask(const Level *lv)
{
    if (!lv->asking) return;
    const Console *con = &lv->lib->consoles[lv->rand_console];
    char q[200];
    snprintf(q, sizeof q, "Go to %s?", con->games[lv->rand_game].name);
    Text *t = fit_text(q, FONT_LARGE, CREAM, SCREEN_W - 80);
    Text *sub = text_render(con->name, FONT_SMALL, GOLD_LIGHT);
    Text *yes = text_render("Yes", FONT_SMALL, CREAM), *no = text_render("No", FONT_SMALL, CREAM);
    int w = text_w(t) + 40, h = text_h(t) + text_h(sub) + 56;
    if (w < 300) w = 300;
    int rise = lv->ask_t < 0.12f ? (int)(12 * (1 - lv->ask_t / 0.12f)) : 0;
    int x = SCREEN_W / 2 - w / 2, y = SCREEN_H - 30 - h - 24 + rise; /* low, clear of the die */
    draw_rect(x - 2, y - 2, w + 4, h + 4, OUTLINE);
    draw_rect(x, y, w, h, PANEL_LIGHT);
    draw_rect(x, y, w, 2, GOLD);
    draw_text(sub, SCREEN_W / 2 - text_w(sub) / 2, y + 10);
    draw_text(t, SCREEN_W / 2 - text_w(t) / 2, y + 16 + text_h(sub));
    int by = y + h - 20, bx = SCREEN_W / 2 - 80;
    bx += button_icon("A", bx, by) + 6;
    draw_text(yes, bx, by - text_h(yes) / 2 + 2);
    bx = SCREEN_W / 2 + 20;
    bx += button_icon("B", bx, by) + 6;
    draw_text(no, bx, by - text_h(no) / 2 + 2);
    text_free(t);
    text_free(sub);
    text_free(yes);
    text_free(no);
}

/* Top left: the world and section you're in. The thing you're at has its
 * own ribbon, so this never repeats it. */
/* The place name: shows for a few seconds when you arrive somewhere (a
 * level or a section), and whenever you stand still; slides up out of the
 * way while you run. */
static float top_left_shown(const Level *lv, const char *line)
{
    static char last[160];
    static double since;
    double now = platform_time();
    if (strcmp(last, line)) {
        snprintf(last, sizeof last, "%s", line);
        since = now;
    }
    float arrive = (float)(now - since) < 2.5f ? 1.0f : 1.0f - ((float)(now - since) - 2.5f) / 0.25f;
    float still = (lv->still_t - 0.6f) / 0.2f;
    float k = arrive > still ? arrive : still;
    return k < 0 ? 0 : k > 1 ? 1 : k;
}

static void draw_top_left(const Level *lv)
{
    char line[160];
    int sec = section_at(lv, lv->player.x);
    if (sec >= 0) snprintf(line, sizeof line, "%s / %s", lv->title, lv->sections[sec].label);
    else if (lv->kind == LEVEL_HUB || lv->kind == LEVEL_FAVORITES || !lv->section_count)
        snprintf(line, sizeof line, "%s", lv->title);
    else snprintf(line, sizeof line, "%s / Entrance", lv->title);
    float k = top_left_shown(lv, line);
    if (k <= 0) return;
    int y = 8 - (int)((1 - k) * (1 - k) * 44);
    Text *t = fit_text(line, FONT_MEDIUM, CREAM, SCREEN_W - 200);
    panel(8, y, text_w(t) + 16, 30, false);
    draw_text(t, 16, y + 15 - text_h(t) / 2 + 1);
    text_free(t);
}

/* The button bar slides down out of the way while you move and comes back
 * after you've stood still for a moment. */
static float hints_drop(const Level *lv)
{
    float k = (lv->still_t - 0.6f) / 0.2f;
    return k < 0 ? 1 : k > 1 ? 0 : 1 - k;
}

static void draw_hints(const Level *lv)
{
    hint_bar_drop(hints_drop(lv));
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
    for (int i = 0; i < lv->plat_count; i++) {
        if (lv->plats[i].island) draw_ledge(lv, &lv->plats[i], cam);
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
        case SPOT_PIPE: draw_plug(sx, s->color, s->label, focused); break;
        case SPOT_HUB:
        case SPOT_DOOR:
            /* the door you're at stands slightly open */
            draw_door(lv, s, sx, focused, mine ? fmaxf(0.15f, fminf(1, lv->exit_t * 3)) : focused ? 0.15f : 0, false);
            break;
        case SPOT_SEARCH: draw_magnifier(lv, sx, focused); break;
        case SPOT_DIE: draw_die(lv, i, sx, focused); break;
        }
    }

    /* happy at something you can pick, hearts at a favorite game */
    int mood = MOOD_NORMAL;
    if (lv->focus >= 0 && !exiting) {
        const Spot *f = &lv->spots[lv->focus];
        mood = f->kind == SPOT_GAME && (spot_game(lv, f)->favorite || is_recent(lv->lib, f->console, f->game))
            ? MOOD_LOVE : MOOD_HAPPY;
    }
    /* Going into or out of a plug, the player is only drawn above its top,
     * so they disappear into it and nothing of them shows beside the cable. */
    bool in_plug = player_sink(&lv->player) > 0;
    if (in_plug) draw_clip_bottom(PIPE_TOP);
    player_draw(&lv->player, lv->theme.sky_bottom, mood);
    if (in_plug) draw_clip_off();

    /* Things drawn in front of the player while they go into them */
    if (exiting) {
        const Spot *s = &lv->spots[lv->exit_spot];
        if ((s->kind == SPOT_DOOR || s->kind == SPOT_HUB) && lv->exit_t > 0.55f) {
            draw_door(lv, s, s->x - cam, true, 1 - (lv->exit_t - 0.55f) / 0.45f, true);
        }
    }
    draw_card(lv);

    draw_top_left(lv);
    draw_hints(lv);
    draw_ask(lv);
}
