#include "level.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "desk.h"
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

#define STAND_H 56   /* how high each game's box art floats */
/* the SD card around the art: sides, the strip with the contacts, the foot,
 * its cut corner, and the matching cut off the art's corner */
#define SD_SIDE 4
#define SD_TOP 12
#define SD_FOOT 4
#define SD_CUT 20
#define SD_CLIP 16
#define SD_BODY 0x3E4C86
/* the big game panel opens once you're slower than this (px/s), and grows
 * out of the game's sign in this many seconds */
#define CARD_OPEN_SPEED 40
#define CARD_GROW_TIME 0.16f
#define LEDGE_STAND 46 /* on a ledge: a short post, so the art clears the character */
#define LEDGE_STEP 32 /* each recent game's platform is this much higher */

#define EXIT_PLAY 0.26f
#define EXIT_DOOR 0.84f /* walk in 0.24 s, then a waddle with his back to you */

#define DIE_SIZE 40
#define DIE_ABOVE 122 /* the die's bottom, above its floor: a jump from under it hits it with the head */
#define DIE_ISLAND 150 /* the die's island, above the ground: needs a double jump to reach */
#define DIE_ROLL 0.6f
#define HEAD_TOP 64                 /* from the feet to the top of the head */
#define MONITOR_TOP 24              /* the top of the CRT on the desk */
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
static void add_die_top(Level *lv, int x, int floor_y, int above)
{
    add_platform(lv, x - DIE_SIZE / 2, x + DIE_SIZE / 2, floor_y - above - DIE_SIZE);
}

static void add_die(Level *lv, int x)
{
    int floor_y = GROUND_Y - DIE_ISLAND;
    add_island(lv, x - 55, x + 55, floor_y);
    Spot *d = add_spot(lv, SPOT_DIE, x);
    d->y = floor_y;
    add_die_top(lv, x, floor_y, DIE_ABOVE);
}

/* You can stand on every chest's lid. */
static void add_chest_lid(Level *lv, int x)
{
    add_platform(lv, x - DESK_CHEST_HALF, x + DESK_CHEST_HALF, DESK_CHEST_TOP);
}

/* The door back to the overworld, at the start of every world, cave and
 * the favorites room. You came in by a door, so you go out by one. */
static Spot *add_hub_door(Level *lv, int x)
{
    Spot *d = add_spot(lv, SPOT_HUB, x);
    snprintf(d->label, sizeof d->label, "My Room");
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
    if (pct == 0) snprintf(b, sizeof b, "(<1%%)");
    else snprintf(b, sizeof b, "(%d%%)", pct);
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
    /* One section on its own (say, every game starts with P) is no use: its
     * pipe would only lead next door. Line the games up instead. */
    return count > 1 ? count : 0;
}

/* Which games live in a level (loose ones, or one subfolder's), and which
 * subfolders get doors. */
typedef struct {
    int *games, count;
    char folders[32][64];
    int folder_counts[32], folder_count;
} Contents;

static void sort_contents(Contents *in, const Console *c, const char *folder)
{
    memset(in, 0, sizeof *in);
    in->games = malloc(sizeof(int) * (size_t)(c->count ? c->count : 1));
    for (int g = 0; g < c->count; g++) {
        const char *f = c->games[g].folder;
        char top[64] = "";
        if (f) top_folder(f, top, sizeof top);
        if (folder) {
            if (f && !strcmp(top, folder)) in->games[in->count++] = g;
            continue;
        }
        if (!f) { in->games[in->count++] = g; continue; }
        int k = 0;
        while (k < in->folder_count && strcmp(in->folders[k], top)) k++;
        if (k == in->folder_count && in->folder_count < 32) {
            snprintf(in->folders[in->folder_count], 64, "%s", top);
            in->folder_count++;
        }
        if (k < 32) in->folder_counts[k]++;
    }
}

/* From x: a pipe per letter section, a door per subfolder, then the games.
 * Returns where they end. */
