/* FunyunOS: pick a game by running through a platformer.
 *
 * Levels stack up as you go in: the hub, then a console's world, then a
 * subfolder's cave. B at an entrance goes back out one level; the house door at
 * an entrance goes straight back to the overworld. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "launch.h"
#include "level.h"
#include "library.h"
#include "platform.h"
#include "scenery.h"
#include "search.h"
#include "style.h"
#include "tuning.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#define MAX_DEPTH 3
/* Where FunyunOS remembers the last game, so it comes back to it after
 * you quit the game. Device only. */
#define STATE_FILE SDCARD "/App/FunyunOS/state.txt"

#define FLASH_TIME 1.9f /* how long the time flashes after picking a game */
#define TOAST_TIME 1.6f /* browser: how long "Starting ..." shows */

static Library lib;
static Level levels[MAX_DEPTH];
static int depth;
static Input input;

static Search search;
static bool searching;

/* The timer runs from when FunyunOS opens until you pick a game. */
static double clock_now; /* seconds, counted by frames */
static double timer_start;
static double picked_time;
static float flash;       /* counts down while the time flashes */
static int picked_console = -1, picked_game = -1;
static float toast;       /* browser: counts down while "Starting ..." shows */

static float wipe;        /* 1 = screen covered, counts down to 0 */
static bool launched;     /* a game was handed to Onion: exit with 0 */

static Level *top(void) { return &levels[depth - 1]; }

static void pop_level(void)
{
    if (depth <= 1) return;
    Level *gone = top();
    int console = gone->console;
    char folder[64] = "";
    if (gone->folder) snprintf(folder, sizeof folder, "%s", gone->folder);
    level_free(gone);
    depth--;
    /* Come back out of the door you went in by. */
    int door = level_find_door(top(), console, folder[0] ? folder : NULL);
    level_stand_at(top(), door);
    wipe = 1;
}

/* Straight back to the hub, in front of this console's way in. */
static void go_to_hub(void)
{
    int console = top()->console;
    while (depth > 1) { level_free(top()); depth--; }
    level_stand_at(top(), level_find_door(top(), console, NULL));
    wipe = 1;
}

static void push_world(int console, const char *folder)
{
    if (depth >= MAX_DEPTH) return;
    level_build_world(&levels[depth++], &lib, console, folder);
    wipe = 1;
}

static void push_favorites(void)
{
    if (depth >= MAX_DEPTH) return;
    level_build_favorites(&levels[depth++], &lib);
    wipe = 1;
}

/* Builds hub -> world -> cave for a game and puts the player in front of it.
 * drop: fall from the sky (search), or just stand there (coming back). */
static void go_to_game(int console, int game, bool drop)
{
    while (depth > 1) { level_free(top()); depth--; }
    const char *f = lib.consoles[console].games[game].folder;
    char folder[64] = "";
    if (f) {
        snprintf(folder, sizeof folder, "%s", f);
        char *slash = strchr(folder, '/');
        if (slash) *slash = 0;
    }
    push_world(console, NULL);
    if (folder[0]) push_world(console, folder);
    int spot = level_find_game(top(), console, game);
    if (spot < 0) return;
    level_stand_at(top(), spot);
    if (drop) player_drop(&top()->player, (float)top()->spots[spot].x);
}

/* The die block: a random game from everything (hub), this console
 * (world) or this subfolder (cave). Then drop in front of it, as after a
 * search. */
static void random_game(void)
{
    const Level *lv = top();
    int console = -1, game = -1;
    if (lv->kind == LEVEL_HUB) {
        int r = rand() % lib.games;
        for (int c = 0; c < lib.count && console < 0; c++) {
            if (r < lib.consoles[c].count) { console = c; game = r; }
            else r -= lib.consoles[c].count;
        }
    } else {
        const Console *c = &lib.consoles[lv->console];
        console = lv->console;
        if (lv->kind == LEVEL_WORLD) {
            game = rand() % c->count;
        } else {
            int n = 0;
            size_t len = strlen(lv->folder);
            for (int g = 0; g < c->count; g++) {
                const char *f = c->games[g].folder;
                if (!f || strncmp(f, lv->folder, len) || (f[len] && f[len] != '/')) continue;
                if (rand() % ++n == 0) game = g; /* each one equally likely */
            }
        }
    }
    if (console >= 0 && game >= 0) go_to_game(console, game, true);
}

static void rebuild_hub(void)
{
    float x = levels[0].player.x;
    level_free(&levels[0]);
    level_build_hub(&levels[0], &lib);
    if (depth == 1) player_place(&levels[0].player, x, GROUND_Y, levels[0].width);
}

/* ---- remembering the last game (device) --------------------------------- */

#ifndef __EMSCRIPTEN__
static void save_state(int console, int game)
{
    FILE *f = fopen(STATE_FILE, "w");
    if (!f) return;
    fprintf(f, "%s\n%s\n", lib.consoles[console].id, lib.consoles[console].games[game].path);
    fclose(f);
}
#endif

