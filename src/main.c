/* FunyunOS: pick a game by running through a platformer.
 *
 * Levels stack up as you go in: the hub, then a console's world, then a
 * subfolder's cave. B at an entrance goes back out one level; the door home at
 * an entrance goes straight back to the overworld. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "character.h"
#include "launch.h"
#include "level.h"
#include "library.h"
#include "music.h"
#include "platform.h"
#include "scenery.h"
#include "desk.h"
#include "search.h"
#include "sound.h"
#include "sprites.h"
#include "style.h"
#include "tuning.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#define MAX_DEPTH 3
/* Where FunyunOS remembers the last game, so it comes back to it after
 * you quit the game. Device only. */
#define STATE_FILE SDCARD "/App/FunyunOS/state.txt"
#define LAST_FILE SDCARD "/App/FunyunOS/last_time.txt"
#define MUSIC_FILE SDCARD "/App/FunyunOS/music.txt" /* the song you chose, by file name, or "off" */

#define LOOK_FILE SDCARD "/App/FunyunOS/colours.txt" /* "shell,cap" by colour name */
#define BOOT_FILE SDCARD "/App/FunyunOS/boot.txt" /* "on" or "off"; not there until you're asked */
#define SETUP_SCRIPT SDCARD "/App/FunyunOS/setup.sh"

#define FLASH_TIME 1.9f /* how long the time flashes after picking a game */
#define TOAST_TIME 1.6f /* browser: how long "Starting ..." shows */

static Library lib;
static Level levels[MAX_DEPTH];
static int depth;
static Input input;

static Search search;
static bool searching;
/* The search screen grows out of the monitor (or the search button) it was
 * opened from. */
#define SEARCH_GROW_TIME 0.22f
static float search_t;    /* 0..1 while it grows */
static int from_x, from_y, from_w, from_h;

/* The timer runs from when FunyunOS opens until you pick a game. */
static double clock_now; /* seconds, counted by frames */
static double timer_start;
static double picked_time;
static float flash;       /* counts down while the time flashes */
static int picked_console = -1, picked_game = -1;
static float toast;       /* browser: counts down while "Starting ..." shows */
static float song_toast;  /* counts down while the song name shows after pressing Y */
#define SONG_TOAST_TIME 2.0f

static float wipe;        /* 1 = screen covered, counts down to 0 */
/* The shape the new level opens out of: it says where you've arrived. */
typedef enum { WIPE_CIRCLE, WIPE_HOME, WIPE_STAR, WIPE_DIE, WIPE_LENS, WIPE_FALL } WipeShape;
static WipeShape wipe_shape;
static bool launched;     /* a game was handed to Onion: exit with 0 */

static Level *top(void) { return &levels[depth - 1]; }

static void pop_level(void)
{
    if (depth <= 1) return;
    Level *gone = top();
    /* a favorites room is behind a chest, which belongs to no console */
    int console = gone->kind == LEVEL_FAVORITES ? -1 : gone->console;
    char folder[64] = "";
    if (gone->folder) snprintf(folder, sizeof folder, "%s", gone->folder);
    level_free(gone);
    depth--;
    /* Come back out of the door you went in by. */
    int door = level_find_door(top(), console, folder[0] ? folder : NULL);
    level_stand_at(top(), door);
    wipe = 1;
    wipe_shape = depth == 1 ? WIPE_HOME : WIPE_CIRCLE;
}

/* Straight back to the hub, in front of this console's way in. */
static void go_to_hub(void)
{
    int console = top()->console;
    while (depth > 1) { level_free(top()); depth--; }
    level_stand_at(top(), level_find_door(top(), console, NULL));
    top()->player.arrive_t = ARRIVE_TIME;
    wipe = 1;
    wipe_shape = WIPE_HOME;
}

static void push_world(int console, const char *folder)
{
    if (depth >= MAX_DEPTH) return;
    level_build_world(&levels[depth++], &lib, console, folder);
    top()->player.arrive_t = ARRIVE_TIME;
    wipe = 1;
    wipe_shape = WIPE_CIRCLE;
}

