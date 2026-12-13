/* FunyunOS: pick a game by running through a platformer.
 *
 * Levels stack up as you go in: the hub, then a console's world, then a
 * subfolder's cave. B in a lobby goes back out one level. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "launch.h"
#include "level.h"
#include "library.h"
#include "platform.h"
#include "search.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#define MAX_DEPTH 3
/* Where FunyunOS remembers the last game, so it comes back to it after
 * you quit the game. Device only. */
#define STATE_FILE SDCARD "/App/FunyunOS/state.txt"

static Library lib;
static Level levels[MAX_DEPTH];
static int depth;
static Input input;

static Search search;
static bool searching;

static int chosen_console = -1, chosen_game = -1; /* browser: the launch panel is open */
static double clock_now; /* seconds of play, counted by frames */
static double timer_start;
static bool timing; /* the clock starts at the first button press */
static double reached_in;

static float wipe; /* 1 = screen covered, counts down to 0 */
static bool launched; /* a game was handed to Onion: exit with 0 */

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

static void push_world(int console, const char *folder)
{
    if (depth >= MAX_DEPTH) return;
    level_build_world(&levels[depth++], &lib, console, folder);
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

static void rebuild_hub(void)
{
    float x = levels[0].player.x;
    level_free(&levels[0]);
    level_build_hub(&levels[0], &lib);
    if (depth == 1) player_place(&levels[0].player, x, levels[0].width);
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

/* ---- launching ---------------------------------------------------------- */

/* Returns false when FunyunOS should exit so Onion can start the game. */
static bool play(int console, int game)
{
    reached_in = clock_now - timer_start;
#ifdef __EMSCRIPTEN__
    chosen_console = console;
    chosen_game = game;
    library_add_recent(&lib, console, game);
    return true;
#else
    save_state(console, game);
    if (launch_game(&lib.consoles[console], &lib.consoles[console].games[game]) != 0) return true;
    launched = true;
    return false;
#endif
}

/* Draws s over several lines, breaking after a space or "/" where it can. */
static void draw_wrapped(const char *s, int x, int y, int chars_per_line, Color c)
{
    char line[128];
    int len = (int)strlen(s);
    for (int i = 0; i < len; y += 18) {
        int n = len - i;
        if (n > chars_per_line) {
            n = chars_per_line;
            for (int k = chars_per_line; k > chars_per_line / 2; k--) {
                if (s[i + k - 1] == ' ' || s[i + k - 1] == '/') { n = k; break; }
            }
        }
        snprintf(line, sizeof line, "%.*s", n, s + i);
        draw_text_now(line, FONT_SMALL, c, x, y);
        i += n;
    }
}

static void draw_launch_panel(void)
{
    const Console *c = &lib.consoles[chosen_console];
    const Game *g = &c->games[chosen_game];
    char cmd[2048], recent[4096], line[256];
    launch_command(c, g, cmd, sizeof cmd);
    launch_recent_entry(c, g, recent, sizeof recent);

    fill_round_rect(27, 57, SCREEN_W - 54, SCREEN_H - 114, 12, 0xF2C230);
    fill_round_rect(30, 60, SCREEN_W - 60, SCREEN_H - 120, 10, 0x1A1A24);
    snprintf(line, sizeof line, "Starting %s", g->name);
    draw_text_now(line, FONT_MEDIUM, 0xFFFFFF, 50, 78);
    snprintf(line, sizeof line, "Reached in %.1f s", reached_in);
    draw_text_now(line, FONT_SMALL, 0xF2C230, 50, 108);
    draw_text_now("On the Miyoo, FunyunOS would write this to cmd_to_run.sh and exit:", FONT_SMALL,
                  0xCCCCCC, 50, 140);
    draw_wrapped(cmd, 50, 162, 66, 0xFFFFFF);
    draw_text_now("and add this to the top of recentlist.json:", FONT_SMALL, 0xCCCCCC, 50, 250);
    draw_wrapped(recent, 50, 272, 66, 0xFFFFFF);
    draw_text_now("B: back  (it's in Recent in the hub now)", FONT_MEDIUM, 0xF2C230, 50, SCREEN_H - 96);
}

static void draw_empty(void)
{
    draw_rect(0, 0, SCREEN_W, SCREEN_H, 0x1A1A24);
    draw_text_now("No games found.", FONT_LARGE, 0xFFFFFF, 40, 180);
    draw_text_now("FunyunOS looks for consoles in " SDCARD "/Emu and games in " SDCARD "/Roms.",
                  FONT_SMALL, 0xCCCCCC, 40, 230);
}

/* A wipe across the screen when moving between levels. */
static void draw_wipe(void)
{
    if (wipe <= 0) return;
    int w = (int)(SCREEN_W * wipe);
    draw_rect(SCREEN_W - w, 0, w, SCREEN_H, 0x14141C);
    draw_rect(SCREEN_W - w - 6, 0, 6, SCREEN_H, 0xF07A2A);
}

/* ---- one frame ---------------------------------------------------------- */

/* Returns false to quit. */
static bool step(const Input *in, float dt)
{
    clock_now += dt;
    if (!timing) {
        for (int b = 0; b < BTN_COUNT; b++) {
            if (in->held[b]) { timing = true; timer_start = clock_now - dt; break; }
        }
    }
    if (wipe > 0) wipe -= dt * 4.5f;

    if (chosen_console >= 0) {
        if (in->pressed[BTN_B] || in->pressed[BTN_A]) {
            chosen_console = chosen_game = -1;
            timing = false;
            rebuild_hub();
        }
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
    if ((in->pressed[BTN_L2] || in->pressed[BTN_R2]) && !player_busy(&top()->player)) {
        int dir = in->pressed[BTN_R2] ? 1 : -1;
        int c = top()->kind == LEVEL_HUB ? (dir > 0 ? -1 : 0) : top()->console;
        c = (c + dir + lib.count) % lib.count;
        while (depth > 1) { level_free(top()); depth--; }
        push_world(c, NULL);
        return true;
    }

    Action act = level_update(top(), in, dt);
    switch (act.kind) {
    case ACT_PLAY: {
        const Spot *s = &top()->spots[act.spot];
        return play(s->console, s->game);
    }
    case ACT_DOOR: {
        const Spot *s = &top()->spots[act.spot];
        if (top()->kind == LEVEL_HUB) push_world(s->console, NULL);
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
    case ACT_NONE:
        break;
    }
    return true;
}

static void draw(void)
{
    if (searching) {
        search_draw(&search);
    } else {
        level_draw(top());
        if (chosen_console >= 0) draw_launch_panel();
    }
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
    printf("TEST depth=%d level=%s x=%.0f vx=%.0f y=%.0f focus=%d searching=%d hits=%d chosen=%d\n",
           depth, lv->title, lv->player.x, lv->player.vx, lv->player.y, lv->focus, searching,
           searching ? search.hit_count : 0, chosen_game);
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
    printf("FunyunOS: %d consoles, %d recent games\n", lib.count, lib.recent_count);
    if (lib.count > 0) {
        level_build_hub(&levels[0], &lib);
        depth = 1;
        restore_state();
    }
    timer_start = clock_now;

    platform_run(frame);

    if (searching) search_close(&search);
    while (depth > 0) level_free(&levels[--depth]);
    library_free(&lib);
    platform_quit();
    /* launch.sh only tells Onion to run cmd_to_run.sh when this is 0. */
    return launched ? 0 : 2;
}