static void restore_state(void)
{
#ifndef __EMSCRIPTEN__
    FILE *f = fopen(STATE_FILE, "r");
    if (!f) return;
    char id[64] = "", path[1024] = "";
    if (fgets(id, sizeof id, f) && fgets(path, sizeof path, f)) {
        id[strcspn(id, "\n")] = 0;
        path[strcspn(path, "\n")] = 0;
        int c = library_find_console(&lib, id);
        for (int g = 0; c >= 0 && g < lib.consoles[c].count; g++) {
            if (!strcmp(lib.consoles[c].games[g].path, path)) {
                go_to_game(c, g, false);
                wipe = 0;
                break;
            }
        }
    }
    fclose(f);
#endif
}

/* ---- picking and launching ---------------------------------------------- */

static void pick(int console, int game)
{
    picked_time = clock_now - timer_start;
    picked_console = console;
    picked_game = game;
    flash = FLASH_TIME;
}

/* After the flash. Returns false when FunyunOS should exit so Onion can
 * start the game. */
static bool launch_picked(void)
{
    const Console *c = &lib.consoles[picked_console];
    const Game *g = &c->games[picked_game];
#ifdef __EMSCRIPTEN__
    /* The browser can't start games: log what the Miyoo would do, add it
     * to Recent, and start the timer again. */
    char cmd[2048], recent[4096];
    launch_command(c, g, cmd, sizeof cmd);
    launch_recent_entry(c, g, recent, sizeof recent);
    printf("LAUNCH %.1fs: %s\nRECENT: %s\n", picked_time, cmd, recent);
    library_add_recent(&lib, picked_console, picked_game);
    rebuild_hub();
    toast = TOAST_TIME;
    timer_start = clock_now;
    return true;
#else
    save_state(picked_console, picked_game);
    if (launch_game(c, g) != 0) return true;
    launched = true;
    return false;
#endif
}

/* ---- drawing on top of everything ----------------------------------------- */

static void draw_timer(void)
{
    char t[32];
    double shown = flash > 0 ? picked_time : clock_now - timer_start;
    snprintf(t, sizeof t, "%.1fs", shown);
    Text *tx = text_render(t, FONT_MEDIUM, CREAM);
    int w = 92;
    panel(SCREEN_W - w - 8, 8, w, 34, false);
    draw_text(tx, SCREEN_W - 8 - w / 2 - text_w(tx) / 2, 25 - text_h(tx) / 2 + 1);
    text_free(tx);
}

static void draw_flash(void)
{
    if (flash <= 0) return;
    char t[32];
    snprintf(t, sizeof t, "%.1f seconds!", picked_time);
    bool on = ((int)(flash * 8)) % 2 == 0;
    Text *top_line = text_render("You chose a game in", FONT_MEDIUM, CREAM);
    Text *time = text_render(t, FONT_LARGE, on ? GOLD_LIGHT : CREAM);
    int w = (text_w(top_line) > text_w(time) ? text_w(top_line) : text_w(time)) + 48;
    int h = text_h(top_line) + text_h(time) + 34;
    int x = SCREEN_W / 2 - w / 2, y = 104;
    panel(x, y, w, h, on);
    draw_text(top_line, SCREEN_W / 2 - text_w(top_line) / 2, y + 12);
    draw_text(time, SCREEN_W / 2 - text_w(time) / 2, y + 20 + text_h(top_line));
    text_free(top_line);
    text_free(time);
}

static void draw_toast(void)
{
    if (toast <= 0 || picked_console < 0) return;
    char line[200];
    snprintf(line, sizeof line, "On the Miyoo this starts %s", lib.consoles[picked_console].games[picked_game].name);
    Text *t = text_render(line, FONT_SMALL, CREAM);
    int w = text_w(t) + 24;
    panel(SCREEN_W / 2 - w / 2, 56, w, 30, true);
    draw_text(t, SCREEN_W / 2 - text_w(t) / 2, 63);
    text_free(t);
}

static void draw_empty(void)
{
    draw_rect(0, 0, SCREEN_W, SCREEN_H, PANEL);
    draw_text_now("No games found.", FONT_LARGE, CREAM, 40, 180);
    draw_text_now("FunyunOS looks in " SDCARD "/Emu and /Roms.", FONT_SMALL, CREAM, 40, 230);
}

/* A wipe across the screen when moving between levels. */
static void draw_wipe(void)
{
    if (wipe <= 0) return;
    int w = (int)(SCREEN_W * wipe);
    draw_rect(SCREEN_W - w, 0, w, SCREEN_H, 0x1C1828);
    draw_rect(SCREEN_W - w - 6, 0, 6, SCREEN_H, ORANGE);
}

/* ---- one frame ------------------------------------------------------------ */

