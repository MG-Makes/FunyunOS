/* FunyunOS: pick a game by running through a platformer.
 *
 * Levels stack up as you go in: the hub, then a console's world, then a
 * subfolder's cave. B at an entrance goes back out one level; the door home at
 * an entrance goes straight back to the overworld. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#include "appicon.h"
#include "character.h"
#include "clock.h"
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
#include "computer.h"
#include "style.h"
#include "tuning.h"
#include "update.h"
#include "wifi.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#define MAX_DEPTH 3
/* Where FunyunOS remembers the last game, so it comes back to it after
 * you quit the game. Device only. */
#define STATE_FILE SDCARD "/App/FunyunOS/state.txt"
#define LAST_FILE SDCARD "/App/FunyunOS/last_time.txt"
#define MUSIC_FILE SDCARD "/App/FunyunOS/music.txt" /* the song you chose, by file name, or "off" */
#define VOLUME_FILE SDCARD "/App/FunyunOS/volume.txt" /* the music's volume, 0 to 10 */

#define ICON_FILE SDCARD "/App/FunyunOS/icon.png" /* what Onion shows in Apps */
#define LOOK_FILE SDCARD "/App/FunyunOS/colours.txt" /* "shell,cap" by colour name */
#define COMPUTER_FILE SDCARD "/App/FunyunOS/computer.txt" /* MSDOS or WIN95 */
#define ORDER_FILE SDCARD "/App/FunyunOS/console_order.txt" /* "GBA/GB/MD", see library_order */
#define BOOT_FILE SDCARD "/App/FunyunOS/boot.txt" /* "on" or "off"; not there until you're asked */
#define ROOM_FILE SDCARD "/App/FunyunOS/room.txt" /* one of ROOM_NAMES */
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
static bool reopen;       /* install an update now: exit with 3 */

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
    char folder[64] = ""; /* with one console, its folders are on the desk */
    if (lib.count == 1 && top()->folder) snprintf(folder, sizeof folder, "%s", top()->folder);
    while (depth > 1) { level_free(top()); depth--; }
    level_stand_at(top(), level_find_door(top(), console, folder[0] ? folder : NULL));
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
    if (lib.count > 1) push_world(console, NULL);
    else { wipe = 1; wipe_shape = WIPE_CIRCLE; } /* its games are on the desk */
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

static void load_volume(void)
{
    int v = MUSIC_VOLUME_START;
#ifdef __EMSCRIPTEN__
    v = emscripten_run_script_int("(function(){try{var v=localStorage.getItem('funyunos_volume');return v===null?7:+v}catch(e){return 7}})()");
#else
    FILE *f = fopen(VOLUME_FILE, "r");
    if (f) {
        if (fscanf(f, "%d", &v) != 1) v = MUSIC_VOLUME_START;
        fclose(f);
    }
#endif
    music_set_volume(v);
}

