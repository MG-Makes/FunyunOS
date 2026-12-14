#include "level.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
#define EXIT_HUB 0.42f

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

/* A pipe is something to stand on: jump onto it, then press Down. */
static Spot *add_pipe(Level *lv, int x)
{
    Spot *p = add_spot(lv, SPOT_PIPE, x);
    p->y = PIPE_TOP;
    add_platform(lv, x - PIPE_W / 2 - 5, x + PIPE_W / 2 + 5, PIPE_TOP);
    return p;
}

static void add_sign(Level *lv, int x, int w, bool arrow, const char *title, const char *line1,
                     const char *line2)
{
    if (lv->sign_count >= LEVEL_MAX_SIGNS) return;
    Sign *s = &lv->signs[lv->sign_count++];
    s->x = x;
    s->w = w;
    s->arrow = arrow;
    snprintf(s->title, sizeof s->title, "%s", title ? title : "");
    snprintf(s->line1, sizeof s->line1, "%s", line1 ? line1 : "");
    snprintf(s->line2, sizeof s->line2, "%s", line2 ? line2 : "");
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
    snprintf(lv->title, sizeof lv->title, "FunyunOS");

    add_sign(lv, 20, 250, false, "FunyunOS", "Run right to pick", "a game");
    lv->start_x = 150;
    add_spot(lv, SPOT_SEARCH, 300);

    int x = 400;
    int shown = 0;
    for (int i = 0; i < lib->recent_count; i++) {
        if (lib->recents[i].console >= 0) shown++;
    }
    if (shown > 0) {
        add_sign(lv, x, 150, true, "Recent", "", "");
        x += 230;
        /* Each recent game on its own platform, climbing like stairs */
        int step = 0;
        for (int i = 0; i < lib->recent_count; i++) {
            const Recent *r = &lib->recents[i];
            if (r->console < 0) continue;
            int y = GROUND_Y - LEDGE_STEP * (step + 1);
            Spot *s = add_spot(lv, SPOT_GAME, x);
            s->console = r->console;
            s->game = r->game;
            s->y = y;
            add_platform(lv, x - 50, x + 50, y);
            x += 130;
            step++;
        }
        x += 100;
    }

    add_sign(lv, x, 170, true, "Consoles", "", "");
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

    /* Lobby: tube to the hub, start, search, the world's sign */
    Spot *hub = add_spot(lv, SPOT_HUB, 90);
    snprintf(hub->label, sizeof hub->label, "Hub");
    lv->start_x = 210;
    add_spot(lv, SPOT_SEARCH, 330);
    char line[64];
    snprintf(line, sizeof line, "%d games", folder ? n : c->count);
    add_sign(lv, 420, 260, false, folder ? folder : c->label, line, folder_count ? "Pipes and doors" : "");

    int starts[LEVEL_MAX_SECTIONS];
    char labels[LEVEL_MAX_SECTIONS][8];
    int sections = make_sections(c, games, n, starts, labels);

    /* A pipe per section, then a door per subfolder */
    int x = 760;
    int lobby_pipe[LEVEL_MAX_SECTIONS];
    for (int s = 0; s < sections; s++) {
        Spot *p = add_pipe(lv, x);
        snprintf(p->label, sizeof p->label, "%s", labels[s]);
        lobby_pipe[s] = lv->spot_count - 1;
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
        add_sign(lv, x + 10, 110, true, labels[s], "", "");
        Spot *back = add_pipe(lv, x + 180);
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

/* ---- entrances in the hub: cartridges, a disc, a cabinet ---------------- */

typedef enum { ENT_CART, ENT_DISC, ENT_CABINET } EntranceKind;

typedef struct {
    EntranceKind kind;
    int w, h;
    Color body;
} Entrance;

static Entrance entrance_for(const char *id)
{
    if (!strcmp(id, "PS")) return (Entrance){ENT_DISC, 112, 120, 0xD8D8E2};
    if (!strcmp(id, "ARCADE")) return (Entrance){ENT_CABINET, 84, 150, 0x2A5ED8};
    if (!strcmp(id, "GB")) return (Entrance){ENT_CART, 78, 92, 0xB4B4AC};
    if (!strcmp(id, "GBC")) return (Entrance){ENT_CART, 78, 92, 0x6A6676};
    if (!strcmp(id, "GBA")) return (Entrance){ENT_CART, 96, 66, 0x5E5E6C};
    if (!strcmp(id, "FC")) return (Entrance){ENT_CART, 86, 104, 0xA8A8B2};
    if (!strcmp(id, "SFC")) return (Entrance){ENT_CART, 104, 82, 0x9898A4};
    if (!strcmp(id, "MD")) return (Entrance){ENT_CART, 88, 108, 0x2C2C32};
    return (Entrance){ENT_CART, 86, 96, 0x7A7A86};
}

static int spot_top(const Level *lv, const Spot *s); /* below */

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
    case ACT_HUB: return EXIT_HUB;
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
    case ACT_HUB: /* sucked up the tube */
        p->x = lv->exit_x0 + (s->x - lv->exit_x0) * fminf(1, u * 4);
        p->y = lv->exit_y0 - (lv->exit_y0 + 120) * u * u;
        p->stretch = 0.3f;
        break;
    default:
        if (lv->kind == LEVEL_HUB) {
            /* hop up and dive into the cartridge, disc or cabinet */
            int top = spot_top(lv, s);
            float end_y = (float)(top + 90);
            p->x = lv->exit_x0 + (s->x - lv->exit_x0) * u;
            p->y = lv->exit_y0 + (end_y - lv->exit_y0) * u - (lv->exit_y0 - top + 70) * 4 * u * (1 - u);
        } else {
            /* walk into the doorway */
            p->x = lv->exit_x0 + (s->x - lv->exit_x0) * fminf(1, u * 2);
            p->y = GROUND_Y;
            p->on_ground = true;
        }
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
            if (s->kind == SPOT_SEARCH && up) return (Action){ACT_SEARCH, near};
            if (s->kind == SPOT_GAME && up) { start_exit(lv, near, ACT_PLAY); return act; }
            if (s->kind == SPOT_DOOR && up) { start_exit(lv, near, ACT_DOOR); return act; }
            if (s->kind == SPOT_HUB && up) { start_exit(lv, near, ACT_HUB); return act; }
        }
    }

    player_update(p, in, dt, lv->stops, lv->stop_count, lv->plats, lv->plat_count);

    /* Jumping into the magnifier opens search too */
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
                draw_rect(cx - w / 2 - 2, k, w + 4, 6, OUTLINE);
                draw_rect(cx - w / 2, k, w, 6, t->hills);
            }
        }
    } else {
        /* Puffy outlined clouds */
        for (int i = -1; i < 6; i++) {
            int base = (cam_far / 180) + i;
            int cx = base * 180 - cam_far + (base * 53 % 70);
            int cy = 70 + (base * 37 % 90 + 90) % 90;
            Color cloud = mix(t->sky_bottom, 0xFFFFFF, 0.8f);
            Color edge = mix(t->sky_top, OUTLINE, 0.3f);
            fill_ellipse(cx + 30, cy, 36, 12, edge);
            fill_ellipse(cx + 20, cy - 9, 20, 14, edge);
            fill_ellipse(cx + 44, cy - 6, 16, 11, edge);
            fill_ellipse(cx + 30, cy, 34, 10, cloud);
            fill_ellipse(cx + 20, cy - 9, 18, 12, cloud);
            fill_ellipse(cx + 44, cy - 6, 14, 9, cloud);
            draw_rect(cx + 6, cy + 6, 50, 3, mix(cloud, t->sky_bottom, 0.4f));
        }
    }
    /* Rolling hills, stepped like pixel art, with a lit edge */
    int cam_mid = (int)(lv->player.camera * 0.35f);
    for (int col = -1; col < SCREEN_W / 16 + 2; col++) {
        int wx = (cam_mid / 16 + col);
        float h = 70 + 40 * sinf(wx * 0.11f) + 25 * sinf(wx * 0.37f + 1.3f);
        if (lv->kind == LEVEL_CAVE) h += 60;
        int x = col * 16 - cam_mid % 16;
        draw_rect(x, GROUND_Y - (int)h - 2, 16, (int)h + 2, mix(t->hills, OUTLINE, 0.35f));
        draw_rect(x, GROUND_Y - (int)h, 16, (int)h, t->hills);
        draw_rect(x, GROUND_Y - (int)h, 16, 3, lighter(t->hills, 0.18f));
    }
}