/* Returns false to quit. */
static bool step(const Input *in, float dt)
{
    if (flash <= 0) clock_now += dt;
    if (wipe > 0) wipe -= dt * 4.5f;
    if (toast > 0) toast -= dt;

    if (flash > 0) {
        flash -= dt;
        if (flash <= 0) return launch_picked();
        return true;
    }

    if (searching) {
        int c, g;
        SearchOutcome out = search_update(&search, in, &c, &g);
        if (out == SEARCH_CANCEL) {
            search_close(&search);
            searching = false;
        } else if (out == SEARCH_GO) {
            search_close(&search);
            searching = false;
            go_to_game(c, g, true);
        }
        return true;
    }

    /* L2/R2: straight to the previous or next console's world. */
    if ((in->pressed[BTN_L2] || in->pressed[BTN_R2]) && !player_busy(&top()->player) && top()->exit_t < 0) {
        int dir = in->pressed[BTN_R2] ? 1 : -1;
        int c = top()->console < 0 ? (dir > 0 ? -1 : 0) : top()->console;
        c = (c + dir + lib.count) % lib.count;
        while (depth > 1) { level_free(top()); depth--; }
        push_world(c, NULL);
        return true;
    }

    Action act = level_update(top(), in, dt);
    switch (act.kind) {
    case ACT_PLAY: {
        const Spot *s = &top()->spots[act.spot];
        pick(s->console, s->game);
        break;
    }
    case ACT_DOOR: {
        const Spot *s = &top()->spots[act.spot];
        if (top()->kind == LEVEL_HUB && s->console < 0) push_favorites();
        else if (top()->kind == LEVEL_HUB) push_world(s->console, NULL);
        else push_world(top()->console, s->folder);
        break;
    }
    case ACT_SEARCH:
        search_open(&search, &lib, top()->console);
        searching = true;
        break;
    case ACT_BACK:
        pop_level();
        break;
    case ACT_HUB:
        go_to_hub();
        break;
    case ACT_RANDOM:
        random_game();
        break;
    case ACT_NONE:
        break;
    }
    return true;
}

static void draw(void)
{
    if (searching) search_draw(&search);
    else level_draw(top());
    if (!searching) draw_timer();
    draw_flash();
    draw_toast();
    draw_wipe();
    platform_present();
}

static bool frame(float dt)
{
    platform_poll_input(&input);
    if (input.quit) return false;
    if (lib.count == 0) {
        draw_empty();
        platform_present();
        return true;
    }
    if (!step(&input, dt)) return false;
    draw();
    return true;
}

#ifdef __EMSCRIPTEN__
/* For automated testing in the browser: runs `frames` frames at exactly
 * 60 a second with the buttons in `held_mask` (bit n = Button n) held down,
 * then draws once. Prints where things ended up. */
EMSCRIPTEN_KEEPALIVE void funyun_test_frames(int frames, int held_mask)
{
    if (lib.count == 0) return;
    static Input prev;
    for (int f = 0; f < frames; f++) {
        Input in;
        memset(&in, 0, sizeof in);
        for (int b = 0; b < BTN_COUNT; b++) {
            bool down = (held_mask >> b) & 1;
            in.held[b] = down;
            in.pressed[b] = down && !prev.held[b];
            in.released[b] = !down && prev.held[b];
        }
        prev = in;
        step(&in, 1.0f / 60.0f);
    }
    draw();
    const Level *lv = top();
    printf("TEST depth=%d level=%s x=%.0f y=%.0f vx=%.0f ground=%d focus=%d searching=%d hits=%d "
           "picked=%d time=%.1f\n",
           depth, lv->title, lv->player.x, lv->player.y, lv->player.vx, lv->player.on_ground, lv->focus,
           searching, searching ? search.hit_count : 0, picked_game, picked_time);
}

/* For tests: pretend it's this hour of the day (-1 for the real clock). */
EMSCRIPTEN_KEEPALIVE void funyun_test_hour(float hour)
{
    scenery_set_test_hour(hour);
    funyun_test_frames(1, 0);
}

/* For tests: types a search query (the search screen must be open). */
EMSCRIPTEN_KEEPALIVE void funyun_test_search(const char *q)
{
    if (searching) search_set_query(&search, q);
}
#endif

int main(void)
{
    if (!platform_init("FunyunOS")) {
        fprintf(stderr, "Could not start graphics\n");
        return 1;
    }
    library_load(&lib, SDCARD);
    srand((unsigned)time(NULL));
    printf("FunyunOS: %d consoles, %d games, %d recent, %d favorites, %d played, %ld minutes played\n",
           lib.count, lib.games, lib.recent_count, lib.favorite_count, lib.played, lib.play_time / 60);
    if (lib.count > 0) {
        level_build_hub(&levels[0], &lib);
        depth = 1;
        restore_state();
    }

    platform_run(frame);

    if (searching) search_close(&search);
    while (depth > 0) level_free(&levels[--depth]);
    library_free(&lib);
    platform_quit();
    /* launch.sh only tells Onion to run cmd_to_run.sh when this is 0. */
    return launched ? 0 : 2;
}