static void push_favorites(int console)
{
    if (depth >= MAX_DEPTH) return;
    level_build_favorites(&levels[depth++], &lib, console);
    top()->player.arrive_t = ARRIVE_TIME;
    wipe = 1;
    wipe_shape = WIPE_STAR;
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

/* The die block: drop in front of the game the level picked and asked
 * about, as after a search. */
static void random_game(void)
{
    /* the level picked it when the die stopped, and asked */
    int console = top()->rand_console, game = top()->rand_game;
    if (console >= 0 && game >= 0) {
        go_to_game(console, game, true);
        wipe_shape = WIPE_DIE;
    }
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

/* ---- the music ------------------------------------------------------------ */

/* The choice is kept in music.txt on the device and in the browser's local
 * storage in the browser (where it can be turned off, then nothing is kept). */
static bool read_song(char *out, size_t size)
{
#ifdef __EMSCRIPTEN__
    const char *v = emscripten_run_script_string(
        "(function(){try{return localStorage.getItem('funyunos_music')||''}catch(e){return ''}})()");
    if (!v || !v[0]) return false;
    snprintf(out, size, "%s", v);
    return true;
#else
    FILE *f = fopen(MUSIC_FILE, "r");
    if (!f) return false;
    bool ok = fgets(out, (int)size, f) != NULL;
    fclose(f);
    out[strcspn(out, "\r\n")] = 0;
    return ok && out[0];
#endif
}

static void save_song(const char *file)
{
#ifdef __EMSCRIPTEN__
    char js[160];
    snprintf(js, sizeof js, "try{localStorage.setItem('funyunos_music','%s')}catch(e){}", file);
    emscripten_run_script(js);
#else
    FILE *f = fopen(MUSIC_FILE, "w");
    if (!f) return;
    fprintf(f, "%s\n", file);
    fclose(f);
#endif
}

/* The song you chose last time, or "Napping on a Cloud" the first time. */
static void start_music(void)
{
    int n = music_scan("music");
    if (n == 0) return;
    char saved[64] = "";
    int pick = -2;
    if (read_song(saved, sizeof saved)) {
        if (!strcmp(saved, "off")) pick = -1;
        for (int i = 0; i < n; i++)
            if (!strcmp(music_file(i), saved)) pick = i;
    }
    if (pick == -2) {
        pick = 0;
        for (int i = 0; i < n; i++)
            if (!strcmp(music_file(i), "napping_on_a_cloud.xm")) pick = i;
    }
    music_select(pick);
}

/* Y: the next song, then off after the last one, then the first again. */
static void next_song(void)
{
    int n = music_count();
    if (n == 0) return;
    int next = music_current() + 1;
    if (next >= n) next = -1;
    music_select(next);
    save_song(music_current() >= 0 ? music_file(music_current()) : "off");
    song_toast = SONG_TOAST_TIME;
}

static void draw_song_toast(void)
{
    if (song_toast <= 0) return;
    char line[100];
    if (music_current() >= 0) snprintf(line, sizeof line, "Music: %s", music_title(music_current()));
    else snprintf(line, sizeof line, "Music: off");
    Text *t = text_render(line, FONT_SMALL, CREAM);
    int w = text_w(t) + 24;
    int cx = SCREEN_W / 2 - 40; /* left of the timer and battery */
    panel(cx - w / 2, 8, w, 30, false);
    draw_text(t, cx - text_w(t) / 2, 15);
    text_free(t);
}

/* ---- picking and launching ---------------------------------------------- */

/* How long you took last time, kept on the card. (A best time could be
 * set once by luck and then never move; the last time always does.) */
static double last_time = -1;  /* shown under the timer */
static double prev_time = -1;  /* the one before this pick, for the comparison */

static void load_last(void)
{
#ifndef __EMSCRIPTEN__
    FILE *f = fopen(LAST_FILE, "r");
    if (!f) return;
    if (fscanf(f, "%lf", &last_time) != 1) last_time = -1;
    fclose(f);
#endif
}

static void save_last(void)
{
#ifndef __EMSCRIPTEN__
    FILE *f = fopen(LAST_FILE, "w");
    if (!f) return;
    fprintf(f, "%.2f\n", last_time);
    fclose(f);
#endif
}

static void pick(int console, int game)
{
    sound_play(SND_PICK);
    picked_time = clock_now - timer_start;
    prev_time = last_time;
    last_time = picked_time;
    save_last();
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

/* ---- battery and Wi-Fi ---------------------------------------------------- */

/* 1 connected, 0 not, -1 no Wi-Fi on this device (the plain Mini). */
static int wifi(void)
{
    static int value = -1;
    static double read_at = -10;
    if (platform_time() - read_at < 5) return value;
    read_at = platform_time();
#ifdef __EMSCRIPTEN__
    value = emscripten_run_script_int("navigator.onLine ? 1 : 0");
#else
    FILE *f = fopen("/sys/class/net/wlan0/operstate", "r");
    value = -1;
    if (f) {
        char state[16] = "";
        value = fgets(state, sizeof state, f) && !strncmp(state, "up", 2);
        fclose(f);
    } else {
        /* a Mini Plus or Flip with Wi-Fi turned off may have no wlan0 */
        FILE *m = fopen("/tmp/deviceModel", "r");
        int model = 0;
        if (m) {
            if (fscanf(m, "%d", &model) == 1 && (model == 354 || model == 285)) value = 0;
            fclose(m);
        }
    }
#endif
    return value;
}

#define STATUS_W 76 /* the panel in the top right corner */

/* Three arcs' worth of steps over a dot; grey with a red slash when off. */
static void draw_wifi(int x, int y, bool on)
{
    Color c = on ? CREAM : 0x6A647C;
    draw_rect(x + 4, y, 12, 2, c);
    draw_rect(x + 2, y + 2, 2, 2, c);
    draw_rect(x + 16, y + 2, 2, 2, c);
    draw_rect(x, y + 4, 2, 2, c);
    draw_rect(x + 18, y + 4, 2, 2, c);
    draw_rect(x + 6, y + 6, 8, 2, c);
    draw_rect(x + 4, y + 8, 2, 2, c);
    draw_rect(x + 14, y + 8, 2, 2, c);
    draw_rect(x + 8, y + 12, 4, 4, c);
    if (on) return;
    for (int i = 0; i < 8; i++) draw_rect(x + 2 + i * 2, y + i * 2, 4, 2, 0xE1463C);
}

/* The charge as a bar, red when low, or a bolt while charging. */
static void draw_charge(int x, int y, int percent)
{
    draw_rect(x, y, 30, 16, CREAM);
    draw_rect(x + 30, y + 4, 4, 8, CREAM);
    draw_rect(x + 2, y + 2, 26, 12, PANEL);
    if (percent == DESK_CHARGING) {
        draw_rect(x + 16, y + 2, 4, 4, 0xFFD640);
        draw_rect(x + 12, y + 6, 8, 4, 0xFFD640);
        draw_rect(x + 10, y + 10, 4, 4, 0xFFD640);
        return;
    }
    int w = (percent * 22 / 100 + 1) & ~1;
    draw_rect(x + 4, y + 4, w, 8, percent <= 20 ? 0xE1463C : 0x60C85A);
}

/* Battery at the far right, Wi-Fi beside it, on every screen. */
static void draw_status(bool in_header)
{
    int percent = desk_battery(), net = wifi();
    int x = SCREEN_W - 8 - STATUS_W, y = 8;
    if (in_header) x -= 16, y = 15; /* search and profile have a header there */
    panel(x, y, STATUS_W, 32, false);
    if (net >= 0) draw_wifi(x + 8, y + 8, net == 1);
    if (percent >= 0) draw_charge(x + 34, y + 8, percent);
}

/* Top right, left of the battery: how long you've taken so far, with a clock, and your best
 * time under it. A game is never more than a few seconds away. */
static void draw_timer(void)
{
    char t[32], b[32] = "";
    double shown = flash > 0 ? picked_time : clock_now - timer_start;
    double last = flash > 0 ? prev_time : last_time;
    snprintf(t, sizeof t, "%.1fs", shown);
    if (last >= 0) snprintf(b, sizeof b, "Last %.1fs", last);
    Text *tx = text_render(t, FONT_MEDIUM, CREAM);
    Text *bx = b[0] ? text_render(b, FONT_SMALL, GOLD_LIGHT) : NULL;
    int w = 30 + 86, h = bx ? 52 : 32;
    if (bx && text_w(bx) + 16 > w) w = text_w(bx) + 16;
    int x = SCREEN_W - 8 - STATUS_W - 8 - w, y = 8;
    panel(x, y, w, h, false);
    icon_draw(ICON_TIME, x + 8, y + 16, 2);
    draw_text(tx, x + w - 8 - text_w(tx), y + 16 - text_h(tx) / 2 + 1);
    if (bx) draw_text(bx, x + w - 8 - text_w(bx), y + 36 - text_h(bx) / 2 + 1);
    text_free(tx);
    text_free(bx);
}

static void draw_flash(void)
{
    if (flash <= 0) return;
    char t[32];
    snprintf(t, sizeof t, "%.1f seconds!", picked_time);
    bool on = ((int)(flash * 8)) % 2 == 0;
    char sub[48];
    bool faster = prev_time >= 0 && picked_time < prev_time - 0.05;
    if (prev_time < 0) snprintf(sub, sizeof sub, "Your first time");
    else if (faster) snprintf(sub, sizeof sub, "%.1fs faster than last time", prev_time - picked_time);
    else if (picked_time > prev_time + 0.05) snprintf(sub, sizeof sub, "%.1fs slower than last time", picked_time - prev_time);
    else snprintf(sub, sizeof sub, "Same as last time");
    Text *top_line = text_render("You chose a game in", FONT_MEDIUM, CREAM);
    Text *time = text_render(t, FONT_LARGE, on ? GOLD_LIGHT : CREAM);
    Text *best = text_render(sub, FONT_MEDIUM, faster ? GOLD_LIGHT : 0xC8BEDA);
    int w = text_w(top_line);
    if (text_w(time) > w) w = text_w(time);
    if (text_w(best) > w) w = text_w(best);
    w += 48;
    int h = text_h(top_line) + text_h(time) + text_h(best) + 30;
    int x = SCREEN_W / 2 - w / 2, y = 96;
    panel(x, y, w, h, on);
    draw_rect(x + 6, y, w - 12, 4, GOLD);
    int ty = y + 12;
    draw_text(top_line, SCREEN_W / 2 - text_w(top_line) / 2, ty);
    ty += text_h(top_line) + 2;
    draw_text(time, SCREEN_W / 2 - text_w(time) / 2, ty);
    ty += text_h(time) - 2;
    draw_text(best, SCREEN_W / 2 - text_w(best) / 2, ty);
    text_free(top_line);
    text_free(time);
    text_free(best);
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

/* Moving between levels: the new level opens out of a shape around the
 * player that says where you've arrived. A circle for a world or cave, the
 * white handheld for the overworld, a star for favorites, a spinning die for a random
 * game and a magnifying glass after a search. */

#define WIPE_MAX_PTS 24

typedef struct { int n; float x[WIPE_MAX_PTS], y[WIPE_MAX_PTS]; } Poly;

static void poly_circle(Poly *p, float cx, float cy, float r)
{
    p->n = 20;
    for (int i = 0; i < p->n; i++) {
        float a = i * 6.2831853f / p->n;
        p->x[i] = cx + r * cosf(a);
        p->y[i] = cy + r * sinf(a);
    }
}

/* The parts of row y inside the polygon, added to spans as x0,x1 pairs. */
static int poly_row(const Poly *p, float y, float *spans, int count)
{
    float xs[WIPE_MAX_PTS];
    int n = 0;
    for (int i = 0; i < p->n; i++) {
        int j = (i + 1) % p->n;
        float y0 = p->y[i], y1 = p->y[j];
        if ((y0 <= y && y < y1) || (y1 <= y && y < y0))
            xs[n++] = p->x[i] + (y - y0) / (y1 - y0) * (p->x[j] - p->x[i]);
    }
    for (int i = 1; i < n; i++) /* sort: n is tiny */
        for (int k = i; k > 0 && xs[k] < xs[k - 1]; k--) { float t = xs[k]; xs[k] = xs[k - 1]; xs[k - 1] = t; }
    for (int i = 0; i + 1 < n; i += 2) { spans[count++] = xs[i]; spans[count++] = xs[i + 1]; }
    return count;
}

/* How far the screen has closed on someone falling off the desk, 0..1. */
static float falling(const Level *lv)
{
    const Player *p = &lv->player;
    if (p->edge <= 0 || p->warp != WARP_NONE || p->y <= GROUND_Y + 1) return 0;
    return fminf(1, (p->y - GROUND_Y) / (SCREEN_H + 60 - GROUND_Y));
}

static void draw_wipe(void)
{
    const Level *lv = top();
    float closing = searching ? 0 : falling(lv);
    if (wipe <= 0 && closing <= 0) return;
    float cx = lv->player.x - lv->player.camera, cy = lv->player.y - 24;
    if (cy < 60) cy = 60;
    float k = 1 - wipe, r = 10 + k * k * 760;
    WipeShape shape = wipe_shape;
    if (closing > 0) { /* a star shrinking onto him as he falls */
        shape = WIPE_STAR;
        cy = fminf(lv->player.y - 24, SCREEN_H - 40);
        r = (1 - closing) * (1 - closing) * 760;
    } else if (shape == WIPE_FALL) { /* and opening where he'll land */
        shape = WIPE_STAR;
        cy = GROUND_Y - 120;
    }

    Poly polys[2];
    int np = 1;
    Poly *p = &polys[0];
    switch (shape) {
    case WIPE_HOME: {
        /* the white handheld on the door home: an upright block with small
         * rounded corners and a bigger round one bottom right */
        static const float hx[] = {-0.72f, -0.62f, 0.62f, 0.72f, 0.72f, 0.42f, -0.62f, -0.72f};
        static const float hy[] = {-0.9f, -1.0f, -1.0f, -0.9f, 0.7f, 1.0f, 1.0f, 0.9f};
        p->n = 8;
        for (int i = 0; i < 8; i++) { p->x[i] = cx + hx[i] * r * 1.1f; p->y[i] = cy + hy[i] * r * 1.1f; }
        break;
    }
    case WIPE_STAR:
        p->n = 10;
        for (int i = 0; i < 10; i++) {
            float a = -1.5707963f + i * 3.1415926f / 5, rr = i % 2 ? r * 0.48f : r * 1.15f;
            p->x[i] = cx + rr * cosf(a);
            p->y[i] = cy + rr * sinf(a);
        }
        break;
    case WIPE_DIE: {
        float a = wipe * 2.4f;
        p->n = 4;
        for (int i = 0; i < 4; i++) {
            float u = a + 0.785398f + i * 1.5707963f;
            p->x[i] = cx + r * 1.2f * cosf(u);
            p->y[i] = cy + r * 1.2f * sinf(u);
        }
        break;
    }
    case WIPE_LENS: {
        poly_circle(p, cx - r * 0.2f, cy - r * 0.2f, r * 0.8f);
        Poly *h = &polys[np++];
        float d = r * 0.16f;
        float ax = cx + r * 0.32f, ay = cy + r * 0.32f, bx = cx + r * 1.05f, by = cy + r * 1.05f;
        h->n = 4;
        h->x[0] = ax + d; h->y[0] = ay - d;
        h->x[1] = bx + d; h->y[1] = by - d;
        h->x[2] = bx - d; h->y[2] = by + d;
        h->x[3] = ax - d; h->y[3] = ay + d;
        break;
    }
    default: poly_circle(p, cx, cy, r); break;
    }

    const Color dark = 0x1C1828;
    for (int y = 0; y < SCREEN_H; y += 2) {
        float spans[WIPE_MAX_PTS * 2];
        int n = 0;
        for (int i = 0; i < np; i++) n = poly_row(&polys[i], y + 1.0f, spans, n);
        /* sort the spans by their start, then cover everything outside them */
        for (int i = 2; i < n; i += 2)
            for (int k2 = i; k2 > 0 && spans[k2] < spans[k2 - 2]; k2 -= 2) {
                float a0 = spans[k2], a1 = spans[k2 + 1];
                spans[k2] = spans[k2 - 2]; spans[k2 + 1] = spans[k2 - 1];
                spans[k2 - 2] = a0; spans[k2 - 1] = a1;
            }
        int x = 0;
        for (int i = 0; i < n; i += 2) {
            int a = (int)spans[i], b = (int)spans[i + 1];
            if (a > x) {
                draw_rect(x, y, a - x, 2, dark);
                draw_rect(a - 4, y, 4, 2, ORANGE); /* a bright rim */
            }
            if (b > x) {
                draw_rect(b, y, 4, 2, ORANGE);
                x = b + 4;
            }
        }
        if (x < SCREEN_W) draw_rect(x, y, SCREEN_W - x, 2, dark);
    }
}

static void draw_screen(void);

/* ---- search growing out of the monitor ----------------------------------- */

/* Where the search screen grows from: the CRT's screen in the overworld, the
 * floating button in a world, or else the middle of the screen. */
static void search_from(const Level *lv)
{
    int cam = (int)lv->player.camera & ~1;
    search_t = 0;
    if (lv->kind == LEVEL_HUB) {
        from_x = -100 - cam; from_y = 48; from_w = 316; from_h = 206;
    } else {
        from_x = SCREEN_W / 2 - 24; from_y = SCREEN_H / 2 - 24; from_w = from_h = 48;
        for (int i = 0; i < lv->spot_count; i++) {
            if (lv->spots[i].kind != SPOT_SEARCH) continue;
            from_x = lv->spots[i].x - cam - 24;
            from_y = GROUND_Y - 122 - 24;
        }
    }
    /* off the screen: come in from that edge */
    if (from_x + from_w < 40) from_x = -from_w + 40;
    if (from_x > SCREEN_W - 40) from_x = SCREEN_W - 40;
}

static void draw_search_growing(void)
{
    float k = 1 - (1 - search_t) * (1 - search_t);
    int x = (int)(from_x * (1 - k)) & ~1, y = (int)(from_y * (1 - k)) & ~1;
    int w = (int)(from_w + (SCREEN_W - from_w) * k) & ~1, h = (int)(from_h + (SCREEN_H - from_h) * k) & ~1;
    level_draw(top());
    draw_rect(x - 4, y - 4, w + 8, h + 8, OUTLINE); /* dark only: a pale edge flickers as a line */
    draw_clip_rect(x, y, w, h);
    draw_screen();
    draw_clip_off();
}

/* ---- the profile menu and the start-on-boot question ----------------------- */

typedef enum { PROFILE_CLOSED, PROFILE_MENU, PROFILE_ASK, PROFILE_LOOK } ProfileScreen;
static ProfileScreen profile;
static int profile_row;    /* menu: 0 your name, 1 customize, 2 start on boot; question: 0 yes, 1 no */
static bool asked_first;   /* the question came up by itself, not from the menu */
static bool boot_failed;   /* the last try to turn it on didn't work */

/* 1 on, 0 off, -1 not asked yet. */
static int read_boot(void)
{
    char v[8] = "";
#ifdef __EMSCRIPTEN__
    const char *s = emscripten_run_script_string(
        "(function(){try{return localStorage.getItem('funyunos_boot')||''}catch(e){return ''}})()");
    if (s) snprintf(v, sizeof v, "%s", s);
#else
    FILE *f = fopen(BOOT_FILE, "r");
    if (f) {
        if (!fgets(v, sizeof v, f)) v[0] = 0;
        fclose(f);
        v[strcspn(v, "\r\n")] = 0;
    }
#endif
    return !strcmp(v, "on") ? 1 : !strcmp(v, "off") ? 0 : -1;
}

/* setup.sh adds or removes our files and remembers the answer. */
static bool set_boot(bool on)
{
#ifdef __EMSCRIPTEN__
    emscripten_run_script(on ? "try{localStorage.setItem('funyunos_boot','on')}catch(e){}"
                             : "try{localStorage.setItem('funyunos_boot','off')}catch(e){}");
    return true;
#else
    return system(on ? "sh " SETUP_SCRIPT " on" : "sh " SETUP_SCRIPT " off") == 0;
#endif
}

static int boot_on; /* read_boot, kept so it isn't read every frame */

/* ---- the colours ----------------------------------------------------------- */

/* Each part's swatches: two rows of 12. */
#define SWATCH_COLS 12
static int saved_look[2] = {LOOK_WHITE, LOOK_RED}; /* handheld, cap */
static int new_look[2];
static int look_part; /* 0 handheld, 1 cap: where the cursor is */
static int look_cur[2]; /* the swatch under the cursor in each part */

static void load_look(void)
{
    char v[48] = "";
#ifdef __EMSCRIPTEN__
    const char *s = emscripten_run_script_string(
        "(function(){try{return localStorage.getItem('funyunos_colours')||''}catch(e){return ''}})()");
    if (s) snprintf(v, sizeof v, "%s", s);
#else
    FILE *f = fopen(LOOK_FILE, "r");
    if (f) {
        if (!fgets(v, sizeof v, f)) v[0] = 0;
        fclose(f);
        v[strcspn(v, "\r\n")] = 0;
    }
#endif
    char *comma = strchr(v, ',');
    if (comma) {
        *comma = 0;
        saved_look[0] = look_colour(v, LOOK_WHITE);
        saved_look[1] = look_colour(comma + 1, LOOK_RED);
    }
    character_set_look(saved_look[0], saved_look[1]);
}

static void save_look(void)
{
    const char *shell = LOOK_LIST[saved_look[0]].name, *cap = LOOK_LIST[saved_look[1]].name;
#ifdef __EMSCRIPTEN__
    char js[160];
    snprintf(js, sizeof js, "try{localStorage.setItem('funyunos_colours','%s,%s')}catch(e){}", shell, cap);
    emscripten_run_script(js);
#else
    FILE *f = fopen(LOOK_FILE, "w");
    if (!f) return;
    fprintf(f, "%s,%s\n", shell, cap);
    fclose(f);
#endif
}

/* The D-pad moves the cursor and A tries its colour. Left and Right go
 * along a row and wrap. Up and Down go between a part's two rows, then on to
 * the other part. Y keeps the colours, B leaves them as they were. */
static void look_update(const Input *in)
{
    if (in->pressed[BTN_Y] || in->pressed[BTN_B]) {
        if (in->pressed[BTN_Y]) {
            memcpy(saved_look, new_look, sizeof saved_look);
            character_set_look(saved_look[0], saved_look[1]);
            save_look();
        }
        sound_play(in->pressed[BTN_Y] ? SND_PICK : SND_TICK);
        profile = PROFILE_MENU;
        profile_row = 1;
        return;
    }
    if (in->pressed[BTN_A]) {
        new_look[look_part] = look_cur[look_part];
        sound_play(SND_OPEN);
        return;
    }
    int *cur = &look_cur[look_part], row = *cur / SWATCH_COLS, col = *cur % SWATCH_COLS;
    int dx = in->pressed[BTN_RIGHT] - in->pressed[BTN_LEFT];
    if (dx) {
        *cur = row * SWATCH_COLS + (col + dx + SWATCH_COLS) % SWATCH_COLS;
    } else if (in->pressed[BTN_DOWN]) {
        if (row == 0) *cur += SWATCH_COLS;
        else if (look_part == 0) { look_part = 1; look_cur[1] = col; }
        else return;
    } else if (in->pressed[BTN_UP]) {
        if (row == 1) *cur -= SWATCH_COLS;
        else if (look_part == 1) { look_part = 0; look_cur[0] = SWATCH_COLS + col; }
        else return;
    } else {
        return;
    }
    sound_play(SND_TICK);
}

static void draw_look(void)
{
    screen_header(true);
    draw_text_now("Customize your MM", FONT_MEDIUM, CREAM, SCREEN_TEXT_X, 16);
    /* what you have and what you'd get, side by side */
    panel(18, 64, 604, 166, false);
    fill_round_rect(24, 70, 592, 154, 6, 0x8A6478);
    draw_text_now("Now", FONT_SMALL, CREAM, 44, 80);
    draw_text_now("New", FONT_SMALL, CREAM, 560, 80);
    draw_text_now(">", FONT_LARGE, CREAM, 310, 134);
    Pose pose = {ANIM_STAND, 0, 1, 0, 0, MOOD_NORMAL};
    for (int i = 0; i < 2; i++) {
        const int *l = i ? new_look : saved_look;
        int x = i ? 450 : 190;
        fill_ellipse(x, 214, 52, 6, 0x5C4054);
        character_set_look(l[0], l[1]);
        character_draw_scaled(x, 216, &pose, CHARACTER_NORMAL, 4);
    }
    character_set_look(saved_look[0], saved_look[1]);
    for (int part = 0; part < 2; part++) {
        int y = 240 + part * 104;
        bool on = part == look_part;
        panel(18, y, 604, 96, on);
        draw_text_now(part ? "Cap" : "Handheld", FONT_SMALL, on ? GOLD_LIGHT : CREAM, 34, y + 8);
        Text *t = text_render(LOOK_LIST[on ? look_cur[part] : new_look[part]].name, FONT_SMALL, CREAM);
        draw_text(t, 606 - text_w(t), y + 8);
        text_free(t);
        for (int i = 0; i < LOOK_COLOURS; i++) {
            int x = 42 + i % SWATCH_COLS * 48, sy = y + 30 + i / SWATCH_COLS * 32;
            /* gold: the colour you've chosen. White: where the cursor is. */
            if (i == new_look[part]) fill_round_rect(x - 4, sy - 4, 36, 34, 8, GOLD);
            if (on && i == look_cur[part]) fill_round_rect(x - 2, sy - 2, 32, 30, 7, CREAM);
            fill_round_rect(x, sy, 28, 26, 6, OUTLINE);
            fill_round_rect(x + 2, sy + 2, 24, 22, 4, LOOK_LIST[i].rgb);
        }
    }
    const char *hints[] = {"UP", "Pick", "A", "Select", "Y", "Save & exit", "B", "Cancel", NULL};
    hint_bar(hints);
}

static void profile_update(const Input *in)
{
    if (profile == PROFILE_LOOK) {
        look_update(in);
        return;
    }
    if (profile == PROFILE_MENU) {
        if (in->pressed[BTN_UP] || in->pressed[BTN_DOWN]) {
            profile_row = (profile_row + (in->pressed[BTN_DOWN] ? 1 : 2)) % 3;
            sound_play(SND_TICK);
        }
        if (in->pressed[BTN_B]) profile = PROFILE_CLOSED;
        if (!in->pressed[BTN_A]) return;
        sound_play(SND_OPEN);
        if (profile_row == 1) {
            profile = PROFILE_LOOK;
            memcpy(new_look, saved_look, sizeof new_look);
            memcpy(look_cur, saved_look, sizeof look_cur);
            look_part = 0;
            return;
        }
        if (profile_row == 2) {
            profile = PROFILE_ASK;
            profile_row = 0;
            boot_failed = false;
            return;
        }
        profile = PROFILE_CLOSED;
        search_from(top());
        search_open_name(&search, desk_name());
        searching = true;
        return;
    }
    /* the question: pick Yes or No. B is No the first time; from the menu it
     * goes back without changing anything. */
    if (in->pressed[BTN_UP] || in->pressed[BTN_DOWN]) { profile_row = !profile_row; sound_play(SND_TICK); }
    bool a = in->pressed[BTN_A], b = in->pressed[BTN_B];
    if (!a && !b) return;
    if (b && !asked_first) {
        profile = PROFILE_MENU;
        profile_row = 2;
        return;
    }
    bool yes = a && profile_row == 0;
    sound_play(yes ? SND_PICK : SND_TICK);
    boot_failed = !set_boot(yes);
    if (boot_failed && yes) { sound_play(SND_BONK); set_boot(false); }
    boot_on = read_boot() == 1;
    profile_row = 2;
    if (asked_first && !boot_failed) {
        profile = PROFILE_CLOSED;
        timer_start = clock_now; /* answering doesn't count against you */
    } else {
        profile = PROFILE_MENU;
    }
    asked_first = false;
}

/* Drawn like the search screen: header, rows, button bar. */
static void profile_row_draw(const char *label, int y, bool sel)
{
    panel(SCREEN_ROW_X, y, SCREEN_W - 2 * SCREEN_ROW_X, 32, sel);
    Text *t = text_render(label, FONT_SMALL, sel ? GOLD_LIGHT : CREAM);
    draw_text(t, SCREEN_TEXT_X + 4, y + 16 - text_h(t) / 2 + 2);
    text_free(t);
}

static void draw_profile(void)
{
    if (profile == PROFILE_LOOK) {
        draw_look();
        return;
    }
    screen_header(true);
    draw_text_now(profile == PROFILE_ASK ? "Start on boot" : "Profile", FONT_MEDIUM, CREAM, SCREEN_TEXT_X, 16);
    if (profile == PROFILE_ASK) {
        static const char *const lines[] = {
            "Would you like the option to start FunyunOS when",
            "you turn on, and return to it after games?",
            "This won't change any of your settings, and you",
            "can change this any time in your FunyunOS Profile.",
        };
        for (int i = 0; i < 4; i++) draw_text_now(lines[i], FONT_SMALL, CREAM, 28, 72 + i * 24);
        profile_row_draw("Yes", 188, profile_row == 0);
        profile_row_draw("No", 226, profile_row == 1);
        const char *first[] = {"UP", "Pick", "A", "Choose", "B", "No", NULL};
        const char *later[] = {"UP", "Pick", "A", "Choose", "B", "Back", NULL};
        hint_bar(asked_first ? first : later);
        return;
    }
    profile_row_draw("Your name", 64, profile_row == 0);
    profile_row_draw("Customize your MM", 102, profile_row == 1);
    profile_row_draw(boot_on ? "Start on boot: On" : "Start on boot: Off", 140, profile_row == 2);
    if (boot_failed) draw_text_now("That didn't work on this device.", FONT_SMALL, ORANGE, 28, 186);
    const char *menu[] = {"UP", "Pick", "A", "Choose", "B", "Close", NULL};
    hint_bar(menu);
}

/* The screen on top of the level: profile or search. */
static void draw_screen(void)
{
    if (profile != PROFILE_CLOSED) draw_profile();
    else search_draw(&search);
}

/* ---- one frame ------------------------------------------------------------ */

/* Returns false to quit. */
static bool step(const Input *in, float dt)
{
    if (flash <= 0 && profile == PROFILE_CLOSED) clock_now += dt;
    if (wipe > 0) wipe -= dt * 4.0f;
    if (toast > 0) toast -= dt;
    if (song_toast > 0) song_toast -= dt;

    if (flash > 0) {
        flash -= dt;
        if (flash <= 0) return launch_picked();
        return true;
    }

#ifndef __EMSCRIPTEN__
    /* Menu leaves FunyunOS for Onion's own menu (search uses it to close) */
    if (!searching && in->pressed[BTN_MENU]) return false;
#endif

    if (profile != PROFILE_CLOSED) {
        if (search_t < 1) search_t += dt / SEARCH_GROW_TIME;
        profile_update(in);
        return true;
    }

    if (searching) {
        if (search_t < 1) search_t += dt / SEARCH_GROW_TIME;
        int c, g;
        SearchOutcome out = search_update(&search, in, &c, &g);
        if (out == SEARCH_CANCEL) {
            search_close(&search);
            searching = false;
        } else if (out == SEARCH_GO && search.naming) {
            desk_set_name(search.query);
            search_close(&search);
            searching = false;
        } else if (out == SEARCH_GO) {
            search_close(&search);
            searching = false;
            go_to_game(c, g, true);
            wipe_shape = WIPE_LENS;
        }
        return true;
    }

    if (in->pressed[BTN_Y]) next_song();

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
    if (top()->player.fell) {
        top()->player.fell = false;
        wipe = 1;
        wipe_shape = WIPE_FALL;
    }
    switch (act.kind) {
    case ACT_PLAY: {
        const Spot *s = &top()->spots[act.spot];
        pick(s->console, s->game);
        break;
    }
    case ACT_FAVORITE: {
        const Spot *s = &top()->spots[act.spot];
        int now = library_toggle_favorite(&lib, SDCARD, s->console, s->game);
        if (now < 0) { sound_play(SND_BONK); break; }
        sound_play(now ? SND_OPEN : SND_TICK);
        for (int i = 0; i < depth; i++) level_favorites_changed(&levels[i]);
        break;
    }
    case ACT_DOOR: {
        const Spot *s = &top()->spots[act.spot];
        if (!s->folder && s->console < 0) push_favorites(top()->console); /* a chest */
        else if (top()->kind == LEVEL_HUB) push_world(s->console, NULL);
        else push_world(top()->console, s->folder);
        break;
    }
    case ACT_SEARCH:
        search_from(top());
        search_open(&search, &lib, top()->console);
        searching = true;
        sound_play(SND_OPEN);
        break;
    case ACT_NAME:
        search_from(top());
        sound_play(SND_OPEN);
        profile = PROFILE_MENU;
        profile_row = 0;
        boot_failed = false;
        boot_on = read_boot() == 1;
        sound_play(SND_OPEN);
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
    bool screen = searching || profile != PROFILE_CLOSED;
    if (screen && search_t < 1) draw_search_growing();
    else if (screen) draw_screen();
    else level_draw(top());
    if (!screen) draw_timer();
    draw_status(screen);
    draw_flash();
    draw_toast();
    draw_song_toast();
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
    extern long rect_count, blit_count;
    rect_count = blit_count = 0;
    draw();
    printf("DRAW rects=%ld blits=%ld\n", rect_count, blit_count);
    const Level *lv = top();
    printf("TEST depth=%d level=%s x=%.0f y=%.0f vx=%.0f ground=%d focus=%d searching=%d hits=%d "
           "picked=%d time=%.1f music=%s\n",
           depth, lv->title, lv->player.x, lv->player.y, lv->player.vx, lv->player.on_ground, lv->focus,
           searching, searching ? search.hit_count : 0, picked_game, picked_time,
           music_current() >= 0 ? music_file(music_current()) : "off");
    printf("PROFILE screen=%d row=%d boot=%d\n", profile, profile_row, read_boot());
}

/* For tests: pretend it's this hour of the day (-1 for the real clock). */
EMSCRIPTEN_KEEPALIVE void funyun_test_hour(float hour)
{
    scenery_set_test_hour(hour);
    funyun_test_frames(1, 0);
}

/* For tests: the battery the toy robot shows. */
EMSCRIPTEN_KEEPALIVE void funyun_test_battery(int percent) { desk_test_battery(percent); }

/* For tests: types a search query (the search screen must be open). */
EMSCRIPTEN_KEEPALIVE void funyun_test_search(const char *q)
{
    if (searching) search_set_query(&search, q);
}
#endif

int main(int argc, char **argv)
{
    /* run.sh passes --back after a game: start in front of that game.
     * Otherwise (turned on, opened from Apps) start in the overworld. */
    bool back = argc > 1 && !strcmp(argv[1], "--back");
    if (!platform_init("FunyunOS")) {
        fprintf(stderr, "Could not start graphics\n");
        return 1;
    }
    start_music();
    load_look();
    double load_start = platform_time();
    library_load(&lib, SDCARD);
    printf("FunyunOS: read the card in %.2f s\n", platform_time() - load_start);
    fflush(stdout);
    srand((unsigned)time(NULL));
    printf("FunyunOS: %d consoles, %d games, %d recent, %d favorites, %d played, %ld minutes played\n",
           lib.count, lib.games, lib.recent_count, lib.favorite_count, lib.played, lib.play_time / 60);
    if (lib.count > 0) {
        level_build_hub(&levels[0], &lib);
        depth = 1;
        if (back) restore_state();
        load_last();
        /* the first time: ask about starting on boot */
        if (read_boot() < 0) {
            profile = PROFILE_ASK;
            asked_first = true;
            search_t = 1;
        }
    }

    platform_run(frame);

    if (searching) search_close(&search);
    while (depth > 0) level_free(&levels[--depth]);
    library_free(&lib);
    platform_quit();
    /* launch.sh only tells Onion to run cmd_to_run.sh when this is 0. */
    return launched ? 0 : 2;
}