/* The ground between screen x0 and x1. */
static void draw_ground_span(const Level *lv, int x0, int x1)
{
    const Theme *t = &lv->theme;
    int cam = (int)lv->player.camera;
    if (x0 < 0) x0 = 0;
    if (x1 > SCREEN_W) x1 = SCREEN_W;
    if (x1 <= x0) return;
    draw_rect(x0, GROUND_Y, x1 - x0, SCREEN_H - GROUND_Y, t->ground);
    int tile = 32;
    for (int i = -1; i < SCREEN_W / tile + 2; i++) {
        int wx = cam / tile + i;
        if (wx % 2 == 0) continue;
        int tx = i * tile - cam % tile;
        for (int k = 0; k < 2; k++) {
            int a = tx + k * tile / 2, b = a + tile, y = GROUND_Y + 10 + k * 26;
            if (a < x0) a = x0;
            if (b > x1) b = x1;
            if (b > a) draw_rect(a, y, b - a, 24, t->ground_dark);
        }
    }
    /* grass on top with an outline under it */
    Color grass = lighter(t->ground, 0.35f);
    draw_rect(x0, GROUND_Y, x1 - x0, 8, grass);
    draw_rect(x0, GROUND_Y + 8, x1 - x0, 2, OUTLINE);
    draw_rect(x0, GROUND_Y, x1 - x0, 2, lighter(grass, 0.3f));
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

static void wood_board(int x, int y, int w, int h)
{
    box(x, y, w, h, 4, WOOD);
    for (int k = 1; k < h / 22; k++) draw_rect(x + 3, y + k * 22, w - 6, 2, WOOD_DARK);
    nail(x + 6, y + 6);
    nail(x + w - 8, y + 6);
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
    if (s->arrow) {
        /* a signpost pointing right */
        int top = GROUND_Y - 150, h = 46, w = s->w;
        post(sx + 20, top + h, GROUND_Y);
        /* the pointed end: widest in the middle */
        for (int i = 0; i <= h / 2 + 2; i++) {
            int len = i * 2 / 3 + 2;
            draw_rect(sx + w - 2, top - 2 + i, len + 2, 1, OUTLINE);
            draw_rect(sx + w - 2, top + h + 1 - i, len + 2, 1, OUTLINE);
        }
        for (int i = 0; i <= h / 2; i++) {
            int len = i * 2 / 3;
            draw_rect(sx + w - 4, top + i, len + 2, 1, WOOD);
            draw_rect(sx + w - 4, top + h - 1 - i, len + 2, 1, i < 3 ? darker(WOOD, 0.22f) : WOOD);
        }
        box(sx, top, w, h, 4, WOOD);
        nail(sx + 6, top + h / 2 - 1);
        Text *t = fit_text(s->title, FONT_MEDIUM, CREAM, w - 20);
        draw_text(t, sx + 14, top + h / 2 - text_h(t) / 2 + 1);
        text_free(t);
        return;
    }
    int top = GROUND_Y - 214, h = 108;
    post(sx + 22, top + h, GROUND_Y);
    post(sx + s->w - 28, top + h, GROUND_Y);
    wood_board(sx, top, s->w, h);
    Text *t = fit_text(s->title, FONT_LARGE, CREAM, s->w - 28);
    draw_text(t, sx + 14, top + 12);
    int y = top + 14 + text_h(t) + 6;
    text_free(t);
    if (s->line1[0]) { draw_text_now(s->line1, FONT_SMALL, INK, sx + 16, y); y += 24; }
    if (s->line2[0]) draw_text_now(s->line2, FONT_SMALL, INK, sx + 16, y);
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

static void draw_pipe(const Spot *s, int sx, bool lit)
{
    draw_pipe_body(sx);
    /* the dark opening, seen from above */
    draw_rect(sx - PIPE_W / 2, PIPE_TOP + 1, PIPE_W, 3, darker(PIPE_COLOR, 0.6f));
    /* the label as a plaque on the front, where standing on top can't hide it */
    plate(s->label, FONT_SMALL, sx, PIPE_TOP + 20, lit);
}

static void draw_hub_tube(const Level *lv, const Spot *s, int sx, bool lit, bool front)
{
    int w = 52, top = 40;
    if (!front) {
        draw_rect(sx - w / 2 - 2, top, w + 4, GROUND_Y - top, OUTLINE);
        draw_rect(sx - w / 2, top, w, GROUND_Y - top, mix(GLASS, lv->theme.sky_bottom, 0.45f));
        /* chevrons rising up the tube */
        float t = (float)platform_time();
        for (int i = 0; i < 5; i++) {
            int y = GROUND_Y - 30 - ((int)(t * 90) + i * 70) % 330;
            if (y < top + 10) continue;
            for (int k = 0; k < 6; k++) {
                draw_rect(sx - 10 + k, y + 5 - k, 4, 2, lighter(GLASS, 0.5f));
                draw_rect(sx + 6 - k, y + 5 - k, 4, 2, lighter(GLASS, 0.5f));
            }
        }
        box(sx - w / 2 - 10, GROUND_Y - 20, w + 20, 20, 4, lit ? GOLD : lv->theme.accent);
        plate(s->label, FONT_MEDIUM, sx, GROUND_Y - 170, lit);
    } else {
        /* the glass in front: two bright streaks */
        draw_rect(sx - w / 2 + 6, top, 5, GROUND_Y - 22 - top, GLASS_LIGHT);
        draw_rect(sx + w / 2 - 12, top, 2, GROUND_Y - 22 - top, GLASS_LIGHT);
    }
}

static void draw_magnifier(int sx, bool lit)
{
    int cy = magnifier_y();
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
    plate("Search", FONT_SMALL, sx, cy - 52, lit);
    /* a little shadow on the ground */
    fill_ellipse(sx, GROUND_Y + 2, 14, 3, darker(0x5DAA56, 0.3f));
}

/* ---- drawing: entrances --------------------------------------------------- */

static void mini_world(int x, int y, int w, int h, const char *id)
{
    Theme t = theme_for(id);
    draw_rect(x - 2, y - 2, w + 4, h + 4, OUTLINE);
    draw_rect(x, y, w, h, t.sky_top);
    draw_rect(x, y + h / 3, w, h / 3, t.sky_bottom);
    fill_ellipse(x + w / 3, y + h - h / 4, w / 3, h / 4, t.hills);
    draw_rect(x, y + h - h / 4, w, h / 4, t.ground);
    draw_rect(x, y + h - h / 4, w, 2, lighter(t.ground, 0.35f));
    console_icon_draw(id, x + w / 2, y + h - h / 4 - 1, 1);
}

static int spot_top(const Level *lv, const Spot *s)
{
    if (s->kind == SPOT_DOOR && lv->kind == LEVEL_HUB) {
        Entrance e = entrance_for(lv->lib->consoles[s->console].id);
        return GROUND_Y - e.h;
    }
    if (s->kind == SPOT_DOOR) return GROUND_Y - 96;
    return GROUND_Y - 100;
}

static void draw_entrance(const Level *lv, const Spot *s, int sx, bool lit)
{
    const char *id = lv->lib->consoles[s->console].id;
    Entrance e = entrance_for(id);
    int x = sx - e.w / 2, top = GROUND_Y - e.h;
    if (lit) fill_round_rect(x - 6, top - 6, e.w + 12, e.h + 6, 10, GOLD);
    switch (e.kind) {
    case ENT_CART:
        box(x, top, e.w, e.h, 6, e.body);
        /* grip ridges and the label with a view of the world inside */
        for (int k = 0; k < 3; k++) draw_rect(x + 8, top + e.h - 14 - k * 6, e.w - 16, 2, darker(e.body, 0.3f));
        mini_world(x + 10, top + 10, e.w - 20, e.h - 40, id);
        break;
    case ENT_DISC: {
        int cx = sx, cy = GROUND_Y - e.h / 2 - 4, r = e.h / 2 - 2;
        draw_rect(sx - 30, GROUND_Y - 10, 60, 10, OUTLINE);
        draw_rect(sx - 28, GROUND_Y - 8, 56, 8, 0x6A6A78);
        fill_ellipse(cx, cy, r + 2, r + 2, OUTLINE);
        fill_ellipse(cx, cy, r, r, e.body);
        /* a rainbow sheen that turns */
        float a = (float)platform_time() * 2.0f;
        Color sheen[3] = {0xFFD6F0, 0xD6F0FF, 0xFFF6C8};
        for (int k = 0; k < 3; k++) {
            float ang = a + k * 2.1f;
            fill_ellipse(cx + (int)(cosf(ang) * r * 0.55f), cy + (int)(sinf(ang) * r * 0.55f), 14, 10, sheen[k]);
        }
        Theme t = theme_for(id);
        fill_ellipse(cx, cy, 24, 24, OUTLINE);
        fill_ellipse(cx, cy, 22, 22, t.accent);
        fill_ellipse(cx, cy, 10, 10, OUTLINE);
        fill_ellipse(cx, cy, 8, 8, 0x14141C);
        break;
    }
    case ENT_CABINET: {
        Theme t = theme_for(id);
        box(x, top, e.w, e.h, 4, e.body);
        box(x + 4, top + 4, e.w - 8, 20, 3, t.accent);      /* marquee */
        mini_world(x + 12, top + 34, e.w - 24, 52, id);     /* screen */
        box(x - 4, top + 96, e.w + 8, 16, 3, darker(e.body, 0.2f)); /* control panel */
        fill_ellipse(x + 20, top + 100, 4, 4, OUTLINE);
        draw_rect(x + 19, top + 100, 3, 8, OUTLINE);
        fill_ellipse(x + 52, top + 104, 4, 3, 0xFF4F7A);
        fill_ellipse(x + 64, top + 104, 4, 3, GOLD);
        break;
    }
    }
    char count[32];
    snprintf(count, sizeof count, "%d games", s->count);
    plate(count, FONT_SMALL, sx, top - 34, lit);
    plate(s->label, FONT_MEDIUM, sx, top - 72, lit);
}

/* A wooden door in a stone arch, for subfolders. open: 0 shut .. 1 open */
static void draw_folder_door(const Spot *s, int sx, bool lit, float open, bool leaf_only)
{
    int w = 66, h = 96, top = GROUND_Y - h;
    if (!leaf_only) {
        if (lit) fill_round_rect(sx - w / 2 - 18, top - 18, w + 36, h + 18, 30, GOLD);
        box(sx - w / 2 - 12, top - 12, w + 24, h + 12, 26, 0x8A8494);
        for (int k = 0; k < 5; k++) draw_rect(sx - w / 2 - 8 + k * 18, top - 8 + (k % 2) * 4, 10, 2, 0x6E6878);
        fill_round_rect(sx - w / 2 - 2, top - 2, w + 4, h + 2, 22, OUTLINE);
        fill_round_rect(sx - w / 2, top, w, h, 20, 0x14101A);
    }
    int lw = (int)(w * (1 - open));
    if (lw > 4) {
        int lx = sx - w / 2;
        fill_round_rect(lx, top, lw, h, lw > 40 ? 20 : 4, WOOD);
        for (int k = 1; k < 4; k++) draw_rect(lx + k * lw / 4, top + 6, 2, h - 6, WOOD_DARK);
        draw_rect(lx, top + 26, lw, 5, OUTLINE);
        draw_rect(lx, top + h - 24, lw, 5, OUTLINE);
        if (lw > 30) {
            fill_ellipse(lx + lw - 10, top + h / 2 + 4, 4, 4, OUTLINE);
            fill_ellipse(lx + lw - 10, top + h / 2 + 4, 2, 2, GOLD);
        }
    }
    if (leaf_only) return;
    char count[32];
    snprintf(count, sizeof count, "%d games", s->count);
    plate(count, FONT_SMALL, sx, top - 46, lit);
    plate(s->label, FONT_MEDIUM, sx, top - 84, lit);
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

static void draw_ledge(const Level *lv, const Platform *pl, int cam)
{
    int x = pl->x0 - cam, w = pl->x1 - pl->x0;
    box(x, pl->y, w, 16, 5, lv->theme.ground);
    draw_rect(x + 2, pl->y, w - 4, 5, lighter(lv->theme.ground, 0.35f));
    /* little hanging roots */
    for (int k = 0; k < 3; k++) draw_rect(x + 18 + k * 28, pl->y + 18, 2, 4 + (k * 3) % 5, OUTLINE);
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
    fill_round_rect(ix - 4, iy - 4, iw + 8, ih + 8, 4, focused ? GOLD : PANEL);
    if (s->art) {
        draw_image(s->art, ix, iy);
    } else {
        /* No box art: a card in the console's colours with its head on it */
        const Console *c = &lv->lib->consoles[s->console];
        Theme t = theme_for(c->id);
        draw_rect(ix, iy, iw, ih, t.sky_top);
        draw_rect(ix, iy + ih - 22, iw, 22, t.ground);
        console_icon_draw(c->id, sx, iy + ih - 26, 1);
    }
    if (flash && ((int)(platform_time() * 20)) % 2 == 0) draw_rect(ix, iy, iw, ih, 0xFFFFFF);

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
    if (spot_game(lv, s)->folder && lv->kind == LEVEL_HUB) {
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
            if (lv->kind == LEVEL_HUB) snprintf(line, sizeof line, "%s (%s)", g->name, lv->lib->consoles[s->console].label);
            else snprintf(line, sizeof line, "%s", g->name);
            break;
        }
        case SPOT_PIPE:
            if (s->is_return) snprintf(line, sizeof line, "Pipe back to the lobby");
            else snprintf(line, sizeof line, "Pipe to %s", s->label);
            break;
        case SPOT_DOOR: snprintf(line, sizeof line, "%s", s->label); break;
        case SPOT_SEARCH: snprintf(line, sizeof line, "Search every console"); break;
        case SPOT_HUB: snprintf(line, sizeof line, "Tube back to the hub"); break;
        }
    } else {
        int sec = section_at(lv, lv->player.x);
        if (sec >= 0) snprintf(line, sizeof line, "%s / %s", lv->title, lv->sections[sec].label);
        else if (lv->kind == LEVEL_HUB) snprintf(line, sizeof line, "FunyunOS");
        else snprintf(line, sizeof line, "%s / Lobby", lv->title);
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
    const char *lobby[] = {"A", "Jump", "UP", "Play", "DOWN", "Pipe", "B", "Back", "SELECT", "Search", NULL};
    const char *small[] = {"A", "Jump", "UP", "Play", "B", "Back", "L2/R2", "Consoles", NULL};
    if (lv->kind == LEVEL_HUB) hint_bar(hub);
    else if (section_at(lv, lv->player.x) >= 0) hint_bar(sections);
    else if (lv->section_count) hint_bar(lobby);
    else hint_bar(small);
}

void level_draw(Level *lv)
{
    manage_assets(lv);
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
        case SPOT_PIPE: draw_pipe(s, sx, focused); break;
        case SPOT_DOOR:
            if (lv->kind == LEVEL_HUB) draw_entrance(lv, s, sx, focused);
            else draw_folder_door(s, sx, focused, mine ? fminf(1, lv->exit_t * 3) : 0, false);
            break;
        case SPOT_SEARCH: draw_magnifier(sx, focused); break;
        case SPOT_HUB: draw_hub_tube(lv, s, sx, focused, false); break;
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
        int sx = s->x - cam;
        if (s->kind == SPOT_HUB) draw_hub_tube(lv, s, sx, true, true);
        if (s->kind == SPOT_DOOR && lv->kind == LEVEL_HUB && lv->exit_t > 0.5f) draw_entrance(lv, s, sx, true);
        if (s->kind == SPOT_DOOR && lv->kind != LEVEL_HUB && lv->exit_t > 0.55f) {
            draw_folder_door(s, sx, true, 1 - (lv->exit_t - 0.55f) / 0.45f, true);
        }
    }

    if (lv->focus >= 0 && !exiting) {
        const Spot *s = &lv->spots[lv->focus];
        int top = -1;
        switch (s->kind) {
        case SPOT_GAME: top = s->y - (s->y < GROUND_Y - 1 ? LEDGE_STAND : STAND_H) - ART_H - 8 - 62; break;
        case SPOT_DOOR: top = spot_top(lv, s) - (lv->kind == LEVEL_HUB ? 80 : 92); break;
        case SPOT_HUB: top = GROUND_Y - 178; break;
        default: break; /* pipes and search: no arrow */
        }
        if (top > 50) draw_marker(s->x - cam, top);
    }

    draw_top_left(lv);
    draw_hints(lv);
}