static void save_volume(void)
{
#ifdef __EMSCRIPTEN__
    char js[120];
    snprintf(js, sizeof js, "try{localStorage.setItem('funyunos_volume','%d')}catch(e){}", music_volume());
    emscripten_run_script(js);
#else
    FILE *f = fopen(VOLUME_FILE, "w");
    if (!f) return;
    fprintf(f, "%d\n", music_volume());
    fclose(f);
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
    load_volume();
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

static bool toast_volume; /* the note at the top is about the volume, not the song */
static bool toast_update; /* ... or about the update that was just installed */

/* The next song (step 1) or the one before (-1). "No music" is one of the
 * tracks: it comes after the last song and before the first. */
static void change_song(int step)
{
    int tracks = music_count() + 1;
    if (tracks < 2) return;
    music_select((music_current() + 1 + step + tracks) % tracks - 1);
    save_song(music_current() >= 0 ? music_file(music_current()) : "off");
    song_toast = SONG_TOAST_TIME;
    toast_volume = toast_update = false;
}

/* The cassette player's buttons, pressed by jumping on them. */
static void player_button(int b)
{
    desk_player_press(b);
    sound_play(SND_TICK);
    if (b == PLAYER_PREV || b == PLAYER_NEXT) {
        change_song(b == PLAYER_NEXT ? 1 : -1);
        return;
    }
    music_set_volume(music_volume() + (b == PLAYER_LOUDER ? 1 : -1));
    save_volume();
    song_toast = SONG_TOAST_TIME;
    toast_volume = true;
    toast_update = false;
}

static void draw_song_toast(void)
{
    if (song_toast <= 0) return;
    char line[100];
    if (toast_update) snprintf(line, sizeof line, "Updated to " FUNYUN_VERSION);
    else if (toast_volume) snprintf(line, sizeof line, "Volume: %d", music_volume());
    else if (music_current() >= 0) snprintf(line, sizeof line, "Music: %s", music_title(music_current()));
    else snprintf(line, sizeof line, "No music");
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

#define STATUS_W 76 /* the panel in the top right corner */

/* A dot and two bands: as many are lit as the modem on the desk has bars (1 to
 * 3), the rest grey. All grey with a red slash when off. */
static void draw_wifi(int x, int y, int level)
{
    Color grey = 0x6A647C;
    Color c = level >= 3 ? CREAM : grey;
    draw_rect(x + 4, y, 12, 2, c);
    draw_rect(x + 2, y + 2, 2, 2, c);
    draw_rect(x + 16, y + 2, 2, 2, c);
    draw_rect(x, y + 4, 2, 2, c);
    draw_rect(x + 18, y + 4, 2, 2, c);
    c = level >= 2 ? CREAM : grey;
    draw_rect(x + 6, y + 6, 8, 2, c);
    draw_rect(x + 4, y + 8, 2, 2, c);
    draw_rect(x + 14, y + 8, 2, 2, c);
    draw_rect(x + 8, y + 12, 4, 4, level >= 1 ? CREAM : grey);
    if (level > 0) return;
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
    int percent = desk_battery(), net = desk_wifi();
    int x = SCREEN_W - 8 - STATUS_W, y = 8;
    if (in_header) computer_status(STATUS_W, 32, &x, &y);
    else panel(x, y, STATUS_W, 32, false);
    if (net >= 0) draw_wifi(x + 8, y + 8, net);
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

/* ---- the setup menu and the start-on-boot question ----------------------- */

typedef enum { PROFILE_CLOSED, PROFILE_MENU, PROFILE_ASK, PROFILE_LOOK, PROFILE_ORDER, PROFILE_WELCOME, PROFILE_ROOM, PROFILE_STYLE, PROFILE_UPDATE } ProfileScreen;
static ProfileScreen profile;
static int profile_row;    /* the menu: a MenuRow; the boot question: 0 yes, 1 no */
typedef enum { ROW_NAME, ROW_LOOK, ROW_WIFI, ROW_UPDATE, ROW_ROOM, ROW_STYLE, ROW_ORDER, ROW_BOOT, ROW_COUNT } MenuRow;
static bool asked_first;   /* the question came up by itself, not from the menu */
static bool boot_failed;   /* the last try to turn it on didn't work */
static bool wifi_failed;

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
#ifndef __EMSCRIPTEN__
    /* Updating the app puts the white and red icon back, so check each time.
     * With those colours the icon that ships is already right. */
    if (saved_look[0] != LOOK_WHITE || saved_look[1] != LOOK_RED) appicon_update(ICON_FILE);
#endif
}

static void save_look(void)
{
    const char *shell = LOOK_LIST[saved_look[0]].name, *cap = LOOK_LIST[saved_look[1]].name;
#ifdef __EMSCRIPTEN__
    char js[160];
    snprintf(js, sizeof js, "try{localStorage.setItem('funyunos_colours','%s,%s')}catch(e){}", shell, cap);
    emscripten_run_script(js);
#else
    appicon_update(ICON_FILE);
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
        profile_row = ROW_LOOK;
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
    const ComputerColors *ui = computer_colors();
    computer_screen(HEAD_SETUP, "Customize your MM");
    /* what you have and what you'd get, side by side */
    computer_group(18, 60, 604, 170, false);
    draw_rect(24, 66, 592, 158, ui->backdrop);
    draw_text_now("Now", FONT_SMALL, 0xFFFFFF, 44, 80);
    draw_text_now("New", FONT_SMALL, 0xFFFFFF, 560, 80);
    draw_text_now(">", FONT_LARGE, 0xFFFFFF, 310, 134);
    Pose pose = {ANIM_STAND, 0, 1, 0, 0, MOOD_NORMAL};
    for (int i = 0; i < 2; i++) {
        const int *l = i ? new_look : saved_look;
        int x = i ? 450 : 190;
        fill_ellipse(x, 214, 52, 6, darker(ui->backdrop, 0.4f));
        character_set_look(l[0], l[1]);
        character_draw_scaled(x, 216, &pose, CHARACTER_NORMAL, 4);
    }
    character_set_look(saved_look[0], saved_look[1]);
    for (int part = 0; part < 2; part++) {
        int y = 240 + part * 104;
        bool on = part == look_part;
        computer_group(18, y, 604, 98, on);
        draw_text_now(part ? "Cap" : "Handheld", FONT_SMALL, on ? ui->title : ui->text, 34, y + 8);
        Text *t = text_render(LOOK_LIST[on ? look_cur[part] : new_look[part]].name, FONT_SMALL, ui->text);
        draw_text(t, 606 - text_w(t), y + 8);
        text_free(t);
        for (int i = 0; i < LOOK_COLOURS; i++) {
            int x = 42 + i % SWATCH_COLS * 48, sy = y + 30 + i / SWATCH_COLS * 32;
            /* the outer ring: the colour you've chosen. The inner: the cursor. */
            if (i == new_look[part]) fill_round_rect(x - 4, sy - 4, 36, 34, 8, ui->chosen);
            if (on && i == look_cur[part]) fill_round_rect(x - 2, sy - 2, 32, 30, 7, ui->cursor);
            fill_round_rect(x, sy, 28, 26, 6, OUTLINE);
            fill_round_rect(x + 2, sy + 2, 24, 22, 4, LOOK_LIST[i].rgb);
        }
    }
    const char *hints[] = {"D-pad", "Pick", "A", "Select", "Y", "Save & exit", "B", "Cancel", NULL};
    computer_hints(hints);
}

/* ---- the computer's look ----------------------------------------------------- */

static void load_computer(void)
{
    char v[16] = "";
#ifdef __EMSCRIPTEN__
    const char *s = emscripten_run_script_string(
        "(function(){try{return localStorage.getItem('funyunos_computer')||''}catch(e){return ''}})()");
    if (s) snprintf(v, sizeof v, "%s", s);
#else
    FILE *f = fopen(COMPUTER_FILE, "r");
    if (f) {
        if (!fgets(v, sizeof v, f)) v[0] = 0;
        fclose(f);
        v[strcspn(v, "\r\n")] = 0;
    }
#endif
    for (int i = 0; i < COMPUTER_STYLES; i++)
        if (!strcmp(v, COMPUTER_NAMES[i])) computer_style = (ComputerStyle)i;
}

static void save_computer(void)
{
#ifdef __EMSCRIPTEN__
    char js[96];
    snprintf(js, sizeof js, "try{localStorage.setItem('funyunos_computer','%s')}catch(e){}", COMPUTER_NAMES[computer_style]);
    emscripten_run_script(js);
#else
    FILE *f = fopen(COMPUTER_FILE, "w");
    if (!f) return;
    fprintf(f, "%s\n", COMPUTER_NAMES[computer_style]);
    fclose(f);
#endif
}

/* ---- the room: a kid's in the 1990s, or a 30-year-old's in 2026 ------------- */

static void load_room(void)
{
    char v[16] = "";
#ifdef __EMSCRIPTEN__
    const char *s = emscripten_run_script_string(
        "(function(){try{return localStorage.getItem('funyunos_room')||''}catch(e){return ''}})()");
    if (s) snprintf(v, sizeof v, "%s", s);
#else
    FILE *f = fopen(ROOM_FILE, "r");
    if (f) {
        if (!fgets(v, sizeof v, f)) v[0] = 0;
        fclose(f);
        v[strcspn(v, "\r\n")] = 0;
    }
#endif
    for (int i = 0; i < ROOMS; i++)
        if (!strcmp(v, ROOM_NAMES[i])) desk_set_room((Room)i);
}

/* The next room, straight away. Some ledges differ, so the hub is built again. */
static void switch_room(void)
{
    desk_set_room((Room)((desk_room + 1) % ROOMS));
    rebuild_hub();
#ifdef __EMSCRIPTEN__
    char js[96];
    snprintf(js, sizeof js, "try{localStorage.setItem('funyunos_room','%s')}catch(e){}", ROOM_NAMES[desk_room]);
    emscripten_run_script(js);
#else
    FILE *f = fopen(ROOM_FILE, "w");
    if (!f) return;
    fprintf(f, "%s\n", ROOM_NAMES[desk_room]);
    fclose(f);
#endif
}

/* ---- the order of the consoles ---------------------------------------------- */

#define ORDER_MAX 128
#define ORDER_ROWS 6
#define ORDER_ROW_H 52
#define ORDER_Y 118
#define ORDER_RESET -1 /* the button above the list */
static int order_list[ORDER_MAX]; /* the consoles, as they'd be */
static int order_at, order_top;   /* the row under the cursor (or ORDER_RESET), and the first one shown */
static bool order_moving;         /* A picked it up: Up and Down carry it along */
static float order_repeat;        /* until a held Up or Down goes again */

static void load_order(void)
{
    static char v[4096];
    v[0] = 0;
#ifdef __EMSCRIPTEN__
    const char *s = emscripten_run_script_string(
        "(function(){try{return localStorage.getItem('funyunos_console_order')||''}catch(e){return ''}})()");
    if (s) snprintf(v, sizeof v, "%s", s);
#else
    FILE *f = fopen(ORDER_FILE, "r");
    if (f) {
        if (!fgets(v, sizeof v, f)) v[0] = 0;
        fclose(f);
        v[strcspn(v, "\r\n")] = 0;
    }
#endif
    if (v[0]) library_order(&lib, v);
}

static void save_order(const char *order)
{
#ifdef __EMSCRIPTEN__
    static char js[8400];
    size_t n = (size_t)snprintf(js, sizeof js, "try{localStorage.setItem('funyunos_console_order','");
    for (const char *c = order; *c && n < sizeof js - 32; c++) {
        if (*c == '\'' || *c == '\\') js[n++] = '\\';
        js[n++] = *c;
    }
    snprintf(js + n, sizeof js - n, "')}catch(e){}");
    emscripten_run_script(js);
#else
    FILE *f = fopen(ORDER_FILE, "w");
    if (!f) return;
    fprintf(f, "%s\n", order);
    fclose(f);
#endif
}

static void order_open(void)
{
    for (int i = 0; i < lib.count && i < ORDER_MAX; i++) order_list[i] = i;
    order_at = order_top = 0;
    order_moving = false;
    profile = PROFILE_ORDER;
}

/* A picks a console up and puts it down. L1 and R1 go a screen at a time.
 * The button above the list puts them back in alphabetical order, which is how
 * the library sorts them. Y keeps the order, B leaves it as it was. */
static bool order_after(int a, int b)
{
    const Console *x = &lib.consoles[order_list[a]], *y = &lib.consoles[order_list[b]];
    return strcasecmp(x->name, y->name) > 0;
}

static bool order_alphabetical(int n)
{
    for (int i = 1; i < n; i++)
        if (order_after(i - 1, i)) return false;
    return true;
}

static void order_update(const Input *in, float dt)
{
    int n = lib.count < ORDER_MAX ? lib.count : ORDER_MAX;
    if (in->pressed[BTN_Y] || in->pressed[BTN_B]) {
        if (in->pressed[BTN_Y]) {
            static char order[ORDER_MAX * 32];
            size_t len = 0;
            order[0] = 0;
            for (int i = 0; i < n; i++)
                len += (size_t)snprintf(order + len, sizeof order - len, "%s%s", i ? "/" : "", lib.consoles[order_list[i]].id);
            if (order_alphabetical(n)) order[0] = 0; /* no order: a new console goes in its place in the alphabet */
            library_order(&lib, order);
            save_order(order);
            rebuild_hub();
        }
        sound_play(in->pressed[BTN_Y] ? SND_PICK : SND_TICK);
        profile = PROFILE_MENU;
        profile_row = ROW_ORDER;
        return;
    }
    if (in->pressed[BTN_A] && order_at == ORDER_RESET) {
        for (int i = 1; i < n; i++)
            for (int k = i; k > 0 && order_after(k - 1, k); k--) {
                int t = order_list[k];
                order_list[k] = order_list[k - 1];
                order_list[k - 1] = t;
            }
        order_top = 0;
        sound_play(SND_OPEN);
        return;
    }
    if (in->pressed[BTN_A]) {
        order_moving = !order_moving;
        sound_play(SND_OPEN);
        return;
    }
    int by = in->pressed[BTN_DOWN] - in->pressed[BTN_UP];
    if (by) order_repeat = 0.35f;
    else if (in->held[BTN_DOWN] != in->held[BTN_UP] && (order_repeat -= dt) <= 0) {
        by = in->held[BTN_DOWN] ? 1 : -1;
        order_repeat = 0.07f;
    }
    if (in->pressed[BTN_R1]) by = ORDER_ROWS;
    if (in->pressed[BTN_L1]) by = -ORDER_ROWS;
    int to = order_at + by;
    int first = order_moving ? 0 : ORDER_RESET;
    to = to < first ? first : to >= n ? n - 1 : to;
    if (to == order_at) return;
    int step = to > order_at ? 1 : -1;
    for (; order_at != to; order_at += step) {
        if (!order_moving) continue;
        int t = order_list[order_at];
        order_list[order_at] = order_list[order_at + step];
        order_list[order_at + step] = t;
    }
    if (order_at < order_top) order_top = order_at < 0 ? 0 : order_at;
    if (order_at >= order_top + ORDER_ROWS) order_top = order_at - ORDER_ROWS + 1;
    sound_play(SND_TICK);
}

static void draw_order(void)
{
    int n = lib.count < ORDER_MAX ? lib.count : ORDER_MAX;
    const ComputerColors *ui = computer_colors();
    computer_screen(HEAD_SETUP, "Console order");
    computer_window(8, 50, SCREEN_W - 24, 392, NULL);
    bool reset = order_at == ORDER_RESET;
    computer_row(26, 68, 556, 38, reset);
    draw_text_now("Reset to alphabetical", FONT_SMALL, reset ? ui->picked : ui->text, 40, 78);
    Text *state = text_render(order_alphabetical(n) ? "In A to Z order" : "Your own order", FONT_SMALL, reset ? ui->picked : ui->value);
    draw_text(state, 568 - text_w(state), 78);
    text_free(state);
    for (int i = order_top; i < n && i < order_top + ORDER_ROWS; i++) {
        const Console *c = &lib.consoles[order_list[i]];
        bool sel = i == order_at, up = sel && order_moving;
        int y = ORDER_Y + (i - order_top) * ORDER_ROW_H, x = 26 + (up ? 16 : 0); /* the one you carry sticks out */
        computer_row(x, y, 572 + (up ? 0 : -16) - (x - 26), 48, sel);
        Color words = sel ? ui->picked : ui->text;
        char num[8];
        snprintf(num, sizeof num, "%d", i + 1);
        draw_text_now(num, FONT_SMALL, words, x + 14, y + 16);
        int h = console_icon_h(c->id);
        float k = h <= 48 ? 1 : console_icon_drawn(c->id) ? 0.5f : 48.0f / h;
        console_icon_draw(c->id, x + 76, (y + 24 + (int)(h * k) / 2) & ~1, k);
        draw_text_now(c->name, FONT_SMALL, words, x + 116, y + 16);
    }
    if (n > ORDER_ROWS) { /* how far down the list you are */
        int h = ORDER_ROWS * ORDER_ROW_H - 4, bar = h * ORDER_ROWS / n;
        draw_rect(602, ORDER_Y, 8, h, ui->track);
        draw_rect(602, ORDER_Y + (h - bar) * order_top / (n - ORDER_ROWS), 8, bar, ui->thumb);
    }
    const char *hints[] = {"UP", order_moving ? "Move" : "Pick", "A", reset ? "Reset" : order_moving ? "Drop" : "Grab", "Y", "Save & exit", "B", "Cancel", NULL};
    computer_hints(hints);
}

/* The first time FunyunOS opens: welcome, the menu style, whose room it is
 * (unless there is a name already), then starting on boot. */
static void ask_boot_first(void)
{
    profile = PROFILE_ASK;
    profile_row = 0;
    asked_first = true;
    search_t = 1;
}

/* The first run: welcome, the room, your name, the menu style, then the
 * start-on-boot question. */
static void ask_name_first(void)
{
    if (desk_name()[0]) {
        profile = PROFILE_STYLE;
        return;
    }
    profile = PROFILE_CLOSED;
    search_open_name(&search, "");
    search.first = true;
    searching = true;
    search_t = 1;
}

/* ---- the Updates screen: what's in the new version, and getting it --------- */

#define NOTES_ROWS 9
#define NOTES_MAX 120
static struct { short at, len; } notes[NOTES_MAX]; /* where each line on the screen is in the release's notes */
static int notes_count, notes_top;
static float install_wait;     /* so you can read that it closes and opens again */
static UpdateState notes_for;  /* the lines are worked out when this changes */

/* Breaks the notes into lines that fit, at spaces. */
static void wrap_notes(int room)
{
    const char *all = update_release()->notes, *s = all;
    notes_count = notes_top = 0;
    while (*s && notes_count < NOTES_MAX) {
        char line[80];
        int n = 0, space = 0;
        while (s[n] && s[n] != '\n' && n < (int)sizeof line - 1) {
            line[n] = s[n];
            line[n + 1] = 0;
            if (text_measure(line, FONT_SMALL) > room) break;
            if (s[n] == ' ') space = n;
            n++;
        }
        bool ended = !s[n] || s[n] == '\n';
        if (!ended && space) n = space;
        notes[notes_count].at = (short)(s - all);
        notes[notes_count++].len = (short)n;
        s += n;
        if (*s == '\n' || (!ended && *s == ' ')) s++;
    }
}

static void update_screen_open(void)
{
    profile = PROFILE_UPDATE;
    notes_for = UPDATE_IDLE;
    if (update_state() != UPDATE_NEWER) update_check(desk_wifi());
}

/* Returns false to quit and install. */
static bool update_screen(const Input *in, float dt)
{
    UpdateState now = update_state();
    bool busy = now == UPDATE_CHECKING || now == UPDATE_DOWNLOADING || now == UPDATE_PREPARING;
    if (now != notes_for) {
        notes_for = now;
        if (now == UPDATE_NEWER) wrap_notes(SCREEN_W - 120);
        install_wait = 2;
    }
    if (now == UPDATE_READY) { /* you said yes before the download */
        if ((install_wait -= dt) > 0) return true;
#ifdef __EMSCRIPTEN__
        profile = PROFILE_CLOSED; /* only pretend: nothing to install here */
        return true;
#else
        reopen = true;
        return false;
#endif
    }
    int last = notes_count > NOTES_ROWS ? notes_count - NOTES_ROWS : 0;
    if (now == UPDATE_NEWER) {
        if (in->pressed[BTN_DOWN] && notes_top < last) { notes_top++; sound_play(SND_TICK); }
        if (in->pressed[BTN_UP] && notes_top > 0) { notes_top--; sound_play(SND_TICK); }
    }
    if (in->pressed[BTN_B] && now == UPDATE_DOWNLOADING) {
        sound_play(SND_TICK);
        update_cancel();
    } else if (in->pressed[BTN_B] && now != UPDATE_PREPARING) {
        profile = PROFILE_MENU;
        profile_row = ROW_UPDATE;
    } else if (in->pressed[BTN_A] && !busy) {
        sound_play(SND_OPEN);
        if (now == UPDATE_NEWER) update_download(desk_wifi());
        else update_check(desk_wifi());
    }
    return true;
}

static void draw_centered(const char *s, FontSize size, Color c, int y)
{
    draw_text_now(s, size, c, SCREEN_W / 2 - text_measure(s, size) / 2, y);
}

static void draw_update_screen(void)
{
    const ComputerColors *ui = computer_colors();
    UpdateState now = update_state();
    char line[96];
    computer_screen(HEAD_SETUP, "Updates");
    if (now != UPDATE_NEWER || notes_for != UPDATE_NEWER) {
        computer_window(28, 66, SCREEN_W - 56, 360, NULL);
        const char *version = update_release()->version;
        if (now == UPDATE_DOWNLOADING) {
            double mb = 1024 * 1024, all = update_release()->size, got = update_got();
            int w = 400, x = (SCREEN_W - w) / 2, full = all > 0 ? (int)((w - 8) * (got < all ? got / all : 1)) & ~1 : 0;
            snprintf(line, sizeof line, "Downloading version %s", version);
            draw_centered(line, FONT_SMALL, ui->title, 186);
            draw_rect(x, 216, w, 24, ui->track);
            draw_rect(x + 4, 220, full, 16, ui->title);
            snprintf(line, sizeof line, "%.1f of %.1f MB", got / mb, all / mb);
            draw_centered(line, FONT_SMALL, ui->text, 252);
        } else if (now == UPDATE_PREPARING) {
            draw_centered("Checking the download...", FONT_SMALL, ui->title, 196);
            draw_centered("This takes a few seconds.", FONT_SMALL, ui->text, 226);
        } else if (now == UPDATE_READY) {
            snprintf(line, sizeof line, "Installing version %s", version);
            draw_centered(line, FONT_SMALL, ui->title, 184);
            draw_centered("FunyunOS closes and opens again by itself.", FONT_SMALL, ui->text, 220);
            draw_centered("Don't turn off.", FONT_SMALL, ui->text, 244);
        } else if (now == UPDATE_CHECKING) {
            static const char *const dots[] = {"", ".", "..", "..."};
            snprintf(line, sizeof line, "Asking GitHub%s", dots[(int)(platform_time() * 3) % 4]);
            draw_text_now(line, FONT_SMALL, ui->text, SCREEN_W / 2 - text_measure("Asking GitHub...", FONT_SMALL) / 2, 226);
        } else if (now == UPDATE_FAILED) {
            draw_centered(update_error_text(0), FONT_SMALL, ui->title, 196);
            draw_centered(update_error_text(1), FONT_SMALL, ui->text, 226);
            if (update_error() == UPDATE_BAD_DATE)
                draw_centered("It's in Onion, under Apps, Tweaks, System.", FONT_SMALL, ui->quiet, 256);
        } else {
            draw_centered(update_testing() ? "You have the newest test version." : "You have the newest version.", FONT_SMALL, ui->title, 196);
            draw_centered("Version " FUNYUN_VERSION, FONT_SMALL, ui->text, 226);
        }
        const char *wait[] = {"B", "Back", NULL};
        const char *cancel[] = {"B", "Cancel", NULL}, *none[] = {NULL};
        const char *again[] = {"A", now == UPDATE_FAILED ? "Try again" : "Check again", "B", "Back", NULL};
        computer_hints(now == UPDATE_CHECKING ? wait : now == UPDATE_DOWNLOADING ? cancel : now == UPDATE_PREPARING || now == UPDATE_READY ? none : again);
        return;
    }
    const UpdateRelease *r = update_release();
    computer_window(28, 58, SCREEN_W - 56, 288, NULL);
    snprintf(line, sizeof line, update_testing() ? "Test version %s" : "Version %s is out", r->version);
    draw_text_now(line, FONT_SMALL, ui->title, 52, 76);
    snprintf(line, sizeof line, "You have %s", FUNYUN_VERSION);
    draw_text_now(line, FONT_SMALL, ui->quiet, SCREEN_W - 56 - text_measure(line, FONT_SMALL), 76);
    for (int i = 0; i < NOTES_ROWS && notes_top + i < notes_count; i++) {
        snprintf(line, sizeof line, "%.*s", notes[notes_top + i].len, r->notes + notes[notes_top + i].at);
        draw_text_now(line, FONT_SMALL, ui->text, 52, 108 + i * 24);
    }
    if (!notes_count) draw_text_now("It has no notes.", FONT_SMALL, ui->text, 52, 108);
    if (notes_count > NOTES_ROWS) {
        int h = NOTES_ROWS * 24 - 4, bar = h * NOTES_ROWS / notes_count;
        draw_rect(SCREEN_W - 54, 108, 6, h, ui->track);
        draw_rect(SCREEN_W - 54, 108 + (h - bar) * notes_top / (notes_count - NOTES_ROWS), 6, bar, ui->thumb);
    }
    computer_info(28, 354, SCREEN_W - 56, 84, NULL);
    const char *failed = update_failed_version();
    if (failed && !strcmp(failed, r->version)) snprintf(line, sizeof line, "It didn't open last time. A tries again.");
    else snprintf(line, sizeof line, "Press A to download and install it (%.1f MB).", r->size / (1024.0 * 1024));
    draw_text_now(line, FONT_SMALL, ui->info, 52, 374);
    draw_text_now("Your name, settings and songs are kept.", FONT_SMALL, ui->info, 52, 398);
    const char *more[] = {"UP", "Read", "A", "Install", "B", "Back", NULL};
    const char *hints[] = {"A", "Install", "B", "Back", NULL};
    computer_hints(notes_count > NOTES_ROWS ? more : hints);
}

/* Pictures of how each room opens, for choosing one the first time. See
 * "Room previews" in DESK_GUIDE.md for making them again. */
static Image *previews[ROOMS];

static void free_previews(void)
{
    for (int i = 0; i < ROOMS; i++) {
        image_free(previews[i]);
        previews[i] = NULL;
    }
}

/* Rows that make no sense here: ordering one console, Wi-Fi on a Miyoo without it. */
static bool row_hidden(int row)
{
    return (row == ROW_ORDER && lib.count < 2) || (row == ROW_WIFI && wifi_state() == WIFI_NONE);
}

static void profile_update(const Input *in, float dt)
{

    if (profile == PROFILE_LOOK) {
        look_update(in);
        return;
    }
    if (profile == PROFILE_ORDER) {
        order_update(in, dt);
        return;
    }
    if (profile == PROFILE_WELCOME) {
        if (!in->pressed[BTN_A] && !in->pressed[BTN_START]) return;
        sound_play(SND_OPEN);
        profile = PROFILE_ROOM;
        return;
    }
    if (profile == PROFILE_ROOM) {
        if (in->pressed[BTN_LEFT] || in->pressed[BTN_RIGHT] || in->pressed[BTN_UP] || in->pressed[BTN_DOWN]) {
            switch_room(); /* there are two */
            sound_play(SND_TICK);
        }
        if (in->pressed[BTN_B]) {
            sound_play(SND_TICK);
            profile = PROFILE_WELCOME;
        } else if (in->pressed[BTN_A]) {
            sound_play(SND_OPEN);
            free_previews();
            ask_name_first();
        }
        return;
    }
    if (profile == PROFILE_STYLE) { /* each one shows itself as you reach it */
        int by = in->pressed[BTN_DOWN] ? 1 : in->pressed[BTN_UP] ? COMPUTER_STYLES - 1 : 0;
        if (by) {
            computer_style = (computer_style + by) % COMPUTER_STYLES;
            sound_play(SND_TICK);
        }
        if (in->pressed[BTN_B]) {
            sound_play(SND_TICK);
            profile = PROFILE_ROOM;
        } else if (in->pressed[BTN_A]) {
            sound_play(SND_OPEN);
            save_computer();
            ask_boot_first();
        }
        return;
    }
    if (profile == PROFILE_MENU) {
        if (in->pressed[BTN_UP] || in->pressed[BTN_DOWN]) {
            int by = in->pressed[BTN_DOWN] ? 1 : ROW_COUNT - 1;
            profile_row = (profile_row + by) % ROW_COUNT;
            while (row_hidden(profile_row)) profile_row = (profile_row + by) % ROW_COUNT;
            wifi_failed = false;
            sound_play(SND_TICK);
        }
        if (in->pressed[BTN_B]) profile = PROFILE_CLOSED;
        if (profile_row == ROW_STYLE && (in->pressed[BTN_A] || in->pressed[BTN_LEFT] || in->pressed[BTN_RIGHT])) {
            computer_style = (computer_style + (in->pressed[BTN_LEFT] ? COMPUTER_STYLES - 1 : 1)) % COMPUTER_STYLES;
            save_computer();
            sound_play(SND_OPEN);
            return;
        }
        if (profile_row == ROW_ROOM && (in->pressed[BTN_A] || in->pressed[BTN_LEFT] || in->pressed[BTN_RIGHT])) {
            switch_room();
            sound_play(SND_OPEN);
            return;
        }
        if (!in->pressed[BTN_A]) return;
        if (profile_row == ROW_WIFI) {
            WifiState now = wifi_state();
            if (now == WIFI_STARTING || now == WIFI_STOPPING || now == WIFI_HOTSPOT) return;
            wifi_failed = !wifi_switch();
            sound_play(wifi_failed ? SND_BONK : SND_OPEN);
            return;
        }
        sound_play(SND_OPEN);
        if (profile_row == ROW_ORDER) {
            order_open();
            return;
        }
        if (profile_row == ROW_LOOK) {
            profile = PROFILE_LOOK;
            memcpy(new_look, saved_look, sizeof new_look);
            memcpy(look_cur, saved_look, sizeof look_cur);
            look_part = 0;
            return;
        }
        if (profile_row == ROW_UPDATE) {
            update_screen_open();
            return;
        }
        if (profile_row == ROW_BOOT) {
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
        profile_row = ROW_BOOT;
        return;
    }
    bool yes = a && profile_row == 0;
    sound_play(yes ? SND_PICK : SND_TICK);
    boot_failed = !set_boot(yes);
    if (boot_failed && yes) { sound_play(SND_BONK); set_boot(false); }
    boot_on = read_boot() == 1;
    profile_row = ROW_BOOT;
    if (asked_first && !boot_failed) {
        profile = PROFILE_CLOSED;
        timer_start = clock_now; /* answering doesn't count against you */
    } else {
        profile = PROFILE_MENU;
    }
    asked_first = false;
}

/* A row with a setting's name and, at the right, what it is now. */
static void profile_row_draw(const char *label, const char *value, int y, bool sel)
{
    const ComputerColors *ui = computer_colors();
    computer_row(48, y, SCREEN_W - 96, 34, sel);
    draw_text_now(label, FONT_SMALL, sel ? ui->picked : ui->text, 64, y + 8);
    if (!value) return;
    Text *t = text_render(value, FONT_SMALL, sel ? ui->picked : ui->value);
    draw_text(t, SCREEN_W - 64 - text_w(t), y + 8);
    text_free(t);
}

static void draw_welcome(void)
{
    const ComputerColors *ui = computer_colors();
    computer_screen(HEAD_WELCOME, "Welcome to FunyunOS");
    computer_window(28, 66, SCREEN_W - 56, 360, NULL);
    computer_group(56, 88, SCREEN_W - 112, 168, false);
    draw_rect(62, 94, SCREEN_W - 124, 156, ui->backdrop);
    Pose pose = {ANIM_WAVE, (int)(platform_time() * 4) % 2, 1, 0, 0, MOOD_HAPPY};
    fill_ellipse(SCREEN_W / 2, 240, 52, 6, darker(ui->backdrop, 0.4f));
    character_draw_scaled(SCREEN_W / 2, 242, &pose, CHARACTER_NORMAL, 4);
    static const char *const lines[] = {"FunyunOS turns your game library into", "a platformer: run and jump around your", "desk to pick your next game!"};
    for (int i = 0; i < 3; i++) {
        Text *l = text_render(lines[i], FONT_SMALL, ui->text);
        draw_text(l, SCREEN_W / 2 - text_w(l) / 2, 274 + i * 26);
        text_free(l);
    }
    computer_row(200, 366, 240, 38, true);
    Text *go = text_render("Get started", FONT_SMALL, ui->picked);
    draw_text(go, SCREEN_W / 2 - text_w(go) / 2, 376);
    text_free(go);
    const char *hints[] = {"A", "Get started", NULL};
    computer_hints(hints);
}

static void draw_room_choice(void)
{
    static const char *const files[ROOMS] = {"desk/preview.png", "desk2026/preview.png"};
    const ComputerColors *ui = computer_colors();
    computer_screen(HEAD_SETUP, "Choose your room");
    computer_window(16, 60, SCREEN_W - 32, 298, NULL);
    for (int i = 0; i < ROOMS; i++) {
        if (!previews[i]) previews[i] = image_load(files[i]);
        bool sel = i == (int)desk_room;
        int x = 40 + i * 296, y = 92;
        draw_rect(x - 6, y - 6, 276, 206, sel ? GOLD : OUTLINE);
        draw_rect(x - 2, y - 2, 268, 198, OUTLINE);
        if (previews[i]) draw_image(previews[i], x, y);
        computer_row(x - 6, y + 206, 276, 34, sel);
        Text *t = text_render(ROOM_NAMES[i], FONT_SMALL, sel ? ui->picked : ui->text);
        draw_text(t, x + 132 - text_w(t) / 2, y + 214);
        text_free(t);
    }
    computer_info(28, 370, SCREEN_W - 56, 58, NULL);
    draw_text_now("You can change it any time in Setup.", FONT_SMALL, ui->info, 56, 390);
    const char *hints[] = {"UP", "Pick", "A", "Choose", "B", "Back", NULL};
    computer_hints(hints);
}

static void draw_style(void)
{
    static const char *const about[COMPUTER_STYLES] = {"Matches the game", "Blue, like an old PC", "Grey windows"};
    const ComputerColors *ui = computer_colors();
    computer_screen(HEAD_SETUP, "Choose your menu style");
    computer_window(28, 66, SCREEN_W - 56, 242, NULL);
    draw_text_now("Setup and search will look like this.", FONT_SMALL, ui->text, 56, 96);
    for (int i = 0; i < COMPUTER_STYLES; i++) profile_row_draw(COMPUTER_NAMES[i], about[i], 140 + i * 44, i == (int)computer_style);
    computer_info(28, 330, SCREEN_W - 56, 74, NULL);
    draw_text_now("You can change it any time in Setup.", FONT_SMALL, ui->info, 56, 358);
    const char *hints[] = {"UP", "Pick", "A", "Choose", "B", "Back", NULL};
    computer_hints(hints);
}

/* The version, in the bar after "Setup". The bar is dark in MODERN and WIN95. */
static void draw_version(void)
{
    int x = SCREEN_TEXT_X + text_measure("Setup", FONT_MEDIUM) + 16;
    const char *s = update_testing() ? "Version " FUNYUN_VERSION ", test versions" : "Version " FUNYUN_VERSION;
    draw_text_now(s, FONT_SMALL, computer_style == COMPUTER_DOS ? 0x46465C : 0xC8BEDA, x, computer_text_y());
}

static void draw_profile(void)
{
    if (profile == PROFILE_UPDATE) {
        draw_update_screen();
        return;
    }
    if (profile == PROFILE_LOOK) {
        draw_look();
        return;
    }
    if (profile == PROFILE_ORDER) {
        draw_order();
        return;
    }
    if (profile == PROFILE_WELCOME || profile == PROFILE_ROOM || profile == PROFILE_STYLE) {
        if (profile == PROFILE_WELCOME) draw_welcome();
        else if (profile == PROFILE_ROOM) draw_room_choice();
        else draw_style();
        return;
    }
    const ComputerColors *ui = computer_colors();
    computer_screen(HEAD_SETUP, profile == PROFILE_ASK ? "Start on boot" : "Setup");
    if (profile == PROFILE_MENU) draw_version();
    if (profile == PROFILE_ASK) {
        static const char *const lines[] = {
            "Would you like the option to start",
            "FunyunOS when you turn on, and return",
            "to it after games?",
            "This won't change any of your settings,",
            "and you can change this any time in",
            "FunyunOS, under Setup.",
        };
        computer_window(28, 66, SCREEN_W - 56, 320, NULL);
        for (int i = 0; i < 6; i++) draw_text_now(lines[i], FONT_SMALL, ui->text, 56, 92 + i * 24 + (i > 2 ? 12 : 0));
        profile_row_draw("Yes", NULL, 272, profile_row == 0);
        profile_row_draw("No", NULL, 316, profile_row == 1);
        const char *first[] = {"UP", "Pick", "A", "Choose", "B", "No", NULL};
        const char *later[] = {"UP", "Pick", "A", "Choose", "B", "Back", NULL};
        computer_hints(asked_first ? first : later);
        return;
    }
    char look[64], count[24], newer[32];
    const char *found = update_available();
    const char *failed = update_failed_version();
    if (found) snprintf(newer, sizeof newer, failed && !strcmp(found, failed) ? "%s didn't open" : "%s is out", found);
    snprintf(look, sizeof look, "%s / %s", LOOK_LIST[saved_look[0]].name, LOOK_LIST[saved_look[1]].name);
    snprintf(count, sizeof count, "%d consoles", lib.count);
    static const struct { const char *value, *help[2]; } wifi[] = {
        [WIFI_NONE] = {"", {"", ""}},
        [WIFI_OFF] = {"Off", {"A turns it on.", ""}},
        [WIFI_STOPPING] = {"Turning off...", {"This takes a few seconds.", ""}},
        [WIFI_STARTING] = {"Connecting...", {"This can take a while.", ""}},
        [WIFI_ALONE] = {"Not connected", {"Pick your network in Onion's Settings.", "A turns Wi-Fi off."}},
        [WIFI_CONNECTED] = {"Connected", {"A turns it off, to save battery.", ""}},
        [WIFI_HOTSPOT] = {"Hotspot", {"Onion's hotspot is on. Turn it off in", "Onion first, under Apps, Tweaks."}},
    };
    const int net = wifi_state();
    const struct { const char *label, *value, *help[2]; } rows[ROW_COUNT] = {
        [ROW_NAME] = {"Your name", desk_name()[0] ? desk_name() : "Not set", {desk_room == ROOM_MODERN ? "The name on your tote bag and" : "The name on your backpack and", "on the computer's note."}},
        [ROW_LOOK] = {"Customize your MM", look, {"Pick a colour for the handheld", "and one for its cap."}},
        [ROW_ORDER] = {"Console order", count, {"Choose which console comes first", "on your desk."}},
        [ROW_STYLE] = {"Menu style", COMPUTER_NAMES[computer_style], {"How Setup and search look: MODERN,", "MSDOS or WIN95. A switches."}},
        [ROW_ROOM] = {"Room style", ROOM_NAMES[desk_room], {"RETRO is a kid's room in the 1990s,", "MODERN a 30-year-old's in 2026."}},
        [ROW_BOOT] = {"Start on boot", boot_on ? "On" : "Off", {"Open FunyunOS when you turn on,", "and come back to it after games."}},
        [ROW_WIFI] = {"Wi-Fi", wifi[net].value, {wifi_failed ? "That didn't work." : wifi[net].help[0], wifi_failed ? "Try it in Onion's Settings." : wifi[net].help[1]}},
        [ROW_UPDATE] = {"Updates", found ? newer : FUNYUN_VERSION, {found ? "See what's new and install it." : update_testing() ? "Look for a newer test version." : "Look for a newer version.",
                                      "It needs Wi-Fi."}},
    };
    computer_window(28, 56, SCREEN_W - 56, 288, NULL);
    int shown = 0;
    for (int r = 0; r < ROW_COUNT; r++) shown += !row_hidden(r);
    int pitch = shown > 7 ? 34 : 38, y = 56 + (288 - pitch * shown) / 2; /* eight only fit close together */
    for (int r = 0; r < ROW_COUNT; r++) {
        if (row_hidden(r)) continue;
        profile_row_draw(rows[r].label, rows[r].value, y, profile_row == r);
        y += pitch;
    }
    computer_info(28, 354, SCREEN_W - 56, 80, "Help");
    if (boot_failed) {
        draw_text_now("That didn't work on this device.", FONT_SMALL, ui->info, 56, 382);
    } else {
        for (int i = 0; i < 2; i++) draw_text_now(rows[profile_row].help[i], FONT_SMALL, ui->info, 56, 372 + i * 24);
    }
    const char *menu[] = {"UP", "Pick", "A", profile_row == ROW_STYLE || profile_row == ROW_WIFI || profile_row == ROW_ROOM ? "Switch" : "Choose", "B", "Close", NULL};
    computer_hints(menu);
}

/* The screen on top of the level: setup or search. */
static void draw_screen(void)
{
    text_outline(computer_style == COMPUTER_MODERN);
    if (profile != PROFILE_CLOSED) draw_profile();
    else search_draw(&search);
    text_outline(true);
}

/* ---- one frame ------------------------------------------------------------ */

/* Returns false to quit. */
static bool step(const Input *in, float dt)
{
    desk_timer_tick(dt);
    wifi_tick(dt, desk_wifi());
    clock_tick(dt, desk_wifi());
    update_tick(dt, desk_wifi());
    if (update_just_installed()) {
        song_toast = SONG_TOAST_TIME * 2;
        toast_update = true;
    }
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
        if (profile == PROFILE_UPDATE) return update_screen(in, dt);
        profile_update(in, dt);
        desk_load_tick(dt);
        return true;
    }

    if (searching) {
        if (search_t < 1) search_t += dt / SEARCH_GROW_TIME;
        int c, g;
        SearchOutcome out = search_update(&search, in, &c, &g);
        bool first = search.naming && search.first;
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
        if (first && !searching) {
            profile = PROFILE_STYLE;
            search_t = 1;
        }
        return true;
    }

    if (in->pressed[BTN_Y]) change_song(1);

    /* L2/R2: straight to the previous or next console's world. */
    if (lib.count > 1 && (in->pressed[BTN_L2] || in->pressed[BTN_R2]) && !player_busy(&top()->player) && top()->exit_t < 0) {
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
        else if (top()->kind == LEVEL_HUB && !s->folder) push_world(s->console, NULL);
        else push_world(top()->kind == LEVEL_HUB ? 0 : top()->console, s->folder);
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
        boot_failed = wifi_failed = false;
        boot_on = read_boot() == 1;
        wifi_look();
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
    case ACT_PLAYER:
        player_button(act.spot);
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

/* For tests: the Wi-Fi strength, 0 to 3 (-2 for the real one). */
EMSCRIPTEN_KEEPALIVE void funyun_test_wifi(int level) { desk_test_wifi(level); }

/* For tests: what the pretend GitHub says, see update_test_answer. */
EMSCRIPTEN_KEEPALIVE void funyun_test_update(const char *answer) { update_test_answer(answer); }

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
    printf("FunyunOS %s\n", FUNYUN_VERSION);
    clock_start();
    start_music();
    load_look();
    load_computer();
    load_room();
    double load_start = platform_time();
    library_load(&lib, SDCARD);
    load_order();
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
        if (read_boot() < 0) {
            profile = PROFILE_WELCOME;
            search_t = 1;
        }
    }

#ifdef __EMSCRIPTEN__
    /* The page's address can ask for a pretend update: ?update=new */
    const char *asked = emscripten_run_script_string("new URLSearchParams(location.search).get('update')||'none'");
    if (asked) update_test_answer(asked);
    /* and that there's a testing.txt: ?update=new&testing=1 */
    update_test_testing(emscripten_run_script_int("new URLSearchParams(location.search).has('testing')?1:0"));
#endif
    update_start();
    platform_run(frame);

    update_stop();
    if (searching) search_close(&search);
    while (depth > 0) level_free(&levels[--depth]);
    library_free(&lib);
    platform_quit();
    /* launch.sh only tells Onion to run cmd_to_run.sh when this is 0. */
    return launched ? 0 : reopen ? 3 : 2;
}