static int add_contents(Level *lv, const Console *c, int console, const Contents *in, int x)
{
    const int *games = in->games;
    int n = in->count;
    int starts[LEVEL_MAX_SECTIONS];
    char labels[LEVEL_MAX_SECTIONS][8];
    int sections = make_sections(c, games, n, starts, labels);

    /* A pipe per section, then a door per subfolder */
    int entrance_pipe[LEVEL_MAX_SECTIONS];
    for (int s = 0; s < sections; s++) {
        Spot *p = add_pipe(lv, x, cable_color(s));
        snprintf(p->label, sizeof p->label, "%s", labels[s]);
        entrance_pipe[s] = lv->spot_count - 1;
        x += STEP_PIPE;
    }
    if (in->folder_count) x += STEP_DOOR - STEP_PIPE;
    for (int k = 0; k < in->folder_count; k++) {
        Spot *d = add_spot(lv, SPOT_DOOR, x);
        d->folder = dup(in->folders[k]);
        folder_label(in->folders[k], d->label, sizeof d->label);
        d->count = in->folder_counts[k];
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
    return x;
}

#define CHEST_AT   960 /* where the chest stands in a console's world, */
#define CHEST_ROOM 260 /* and how far it pushes the pipes along */

/* The way from one console's favorites back to its world: also a chest. */
static bool is_back_chest(const Level *lv, const Spot *s)
{
    return lv->kind == LEVEL_FAVORITES && s->kind == SPOT_UP;
}

/* How many favorites a console has (-1: all of them). */
static int favorites_of(const Library *lib, int console)
{
    int n = 0;
    for (int i = 0; i < lib->favorite_count; i++) {
        int c = lib->favorites[i].console;
        if (c >= 0 && (console < 0 || c == console)) n++;
    }
    return n;
}

/* A door that is a treasure chest: in the hub, or in a console's world. */
static bool is_chest(const Level *lv, const Spot *s)
{
    return s->kind == SPOT_DOOR && !s->folder && s->console < 0 &&
           (lv->kind == LEVEL_HUB || lv->kind == LEVEL_WORLD);
}

void level_build_hub(Level *lv, const Library *lib)
{
    memset(lv, 0, sizeof *lv);
    lv->kind = LEVEL_HUB;
    lv->lib = lib;
    lv->console = -1;
    lv->theme = theme_for("HUB");
    /* With one console there is nothing to choose between: its games, pipes
     * and folders stand on the desk itself. */
    const Console *only = lib->count == 1 ? &lib->consoles[0] : NULL;
    snprintf(lv->title, sizeof lv->title, "%s", only ? only->name : "My Room");

    lv->start_x = DESK_START;
    int end = desk_layout(lib);
    add_spot(lv, SPOT_SEARCH, DESK_BUTTON_X); /* the CRT's power button */
    add_spot(lv, SPOT_NAME, DESK_NAME_X);     /* and the one for your name */
    /* the numbers, written on the note taped to the CRT */
    Sign *note = new_sign(lv, 0, 0, "My Room");
    if (note) {
        const char *most = lib->most_console >= 0 ? lib->consoles[lib->most_console].games[lib->most_game].name : NULL;
        fill_stats(note, lib, lib->games, only ? 0 : lib->count, lib->played, lib->play_time, most);
    }
    /* the die floats over the can, which you can stand on */
    add_platform(lv, DESK_CAN_X - 36, DESK_CAN_X + 36, DESK_CAN_TOP);
    add_spot(lv, SPOT_DIE, DESK_CAN_X)->y = DESK_CAN_TOP;
    add_die_top(lv, DESK_CAN_X, DESK_CAN_TOP, DESK_DIE_ABOVE);

    int favs = 0;
    for (int i = 0; i < lib->favorite_count; i++) {
        if (lib->favorites[i].console >= 0) favs++;
    }
    { /* the treasure chest: a door with no console, there even when empty */
        Spot *t = add_spot(lv, SPOT_DOOR, DESK_CHEST_X);
        add_chest_lid(lv, DESK_CHEST_X);
        snprintf(t->label, sizeof t->label, "Favorites");
        t->count = favs;
    }

    DeskPlatform extra[DESK_EXTRAS_MAX];
    /* the buttons on the cassette player */
    add_platform(lv, DESK_PLAYER_X - DESK_PLAYER_HALF, DESK_PLAYER_X + DESK_PLAYER_HALF, DESK_PLAYER_TOP);
    int extras = desk_extras(extra, DESK_EXTRAS_MAX);
    for (int i = 0; i < extras; i++) add_platform(lv, extra[i].x0, extra[i].x1, extra[i].y);

    /* Recent games on the pile, the latest lowest. All five places are there
     * to stand on, with or without a game. */
    const DeskStand *stand = desk_stands();
    for (int i = 0; i < DESK_STANDS; i++)
        add_platform(lv, stand[i].x - stand[i].half, stand[i].x + stand[i].half, stand[i].y);
    for (int i = 0, n = 0; i < lib->recent_count && n < DESK_STANDS; i++) {
        const Recent *r = &lib->recents[i];
        if (r->console < 0) continue;
        Spot *g = add_spot(lv, SPOT_GAME, stand[n].x);
        g->console = r->console;
        g->game = r->game;
        g->y = stand[n++].y;
    }

    /* a cartridge for every console, in their holders */
    for (int c = 0; c < lib->count && !only; c++) {
        int x, half, top;
        desk_cart(c, &x, &half, &top);
        Spot *d = add_spot(lv, SPOT_DOOR, x);
        d->console = c;
        snprintf(d->label, sizeof d->label, "%s", lib->consoles[c].label);
        d->count = lib->consoles[c].count;
        add_platform(lv, x - half, x + half, top); /* you can stand on it */
    }
    add_platform(lv, 30, 264, MONITOR_TOP); /* and on the monitor */
    if (only) {
        Contents in;
        sort_contents(&in, only, NULL);
        end = add_contents(lv, only, 0, &in, DESK_NOTE_X + 300 + desk_note_extra());
        free(in.games);
    }
    lv->edge = end + DESK_PAST_HOLDER;
    lv->width = lv->edge + 200; /* a bit of room beyond, to see the drop */
    finish(lv);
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

    Contents in;
    sort_contents(&in, c, folder);
    const int *games = in.games;
    int n = in.count;

    /* Entrance: the door to the overworld, start, the die, the world's sign, search */
    add_hub_door(lv, 100);
    /* A cave also has a folder back up to its console's world, and everything
     * after it moves along to make room. */
    int shift = 0;
    if (folder && lib->count > 1) { /* with one console, its world is the desk */
        Spot *u = add_spot(lv, SPOT_UP, 270); /* well clear of the cartridge's holder */
        snprintf(u->label, sizeof u->label, "%s", c->label);
        shift = 180;
    }
    lv->start_x = 210 + shift;
    add_spot(lv, SPOT_SEARCH, 300 + shift);
    Sign *sign = new_sign(lv, 390 + shift, 300, folder ? folder : c->name);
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
    add_die(lv, 790 + shift);
    /* This console's favorites, in a chest like the desk's. It's there even
     * when empty, so it's always in the same place. */
    if (!folder) {
        Spot *t = add_spot(lv, SPOT_DOOR, CHEST_AT);
        add_chest_lid(lv, CHEST_AT);
        snprintf(t->label, sizeof t->label, "Favorites");
        t->count = favorites_of(lib, console);
        shift = CHEST_ROOM;
    }

    lv->width = add_contents(lv, c, console, &in, 880 + shift) + 200;
    free(in.games);
    finish(lv);
}

void level_build_favorites(Level *lv, const Library *lib, int console)
{
    memset(lv, 0, sizeof *lv);
    lv->kind = LEVEL_FAVORITES;
    lv->lib = lib;
    lv->console = console;
    /* a warm cave, like a treasure room */
    lv->theme = (Theme){0x1A1220, 0x3E2A2E, 0x5A4430, 0x7A5A34, 0x5E4428, GOLD, SCENE_PLAIN};
    if (console < 0) snprintf(lv->title, sizeof lv->title, "Favorites");
    else snprintf(lv->title, sizeof lv->title, "%s / Favorites", lib->consoles[console].name);

    add_hub_door(lv, 100);
    if (console < 0) add_chest_lid(lv, 100); /* that way back is the chest */
    /* one console's room also has a chest back to its world */
    int shift = 0;
    if (console >= 0) {
        Spot *u = add_spot(lv, SPOT_UP, 300); /* clear of the cartridge's holder */
        add_chest_lid(lv, 300);
        snprintf(u->label, sizeof u->label, "Back to %s", lib->consoles[console].label);
        shift = 220;
    }
    lv->start_x = 210 + shift;
    Sign *sign = new_sign(lv, 290 + shift, 300, "Favorites");
    int n = 0, played = 0, best_c = -1, best_g = -1;
    long secs = 0;
    for (int i = 0; i < lib->favorite_count; i++) {
        const Recent *r = &lib->favorites[i];
        if (r->console < 0 || (console >= 0 && r->console != console)) continue;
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
    if (sign && n == 0) snprintf(sign->title, sizeof sign->title, "No favorites yet");

    int x = 760 + shift;
    for (int i = 0; i < lib->favorite_count; i++) {
        const Recent *r = &lib->favorites[i];
        if (r->console < 0 || (console >= 0 && r->console != console)) continue;
        Spot *g = add_spot(lv, SPOT_GAME, x);
        g->console = r->console;
        g->game = r->game;
        x += GAME_SPACING;
    }
    lv->width = x + 200;
    finish(lv);
}

static void card_close(Level *lv);

void level_favorites_changed(Level *lv)
{
    for (int i = 0; i < lv->spot_count; i++) {
        Spot *s = &lv->spots[i];
        if (is_chest(lv, s)) s->count = favorites_of(lv->lib, lv->console);
    }
    card_close(lv); /* it opens again with the new words */
}

void level_free(Level *lv)
{
    card_close(lv);
    for (int i = 0; i < lv->spot_count; i++) {
        image_job_cancel(lv->spots[i].art_job);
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
    /* from the end: with one console, a recent game is on the desk twice, and
     * the one among the others comes last */
    for (int i = lv->spot_count - 1; i >= 0; i--) {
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
        /* the monitor's buttons also count from the books under it */
        SpotKind k = lv->spots[i].kind;
        bool books = lv->kind == LEVEL_HUB && (k == SPOT_SEARCH || k == SPOT_NAME) &&
                     fabsf(y - (GROUND_Y - 60)) <= 2.0f;
        if (!books && fabsf(lv->spots[i].y - y) > 2.0f) continue;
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

/* ---- the search button floats here -------------------------------------- */

static int die_above(const Level *lv) { return lv->kind == LEVEL_HUB ? DESK_DIE_ABOVE : DIE_ABOVE; }

static int magnifier_y(void)
{
    return GROUND_Y - 122;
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

/* Going into a cartridge or the chest: the height of the top you drop into,
 * or 0 for an ordinary door. */
static int way_console(const Level *lv, const Spot *s)
{
    return s->kind == SPOT_HUB ? lv->console : s->console;
}

static int mouth_of(const Level *lv, const Spot *s)
{
    if (s->kind != SPOT_HUB && !is_chest(lv, s) && !is_back_chest(lv, s) &&
        !(lv->kind == LEVEL_HUB && s->kind == SPOT_DOOR && !s->folder)) return 0;
    if (way_console(lv, s) < 0) return DESK_CHEST_MOUTH;
    int x, half, top;
    desk_cart(way_console(lv, s), &x, &half, &top);
    return top;
}

#define JUMP_IN 0.12f  /* turns his back, */
#define DROP_IN 0.70f  /* flips up over it, then drops in */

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
        if (mouth_of(lv, s)) {
            int mouth = mouth_of(lv, s);
            p->x = lv->exit_x0 + (s->x - lv->exit_x0) * fminf(1, u / JUMP_IN);
            p->force_anim = ANIM_DOORIN;
            p->force_frame = 0;
            if (u < JUMP_IN) {
                p->y = GROUND_Y;
                p->on_ground = true;
            } else if (u < DROP_IN) {
                float v = (u - JUMP_IN) / (DROP_IN - JUMP_IN);
                p->y = GROUND_Y + (mouth - GROUND_Y) * v - 360 * v * (1 - v);
                if (v > 0.35f) {
                    p->force_anim = ANIM_SPIN;
                    p->force_frame = (int)(v * 8) % 4;
                }
            } else {
                p->y = mouth + (u - DROP_IN) / (1 - DROP_IN) * 90;
            }
            break;
        }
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
    if ((fk == SPOT_GAME || fk == SPOT_DOOR || fk == SPOT_HUB || fk == SPOT_UP) && lv->player.on_ground &&
        fabsf(lv->player.vx) < CARD_OPEN_SPEED && lv->exit_t < 0 && !lv->asking)
        want = lv->focus;
    if (want != lv->card_spot) {
        card_close(lv);
        if (want >= 0) card_open(lv, want);
    }
    if (lv->card_job && image_job_done(lv->card_job, &lv->card_art)) lv->card_job = NULL;
    if (lv->card_spot >= 0 && lv->card_t < 1)
        lv->card_t = fminf(lv->card_job ? 0.99f : 1, lv->card_t + dt / CARD_GROW_TIME);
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
            lv->player.fade = 255;
            animate_exit(lv); /* puts him at the end spot; it also sets the pose, so clear that after */
            lv->player.force_anim = -1;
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
            /* at a game, X is for favorites; Up plays it */
            if (s->kind == SPOT_GAME && in->pressed[BTN_X]) return (Action){ACT_FAVORITE, near};
            if (s->kind == SPOT_PIPE && in->pressed[BTN_DOWN]) {
                p->x = (float)s->x;
                player_warp(p, (float)s->dest_x, PIPE_TOP, true);
                return act;
            }
            if (s->kind == SPOT_GAME && up) { start_exit(lv, near, ACT_PLAY); return act; }
            if (s->kind == SPOT_DOOR && up) { start_exit(lv, near, ACT_DOOR); return act; }
            if (s->kind == SPOT_HUB && up) { start_exit(lv, near, ACT_HUB); return act; }
            if (s->kind == SPOT_UP && up) { start_exit(lv, near, ACT_BACK); return act; }
        }
    }

    bool was_on_ground = p->on_ground;
    if (in->pressed[BTN_A]) lv->jumped = true;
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
            int bottom = s->y - die_above(lv);
            /* On the desk only a jump straight up into it rolls it: moving,
             * you go past, and can climb the die and then the monitor. */
            bool past = lv->kind == LEVEL_HUB && fabsf(p->vx) > 60;
            if (s->kind == SPOT_DIE && !past && fabsf(p->x - s->x) < 30 && head <= bottom && head > bottom - 28) {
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
    /* dropping down past the button from the top of the monitor doesn't count */
    if (p->on_ground) lv->search_touched = lv->kind == LEVEL_HUB && p->y <= MONITOR_TOP;
    if (!p->on_ground && !player_busy(p) && !lv->search_touched) {
        int my = lv->kind == LEVEL_HUB ? DESK_BUTTON_Y : magnifier_y();
        for (int i = 0; i < lv->spot_count; i++) {
            const Spot *s = &lv->spots[i];
            if ((s->kind == SPOT_SEARCH || s->kind == SPOT_NAME) && fabsf(p->x - s->x) < 24 && p->y - 64 < my + 14 && p->y > my) {
                lv->search_touched = true;
                if (p->vy < 0) p->vy = 0; /* bonk, then fall back down */
                return (Action){s->kind == SPOT_NAME ? ACT_NAME : ACT_SEARCH, i};
            }
        }
    }

    /* Jumping onto a button of the cassette player presses it. Walking along
     * them doesn't, and neither does falling onto one. */
    bool jumped = lv->jumped;
    if (p->on_ground) lv->jumped = false;
    if (lv->kind == LEVEL_HUB && jumped && p->on_ground && !was_on_ground && !player_busy(p) && fabsf(p->y - DESK_PLAYER_TOP) < 2) {
        int b = (int)(p->x - (DESK_PLAYER_X - DESK_PLAYER_HALF)) * DESK_PLAYER_BUTTONS / (DESK_PLAYER_HALF * 2);
        if (p->x >= DESK_PLAYER_X - DESK_PLAYER_HALF && b < DESK_PLAYER_BUTTONS) return (Action){ACT_PLAYER, b};
    }

    /* and jumping onto the kitchen timer starts it; choosing goes on as usual */
    const DeskStand *timer = &desk_stands()[DESK_TIMER_STAND];
    if (lv->kind == LEVEL_HUB && desk_room == ROOM_MODERN && jumped && p->on_ground && !was_on_ground && !player_busy(p) &&
        fabsf(p->y - timer->y) < 2 && fabsf(p->x - timer->x) <= timer->half) desk_timer_start();

    int was = lv->focus;
    lv->focus = (!player_busy(p) && p->on_ground && fabsf(p->vx) < 120.0f)
                    ? spot_near(lv, p->x, p->y, FOCUS_RANGE) : -1;
    if (lv->focus >= 0 && lv->focus != was) sound_play(SND_TICK);
    return act;
}

/* ---- drawing: scenery ---------------------------------------------------- */

static void draw_background(const Level *lv)
{
    if (lv->kind == LEVEL_HUB && desk_background(lv)) return;
    scenery_back(&lv->theme, lv->kind == LEVEL_CAVE || lv->kind == LEVEL_FAVORITES, lv->player.camera);
}

/* The ground between screen x0 and x1. */
static void draw_ground_span(const Level *lv, int x0, int x1, int slid)
{
    if (lv->kind == LEVEL_HUB) {
        desk_top(lv, x0, x1, slid);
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

/* The same button as on the overworld's CRT, floating. */
static void draw_magnifier(int sx, bool lit)
{
    int cy = magnifier_y();
    desk_search_button(sx, cy);
    if (lit) plate("Search", FONT_SMALL, sx, cy - 60, true);
}

/* ---- drawing: the die block ---------------------------------------------- */

static void draw_die(const Level *lv, int index, int sx, bool lit)
{
    bool rolling = lv->die_t >= 0 && lv->die_spot == index;
    int bump = rolling ? (int)(-12 * sinf(fminf(1, lv->die_t * 4) * 3.14159f)) : 0;
    int face = rolling ? 1 + (int)(platform_time() * 16) % 6 : 1 + (int)(platform_time() / 1.4) % 6;
    int floor_y = lv->spots[index].y;
    /* on the 2x2 grid, so every dot comes out the same shape wherever the
     * camera is */
    int x = (sx - DIE_SIZE / 2) & ~1, y = (floor_y - die_above(lv) - DIE_SIZE + bump) & ~1;
    if (lv->kind != LEVEL_HUB) fill_ellipse(sx, floor_y + 2, 16, 3, darker(scenery_tint(0x6CC04A), 0.3f));
    if (lit) fill_round_rect(x - 5, y - 5, DIE_SIZE + 10, DIE_SIZE + 10, 12, GOLD);
    box(x, y, DIE_SIZE, DIE_SIZE, 9, CREAM);
    /* dots on a 3x3 grid: bit k = cell k, row by row */
    static const int faces[7] = {0, 0x010, 0x101, 0x111, 0x145, 0x155, 0x16D};
    for (int k = 0; k < 9; k++) {
        if (!((faces[face] >> k) & 1)) continue;
        int px = x + 4 + (k % 3) * 12, py = y + 4 + (k / 3) * 12;
        /* 8x8 with the corners off: round at this size */
        draw_rect(px + 2, py, 4, 8, OUTLINE);
        draw_rect(px, py + 2, 8, 4, OUTLINE);
    }
    /* on the desk the label would cover the CRT's note: only when you're at it */
    if (lv->kind != LEVEL_HUB || lit || rolling) {
        /* plain outlined text, like the names over the SD cards */
        Text *t = text_render("Random", FONT_SMALL, CREAM);
        if (t) draw_text(t, sx - text_w(t) / 2, y - 28);
        text_free(t);
    }
}

/* ---- drawing: folders ------------------------------------------------------
 * A subfolder is the folder you know from a computer, turned a quarter turn:
 * the spine is on the left, and the tab, the strip of the back and the paper
 * that were along its top are down the right side. So the front opens like
 * a regular door for you to walk through. Its colour comes from its name, so
 * it always looks the same. */
#define FOLDER_W 84   /* with the tab */
#define FOLDER_H 106
#define FOLDER_TAB 10 /* how far the tab sticks out to the right */
#define FOLDER_FRONT (FOLDER_W - FOLDER_TAB - 10) /* the rest of the back shows beside it */
/* names stay within a folder's share of the row (folders are 190 apart) */
#define FOLDER_LABEL_W 170
#define FOLDER_GLOW 0xFFD27A /* inside every folder: warm light */

static const Color FOLDER_COLORS[] = {0xE8B85A, 0x6AA6E0, 0x86C070, 0xE88A70, 0xB08CD8, 0x5CC0B8};

static unsigned name_hash(const char *s)
{
    unsigned h = 2166136261u;
    for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    return h ^ (h >> 15);
}

static void make_titles(Spot *s, const char *name, int max_w);

/* A name with no board behind it, as over the SD cards. bottom is where the last line ends. */
static void plain_name(const char *name, int cx, int bottom, int max_w)
{
    Spot tmp;
    memset(&tmp, 0, sizeof tmp);
    make_titles(&tmp, name, max_w);
    if (!tmp.title) return;
    int th = text_h(tmp.title);
    int y = bottom - (tmp.title2 ? th * 2 - 6 : th);
    draw_text(tmp.title, cx - text_w(tmp.title) / 2, y);
    if (tmp.title2) draw_text(tmp.title2, cx - text_w(tmp.title2) / 2, y + th - 6);
    text_free(tmp.title);
    text_free(tmp.title2);
}

/* The front, hinged on the left and swung open by `open` (0 shut, 1 as far
 * as it goes). It gets narrower, and its free edge a little taller as it
 * comes towards you. Returns how wide it is now. */
static int folder_cover(int sx, Color col, float open)
{
    int x0 = sx - FOLDER_W / 2, top = GROUND_Y - FOLDER_H;
    int w = (int)(FOLDER_FRONT * (1 - 0.82f * open)) & ~1;
    Color face = lighter(col, 0.12f), lit = lighter(col, 0.45f), dark = darker(col, 0.2f);
    for (int i = 0; i < w; i += 2) {
        int grow = (int)(12 * open * (float)i / (float)w) & ~1;
        int y = top - grow, h = GROUND_Y - y + grow / 2;
        if (i == 0 || i == w - 2) { y += 2; h -= 4; } /* rounded corners */
        draw_rect(x0 + i, y - 2, 2, h + 4, OUTLINE);
        draw_rect(x0 + i, y, 2, h, i < 2 ? lit : face);
        draw_rect(x0 + i, y, 2, 2, lit);
        draw_rect(x0 + i, y + h - 4, 2, 4, dark);
    }
    int grow = (int)(12 * open) & ~1;
    draw_rect(x0 - 2, top + 2, 2, GROUND_Y - top - 4, OUTLINE);
    draw_rect(x0 + w, top - grow + 2, 2, GROUND_Y - top + grow + grow / 2 - 4, OUTLINE);
    return w;
}

/* The back of the folder and its tab, all grown by `pad` on every side. */
static void folder_back(int x, int top, int pad, Color c)
{
    int w = FOLDER_W - FOLDER_TAB, h = GROUND_Y - top;
    draw_rect(x - pad, top, w + 2 * pad, h, c);
    draw_rect(x - pad + 2, top - pad, w + 2 * pad - 4, pad, c);
    draw_rect(x - pad + 2, GROUND_Y, w + 2 * pad - 4, pad, c);
    /* the tab: on the right, at the top, its lower end sloping back in */
    for (int i = 0; i < FOLDER_TAB + pad; i += 2) {
        int low = i < FOLDER_TAB ? 46 - i : 36; /* how far down this column reaches */
        int round = i >= FOLDER_TAB + pad - 2 ? 2 : 0;
        draw_rect(x + w + i, top - pad + round, 2, low + 2 * pad - 2 * round, c);
    }
}

/* front_only: just the front (closing behind the player). */
static void draw_folder(const Level *lv, const Spot *s, int sx, bool lit, float open, bool front_only)
{
    const char *key = s->folder ? s->folder : s->label;
    Color col = FOLDER_COLORS[name_hash(key) % (sizeof FOLDER_COLORS / sizeof FOLDER_COLORS[0])];
    if (front_only) {
        folder_cover(sx, col, open);
        return;
    }
    Color back = darker(col, 0.18f);
    int x = sx - FOLDER_W / 2, top = GROUND_Y - FOLDER_H;
    fill_ellipse(sx, GROUND_Y + 2, FOLDER_W / 2 + 8, 3, darker(lv->kind == LEVEL_HUB ? desk_color() : lv->theme.ground, 0.3f));
    if (lit) folder_back(x, top, 6, GOLD);
    folder_back(x, top, 2, OUTLINE);
    folder_back(x, top, 0, back);
    /* open: warm light fills the inside, with the same rim of the back all
     * round. Shut: a sheet of paper shows beside the front. */
    if (open > 0) draw_rect(x + 4, top + 4, FOLDER_W - FOLDER_TAB - 8, FOLDER_H - 6, FOLDER_GLOW);
    else draw_rect(x + FOLDER_FRONT - 2, top + 6, 8, FOLDER_H - 12, CREAM);
    folder_cover(sx, col, open);
    if (lv->card_spot < 0) plain_name(s->label, sx, top - 14, FOLDER_LABEL_W);
}

/* The way back to the overworld: the cartridge (or chest) you went in by,
 * with a sticker on it. */
static void draw_way_back(const Level *lv, const Spot *s, int sx, bool lit, bool entering)
{
    desk_way_back(lv, s->x, way_console(lv, s), lit, entering);
    int top = mouth_of(lv, s);
    bool chest = way_console(lv, s) < 0;
    if (!entering) { /* a round sticker with a bed on it: this one goes to My Room */
        int cy = chest ? GROUND_Y - 48 : top + 26, cx = chest ? sx + 48 : sx; /* on a chest: beside the lock */
        fill_ellipse(cx, cy, 20, 20, OUTLINE);
        fill_ellipse(cx, cy, 18, 18, 0xE0503C);
        fill_ellipse(cx, cy, 16, 16, 0xFFF4E0);
        bool now = desk_room == ROOM_MODERN; /* that bed has a rust headboard and no footboard */
        draw_rect(cx - 12, cy - 8, 4, 16, now ? 0xCC6242 : WOOD_DARK); /* headboard, footboard, frame */
        draw_rect(cx + 8, cy - (now ? -2 : 2), 4, now ? 6 : 10, WOOD_DARK);
        draw_rect(cx - 8, cy + 2, 16, 4, WOOD_DARK);
        draw_rect(cx - 8, cy - 2, 6, 4, now ? 0xD8CCD8 : 0x8CC4E8);    /* pillow */
        draw_rect(cx - 2, cy - 4, 10, 6, now ? 0x7AA884 : 0xE0503C);   /* blanket */
    }
    if (lv->card_spot < 0 && !entering) plain_name(s->label, sx, chest ? GROUND_Y - (lit ? 188 : 162) : top - 26, FOLDER_LABEL_W);
}

/* ---- drawing: games ------------------------------------------------------ */

static const Game *spot_game(const Level *lv, const Spot *s)
{
    return &lv->lib->consoles[s->console].games[s->game];
}

/* Splits a game's name over two lines that fit max_w. */
static void make_titles(Spot *s, const char *name, int max_w)
{
    if (text_measure(name, FONT_SMALL) <= max_w) { s->title = text_render(name, FONT_SMALL, CREAM); return; }
    /* the most words that fit on the first line */
    char first[128] = "";
    int len = (int)strlen(name), cut = 0;
    for (int i = 1; i <= len; i++) {
        if (name[i] == ' ' || name[i] == 0) {
            char buf[128];
            snprintf(buf, sizeof buf, "%.*s", i, name);
            if (text_measure(buf, FONT_SMALL) > max_w) break;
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

/* Box art and names, for the games on screen and some way to each side. */
static void manage_assets(Level *lv)
{
    float cam = lv->player.camera;
    /* where you're looking: the middle of the screen, or ahead when running */
    float eye = cam + SCREEN_W / 2 + lv->player.vx * 0.15f;
    for (int i = 0; i < lv->spot_count; i++) {
        Spot *s = &lv->spots[i];
        if (s->kind != SPOT_GAME) continue;
        float x = (float)s->x;
        if (s->art_job && image_job_done(s->art_job, &s->art)) {
            s->art_job = NULL;
            s->art_missing = !s->art;
        }
        if (x >= cam - 500 && x <= cam + SCREEN_W + 500) {
            if (!s->title) make_titles(s, spot_game(lv, s)->name, GAME_SPACING - 16);
        } else if (x < cam - 2000 || x > cam + SCREEN_W + 2000) {
            image_job_cancel(s->art_job);
            s->art_job = NULL;
            image_free(s->art);
            s->art = NULL;
            text_free(s->title);
            text_free(s->title2);
            s->title = s->title2 = NULL;
        }
    }
    /* load what's nearest to that, until the loader has enough to do */
    for (;;) {
        Spot *best = NULL;
        float best_d = SCREEN_W / 2 + 700;
        for (int i = 0; i < lv->spot_count; i++) {
            Spot *s = &lv->spots[i];
            if (s->kind != SPOT_GAME || s->art || s->art_job || s->art_missing) continue;
            float d = fabsf((float)s->x - eye);
            if (d < best_d) { best_d = d; best = s; }
        }
        if (!best) return;
        best->art_job = image_job_start(spot_game(lv, best)->img, ART_W, ART_H, false);
        if (!best->art_job) return;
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

/* An SD card's outline: a rectangle with the top right corner cut off and
 * the others a little rounded. */
static void sd_shape(int x, int y, int w, int h, Color c)
{
    draw_rect(x + 2, y, w - SD_CUT - 2, 2, c);
    for (int i = 2; i < SD_CUT; i += 2) draw_rect(x, y + i, w - SD_CUT + i, 2, c);
    draw_rect(x, y + SD_CUT, w, h - SD_CUT - 2, c);
    draw_rect(x + 2, y + h - 2, w - 4, 2, c);
}

/* A game's picture on its card, with a thin dark frame. */
static void draw_art(const Level *lv, const Spot *s, int ix, int iy, int iw, int ih, int sx)
{
    draw_rect(ix - 2, iy - 2, iw + 4, ih + 4, OUTLINE);
    if (s->art) {
        draw_image(s->art, ix, iy);
    } else {
        /* No box art: a label in the console's colours with its head on it */
        const Console *c = &lv->lib->consoles[s->console];
        Theme t = theme_for(c->id);
        draw_rect(ix, iy, iw, ih, t.sky_top);
        draw_rect(ix, iy + ih - 22, iw, 22, t.ground);
        console_icon_draw(c->id, sx, iy + ih - 26, 1.0f);
    }
}

/* Worlds where a navy card with a dark outline would disappear. */
static bool dark_world(const Level *lv)
{
    if (lv->kind == LEVEL_HUB) return false;
    if (lv->kind != LEVEL_WORLD) return true; /* caves and the favorites room */
    Color c = mix(lv->theme.sky_top, lv->theme.sky_bottom, 0.5f);
    return ((c >> 16) & 255) * 3 + ((c >> 8) & 255) * 6 + (c & 255) < 1000;
}

/* A game is a floating SD card with its box art for a label. */
static void draw_game(const Level *lv, const Spot *s, int sx, bool focused, bool flash)
{
    bool ledge = s->y < GROUND_Y - 1;
    int lift = focused ? 8 : 0;
    int stand = ledge ? LEDGE_STAND : STAND_H;
    /* each card bobs on its own beat; the one you're at holds still, higher */
    int bob = focused ? 0 : (int)lroundf(2.0f * sinf((float)platform_time() * 2.2f + (float)s->x * 0.05f)) * 2;
    int art_bottom = s->y - stand - lift + bob;

    int iw = s->art ? image_w(s->art) : ART_W, ih = s->art ? image_h(s->art) : ART_H;
    int ix = (sx - iw / 2) & ~1, iy = (art_bottom - ih) & ~1;
    int x = ix - SD_SIDE, y = iy - SD_TOP, w = iw + 2 * SD_SIDE, h = ih + SD_TOP + SD_FOOT;
    bool fav = spot_game(lv, s)->favorite;
    Color body = focused ? (fav ? GOLD_LIGHT : GOLD) : (fav ? 0xD9A21E : SD_BODY);

    int shadow = focused ? 18 : 22 + bob;
    /* the shadow takes the colour of what's under it */
    Color under = lv->kind != LEVEL_HUB ? lv->theme.ground : ledge ? desk_stand_color(s->x) : desk_color();
    fill_ellipse(sx, s->y + 2, shadow, 3, darker(under, 0.3f));
    if (dark_world(lv)) sd_shape(x - 4, y - 4, w + 8, h + 8, focused || fav ? GOLD_LIGHT : 0xA8B4E0);
    sd_shape(x - 2, y - 2, w + 4, h + 4, OUTLINE);
    sd_shape(x, y, w, h, body);
    draw_rect(x, y + 2, 2, h - 4, lighter(body, 0.3f));
    draw_rect(x + w - 2, y + SD_CUT, 2, h - SD_CUT - 2, darker(body, 0.25f));
    draw_rect(x + 2, y + h - 2, w - 4, 2, darker(body, 0.25f));
    /* three gold contacts along the top */
    for (int k = 0; k < 3; k++) {
        int cx = x + 6 + k * 12;
        if (cx + 6 > x + w - SD_CUT) break;
        if (focused) draw_rect(cx - 2, y + 2, 10, 8, OUTLINE);
        draw_rect(cx, y + 2, 6, 6, focused ? CREAM : GOLD_LIGHT);
    }

    /* The art, its frame and the flash stay inside the card's cut corner:
     * the rows beside the slant are drawn one at a time, each clipped where
     * the card's body ends, and the last pass draws all the rows below. */
    for (int row = iy - 2; ; row += 2) {
        bool slant = row < y + SD_CUT;
        if (slant) draw_clip_rect(0, row, x + w - SD_CUT + (row - y), 2);
        else draw_clip_rect(0, row, SCREEN_W, SCREEN_H);
        draw_art(lv, s, ix, iy, iw, ih, sx);
        if (flash && ((int)(platform_time() * 20)) % 2 == 0) draw_rect(ix, iy, iw, ih, 0xFFFFFF);
        if (!slant) break;
    }
    draw_clip_off();
    /* cut the art's top right corner, parallel to the card's */
    for (int i = 0; i < SD_CLIP; i += 2) {
        int edge = ix + iw - SD_CLIP + i; /* where this row of art now ends */
        int row = iy + i - 2, end = ix + iw + 2;
        if (row < y + SD_CUT && end > x + w - SD_CUT + (row - y)) end = x + w - SD_CUT + (row - y);
        draw_rect(edge, row, end - edge, 2, body);
        draw_rect(edge, iy + i, 2, 2, OUTLINE);
    }
    if (fav) icon_draw(ICON_STAR, x - 5, y + 4, 2);

    /* stopped at a game, the big panel shows it; until then just its name */
    if (s->title && lv->card_spot < 0) {
        /* plain outlined text, no plate, so a row of games stays calm
         * (hidden while the big panel is open over them) */
        int w1 = text_w(s->title), w2 = s->title2 ? text_w(s->title2) : 0, th = text_h(s->title);
        int height = s->title2 ? th * 2 - 6 : th;
        int ty = y - height - 6;
        draw_text(s->title, sx - w1 / 2, ty);
        if (s->title2) draw_text(s->title2, sx - w2 / 2, ty + th - 6);
    }
    if (spot_game(lv, s)->folder && (lv->kind == LEVEL_HUB || lv->kind == LEVEL_FAVORITES)) {
        fill_ellipse(x + w - 2, y + h - 4, 6, 6, OUTLINE);
        fill_ellipse(x + w - 2, y + h - 4, 4, 4, 0xD05A9A);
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

enum { PIC_CONSOLE, PIC_STAR, PIC_HOME };

static void card_close(Level *lv)
{
    image_job_cancel(lv->card_job);
    lv->card_job = NULL;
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
}

/* The big name (lines 1-3): two large lines, or a smaller name when all
 * four info lines are in use. */
static void card_name(Level *lv, const char *name)
{
    int info = 0;
    for (int i = 4; i < 8; i++) info += lv->card_lines[i] != NULL;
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
    lv->card_job = image_job_start(g->img, CARD_ART_W, CARD_ART_H, true);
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
        lv->card_pic = PIC_HOME;
        kicker = "Back to";
        name = "My Room";
        for (int c = 0; c < lib->count; c++)
            for (int g = 0; g < lib->consoles[c].count; g++) add_game(&t, lib, c, g);
        snprintf(buf, sizeof buf, lib->count == 1 ? "%d console" : "%d consoles", lib->count);
        card_line(lv, 7, ICON_CONSOLES, buf, CREAM);
    } else if (is_chest(lv, s)) {
        lv->card_pic = PIC_STAR;
        kicker = "My";
        name = "Favorites";
        for (int i = 0; i < lib->favorite_count; i++) {
            const Recent *r = &lib->favorites[i];
            if (r->console >= 0 && (lv->console < 0 || r->console == lv->console))
                add_game(&t, lib, r->console, r->game);
        }
    } else if (s->kind == SPOT_UP) {
        const Console *c = &lib->consoles[lv->console];
        snprintf(lv->card_pic_id, sizeof lv->card_pic_id, "%s", c->id);
        kicker = "Back to";
        name = c->name;
        for (int g = 0; g < c->count; g++) add_game(&t, lib, lv->console, g);
    } else if (lv->kind == LEVEL_HUB && !s->folder) {
        const Console *c = &lib->consoles[s->console];
        snprintf(lv->card_pic_id, sizeof lv->card_pic_id, "%s", c->id);
        kicker = strcmp(c->label, c->name) ? c->label : "Console";
        name = c->name;
        for (int g = 0; g < c->count; g++) add_game(&t, lib, s->console, g);
    } else {
        int home = lv->console < 0 ? 0 : lv->console; /* a folder on the desk: the only console */
        const Console *c = &lib->consoles[home];
        snprintf(lv->card_pic_id, sizeof lv->card_pic_id, "%s", c->id);
        kicker = c->name;
        size_t len = s->folder ? strlen(s->folder) : 0;
        for (int g = 0; g < c->count; g++) {
            const char *f = c->games[g].folder;
            if (f && len && !strncmp(f, s->folder, len) && (f[len] == 0 || f[len] == '/'))
                add_game(&t, lib, home, g);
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
    if (mouth_of(lv, s)) {
        int half = 29 * 2, top = mouth_of(lv, s), mx, ct;
        if (way_console(lv, s) >= 0) desk_cart(way_console(lv, s), &mx, &half, &ct);
        *x = sx - half;
        *y = top;
        *w = 2 * half;
        *h = GROUND_Y - top;
        return;
    }
    if (s->kind != SPOT_GAME) { /* a folder */
        *x = sx - FOLDER_W / 2;
        *y = GROUND_Y - FOLDER_H;
        *w = FOLDER_W;
        *h = FOLDER_H;
        return;
    }
    int stand = s->y < GROUND_Y - 1 ? LEDGE_STAND : STAND_H;
    int iw = s->art ? image_w(s->art) : ART_W, ih = s->art ? image_h(s->art) : ART_H;
    *x = sx - iw / 2 - SD_SIDE;
    *y = s->y - stand - ih - SD_TOP;
    *w = iw + 2 * SD_SIDE;
    *h = ih + SD_TOP + SD_FOOT;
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
    } else if (lv->card_pic == PIC_HOME) {
        desk_home_picture(ax, ay, aw, ah);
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

    /* how to use it, top right (nothing else reaches there) */
    const Spot *on = &lv->spots[lv->card_spot];
    if (on->kind == SPOT_GAME) { /* Up plays, X is for favorites */
        const char *words[] = {lv->card_verb ? lv->card_verb : "Play",
                               spot_game(lv, on)->favorite ? "Unfavorite" : "Favorite"};
        const char *keys[] = {"UP", "X"};
        for (int i = 0; i < 2; i++) {
            Text *t = text_render(words[i], FONT_SMALL, CREAM);
            int by = i ? y + CARD_H - 24 : y + 24; /* X sits low: long names run across the top */
            int bx = CARD_X + CARD_W - 16 - text_w(t);
            draw_text(t, bx, by - text_h(t) / 2 + 2);
            bx -= 6 + (i ? button_icon("X", 0, -1000) : 22);
            button_icon(keys[i], bx, by);
            text_free(t);
        }
    } else { /* a door: Up or X */
        Text *verb = text_render(lv->card_verb ? lv->card_verb : "Play", FONT_SMALL, CREAM);
        Text *or_ = text_render("/", FONT_SMALL, CREAM);
        int by = y + 24;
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
    int sec = section_at(lv, lv->player.x);
    if (lv->kind == LEVEL_HUB && sec < 0) return; /* the desk needs no name */
    char line[160];
    if (sec >= 0) snprintf(line, sizeof line, "%s / %s", lv->title, lv->sections[sec].label);
    else if (lv->kind == LEVEL_FAVORITES || !lv->section_count)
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
    const char *hub[] = {"Y", "Track", "B", "Back", "UP", "In", "L2/R2", "Console", "SEL", "Search", "MENU", "Exit", NULL};
    const char *sections[] = {"UP", "Play", "DOWN", "Pipe", "L1/R1", "Section", "B", "Back", "MENU", "Exit", NULL};
    const char *entrance[] = {"UP", "Play", "DOWN", "Pipe", "B", "Back", "SELECT", "Search", "MENU", "Exit", NULL};
    const char *small[] = {"UP", "Play", "B", "Back", "L2/R2", "Consoles", "MENU", "Exit", NULL};
    const char *one[] = {"Y", "Track", "UP", "In", "DOWN", "Pipe", "SEL", "Search", "MENU", "Exit", NULL};
    if (lv->lib->count == 1) small[4] = "MENU", small[5] = "Exit", small[6] = NULL; /* no other console to go to */
    if (section_at(lv, lv->player.x) >= 0) hint_bar(sections);
    else if (lv->kind == LEVEL_HUB) hint_bar(lv->lib->count == 1 ? one : hub);
    else if (lv->section_count) hint_bar(entrance);
    else hint_bar(small);
}

void level_draw(Level *lv)
{
    manage_assets(lv);
    scenery_begin(&lv->theme, lv->kind == LEVEL_CAVE || lv->kind == LEVEL_FAVORITES);
    draw_background(lv);
    /* On the desk the camera looks up as you go up: the room stays put and
     * everything on the desk slides down. */
    int slid = 0;
    if (lv->kind == LEVEL_HUB) {
        float h = GROUND_Y - lv->player.y;
        if (h > 0) slid = (int)fminf(h * LOOK_UP + h * h * LOOK_UP_MORE, LOOK_UP_MAX) & ~1;
        draw_lift(slid);
    }
    draw_ground_span(lv, 0, SCREEN_W, slid);

    int cam = (int)lv->player.camera;
    bool desk = lv->kind == LEVEL_HUB;
    if (desk) desk_things(lv);
    for (int i = desk ? 1 : 0; i < lv->sign_count; i++) { /* the desk's first is the note on the CRT */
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
            draw_way_back(lv, s, sx, focused, mine);
            break;
        case SPOT_UP: /* one level up: the same folder */
        case SPOT_DOOR:
            if (desk && !s->folder) break; /* a cartridge or the chest: drawn with the desk */
            if (is_chest(lv, s) || is_back_chest(lv, s)) {
                desk_way_back(lv, s->x, -1, focused || mine, mine);
                if (is_back_chest(lv, s) && lv->card_spot < 0 && !mine)
                    plain_name(s->label, sx, GROUND_Y - 156, FOLDER_LABEL_W);
                break;
            }
            /* the folder you're at tips its front open a little */
            draw_folder(lv, s, sx, focused, mine ? fmaxf(0.3f, fminf(1, lv->exit_t * 3)) : focused ? 0.3f : 0, false);
            break;
        case SPOT_NAME: break; /* drawn with the monitor */
        case SPOT_SEARCH:
            if (!desk) draw_magnifier(sx, focused);
            break;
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
    /* the same for dropping into a cartridge or the chest */
    int mouth = exiting ? mouth_of(lv, &lv->spots[lv->exit_spot]) : 0;
    if (mouth && lv->exit_t >= DROP_IN) {
        draw_clip_bottom(mouth);
        in_plug = true;
    }
    player_draw(&lv->player, lv->theme.sky_bottom, mood);
    if (in_plug) draw_clip_off();

    /* Things drawn in front of the player while they go into them */
    if (exiting) {
        const Spot *s = &lv->spots[lv->exit_spot];
        if ((s->kind == SPOT_DOOR || s->kind == SPOT_UP) && !mouth && lv->exit_t > 0.55f) {
            draw_folder(lv, s, s->x - cam, true, 1 - (lv->exit_t - 0.55f) / 0.45f, true);
        }
    }
    draw_lift(0);
    draw_card(lv);

    draw_top_left(lv);
    draw_hints(lv);
    draw_ask(lv);
}
