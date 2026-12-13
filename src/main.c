/* FunyunOS: pick a game by running through a platformer. */
#include <stdio.h>
#include <string.h>

#include "launch.h"
#include "library.h"
#include "platform.h"
#include "world.h"

static Library lib;
static World world;
static int console_index;
static Input input;

/* After choosing a game. In the browser this shows what Onion would run. */
static int chosen = -1;
static double reached_in;

static void enter_console(int index)
{
    if (world.console) world_free(&world);
    console_index = (index + lib.count) % lib.count;
    world_init(&world, &lib.consoles[console_index]);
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
    const Console *c = &lib.consoles[console_index];
    const Game *g = &c->games[chosen];
    char cmd[2048], recent[4096], line[256];
    launch_command(c, g, cmd, sizeof cmd);
    launch_recent_entry(c, g, recent, sizeof recent);

    draw_rect(30, 60, SCREEN_W - 60, SCREEN_H - 120, 0x1A1A24);
    draw_frame(30, 60, SCREEN_W - 60, SCREEN_H - 120, 3, 0xF2C230);
    snprintf(line, sizeof line, "Starting %s", g->name);
    draw_text_now(line, FONT_MEDIUM, 0xFFFFFF, 50, 78);
    snprintf(line, sizeof line, "Reached in %.1f s from entering the %s world", reached_in, c->label);
    draw_text_now(line, FONT_SMALL, 0xF2C230, 50, 108);
    draw_text_now("On the Miyoo, FunyunOS would write this to cmd_to_run.sh and exit:", FONT_SMALL,
                  0xCCCCCC, 50, 140);
    draw_wrapped(cmd, 50, 162, 66, 0xFFFFFF);
    draw_text_now("and add this to the top of recentlist.json:", FONT_SMALL, 0xCCCCCC, 50, 250);
    draw_wrapped(recent, 50, 272, 66, 0xFFFFFF);
    draw_text_now("B: back", FONT_MEDIUM, 0xF2C230, 50, SCREEN_H - 96);
}

static void draw_empty(void)
{
    draw_rect(0, 0, SCREEN_W, SCREEN_H, 0x1A1A24);
    draw_text_now("No games found.", FONT_LARGE, 0xFFFFFF, 40, 180);
    draw_text_now("FunyunOS looks for consoles in " SDCARD "/Emu and games in " SDCARD "/Roms.",
                  FONT_SMALL, 0xCCCCCC, 40, 230);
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

    if (chosen >= 0) {
        if (input.pressed[BTN_B] || input.pressed[BTN_A]) {
            chosen = -1;
            world.entered_at = platform_time(); /* start a new timing */
        }
    } else {
        if (input.pressed[BTN_R2]) enter_console(console_index + 1);
        if (input.pressed[BTN_L2]) enter_console(console_index - 1);
        int pick = world_update(&world, &input, dt);
        if (pick >= 0) {
            reached_in = platform_time() - world.entered_at;
#ifdef __EMSCRIPTEN__
            chosen = pick;
#else
            if (launch_game(world.console, &world.console->games[pick]) == 0) return false;
#endif
        }
    }

    world_draw(&world);
    if (chosen >= 0) draw_launch_panel();
    platform_present();
    return true;
}

#ifdef __EMSCRIPTEN__
#include <emscripten.h>

/* For automated testing in the browser: runs `frames` frames at exactly
 * 60 a second with the buttons in `held_mask` (bit n = Button n) held down,
 * then draws once. Keys from the real keyboard are ignored meanwhile.
 * Prints where the player ended up. */
EMSCRIPTEN_KEEPALIVE void funyun_test_frames(int frames, int held_mask)
{
    if (lib.count == 0) return;
    for (int f = 0; f < frames; f++) {
        Input in;
        memset(&in, 0, sizeof in);
        for (int b = 0; b < BTN_COUNT; b++) {
            bool down = (held_mask >> b) & 1;
            in.held[b] = down;
            in.pressed[b] = down && !input.held[b];
            in.released[b] = !down && input.held[b];
        }
        input = in;
        if (chosen >= 0) {
            if (in.pressed[BTN_B]) chosen = -1;
            continue;
        }
        if (in.pressed[BTN_R2]) enter_console(console_index + 1);
        if (in.pressed[BTN_L2]) enter_console(console_index - 1);
        int pick = world_update(&world, &in, 1.0f / 60.0f);
        if (pick >= 0) { chosen = pick; reached_in = 0; }
    }
    world_draw(&world);
    if (chosen >= 0) draw_launch_panel();
    platform_present();
    printf("TEST x=%.0f vx=%.0f y=%.0f focus=%d warp=%d chosen=%d\n", world.x, world.vx, world.y,
           world.focus, world.warp, chosen);
}
#endif

int main(void)
{
    if (!platform_init("FunyunOS")) {
        fprintf(stderr, "Could not start graphics\n");
        return 1;
    }
    library_load(&lib, SDCARD);
    printf("FunyunOS: %d consoles\n", lib.count);
    for (int i = 0; i < lib.count; i++) {
        printf("  %s (%s): %d games\n", lib.consoles[i].label, lib.consoles[i].id, lib.consoles[i].count);
        /* Start in the GBA world if there is one, since it has the most going on. */
        if (!strcmp(lib.consoles[i].id, "GBA")) console_index = i;
    }
    if (lib.count > 0) enter_console(console_index);

    platform_run(frame);

    if (world.console) world_free(&world);
    library_free(&lib);
    platform_quit();
    return 0;
}
