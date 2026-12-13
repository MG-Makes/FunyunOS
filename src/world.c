#include "world.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "character.h"
#include "tuning.h"

#define LOBBY_PIPES_START 340
#define LOBBY_PIPE_SPACING 110
#define STAND_H 56 /* height of the post under each game's box art */
#define PIPE_W 48
#define PIPE_H 40
#define PIPE_RANGE 26 /* how close to a pipe's middle you must stand to enter it */
#define PIPE_COLOR 0x5C7C9C
#define PIPE_LIGHT 0x8EAECC
#define PIPE_DARK 0x3E5670

/* ---- layout ------------------------------------------------------------- */

/* Splits the sorted games into about TARGET_SECTIONS groups. A group never
 * splits a letter, so "M" games are always in one section. */
static void make_sections(World *w)
{
    const Console *c = w->console;
    int target = (c->count + TARGET_SECTIONS - 1) / TARGET_SECTIONS;
    if (target < 1) target = 1;
    w->section_count = 0;
    int i = 0;
    while (i < c->count && w->section_count < MAX_SECTIONS) {
        Section *s = &w->sections[w->section_count++];
        s->first = i;
        char first_letter = c->games[i].sort_key, last_letter = first_letter;
        int n = 0;
        while (i < c->count) {
            char k = c->games[i].sort_key;
            /* Only stop between letters, and only once the section is full enough. */
            if (k != last_letter && n >= target) break;
            last_letter = k;
            i++;
            n++;
        }
        s->count = n;
        if (first_letter == last_letter) snprintf(s->label, sizeof s->label, "%c", first_letter);
        else snprintf(s->label, sizeof s->label, "%c-%c", first_letter, last_letter);
    }
    /* Too many sections (lots of letters): the last one takes the rest. */
    if (i < c->count) {
        Section *s = &w->sections[w->section_count - 1];
        s->count = c->count - s->first;
        snprintf(s->label + 1, sizeof s->label - 1, "-%c", c->games[c->count - 1].sort_key);
    }
}

static int compare_int(const void *a, const void *b)
{
    return *(const int *)a - *(const int *)b;
}

static void layout(World *w)
{
    const Console *c = w->console;
    w->lobby_start_x = 230;
    int x = LOBBY_PIPES_START;
    for (int s = 0; s < w->section_count; s++) {
        w->sections[s].lobby_pipe_x = x;
        x += LOBBY_PIPE_SPACING;
    }
    x += 160; /* end of the lobby */

    w->game_x = malloc(sizeof(int) * (size_t)(c->count ? c->count : 1));
    for (int s = 0; s < w->section_count; s++) {
        Section *sec = &w->sections[s];
        sec->x = x;
        sec->pipe_x = x + 170;
        int gx = x + SECTION_GAP;
        for (int g = sec->first; g < sec->first + sec->count; g++) {
            w->game_x[g] = gx;
            gx += GAME_SPACING;
        }
        x = gx;
    }
    w->width = x + 200;

    w->stop_count = c->count + 2 * w->section_count;
    w->stops = malloc(sizeof(int) * (size_t)(w->stop_count ? w->stop_count : 1));
    int n = 0;
    for (int g = 0; g < c->count; g++) w->stops[n++] = w->game_x[g];
    for (int s = 0; s < w->section_count; s++) {
        w->stops[n++] = w->sections[s].pipe_x;
        w->stops[n++] = w->sections[s].lobby_pipe_x;
    }
    qsort(w->stops, (size_t)n, sizeof(int), compare_int);
}

void world_init(World *w, const Console *c)
{
    memset(w, 0, sizeof *w);
    w->console = c;
    make_sections(w);
    layout(w);
    size_t n = (size_t)(c->count ? c->count : 1);
    w->art = calloc(n, sizeof *w->art);
    w->art_missing = calloc(n, sizeof *w->art_missing);
    w->titles = calloc(n, sizeof *w->titles);
    w->initials = calloc(n, sizeof *w->initials);

    w->x = (float)w->lobby_start_x;
    w->y = GROUND_Y;
    w->on_ground = true;
    w->facing = 1;
    w->focus = -1;
    w->camera = w->x - SCREEN_W * 0.35f;
    for (int i = 0; i < 16; i++) { w->trail_x[i] = w->x; w->trail_y[i] = w->y; }
    w->entered_at = platform_time();
}

void world_free(World *w)
{
    for (int i = 0; i < w->console->count; i++) {
        image_free(w->art[i]);
        text_free(w->titles[i]);
        text_free(w->initials[i]);
    }
    free(w->art);
    free(w->art_missing);
    free(w->titles);
    free(w->initials);
    free(w->game_x);
    free(w->stops);
    memset(w, 0, sizeof *w);
}

/* ---- finding things ----------------------------------------------------- */

static int nearest_stop(const World *w, float x)
{
    int best = -1;
    float best_d = 1e9f;
    for (int i = 0; i < w->stop_count; i++) {
        float d = fabsf(w->stops[i] - x);
        if (d < best_d) { best_d = d; best = w->stops[i]; }
    }
    return best;
}

static int nearest_game(const World *w, float x, float range)
{
    int best = -1;
    float best_d = range;
    for (int g = 0; g < w->console->count; g++) {
        float d = fabsf(w->game_x[g] - x);
        if (d <= best_d) { best_d = d; best = g; }
    }
    return best;
}

static int section_at(const World *w, float x)
{
    int s = -1;
    for (int i = 0; i < w->section_count; i++) {
        if (x >= w->sections[i].x) s = i;
    }
    return s; /* -1 means the lobby */
}

/* Pipe under the player: returns the x to come out at, or -1. */
static int pipe_destination(const World *w, float x)
{
    for (int s = 0; s < w->section_count; s++) {
        if (fabsf(x - w->sections[s].lobby_pipe_x) < PIPE_RANGE) return w->sections[s].pipe_x;
        if (fabsf(x - w->sections[s].pipe_x) < PIPE_RANGE) return w->sections[s].lobby_pipe_x;
    }
    return -1;
}

/* ---- update ------------------------------------------------------------- */

static void start_warp(World *w, float to_x, bool sink_first)
{
    w->warp = sink_first ? WARP_SINK : WARP_RISE;
    w->warp_t = 0;
    w->warp_to_x = to_x;
    w->vx = w->vy = 0;
    w->boost_time = 0;
    if (!sink_first) {
        w->x = to_x;
        w->y = GROUND_Y;
        w->camera = w->x - SCREEN_W * 0.35f;
    }
}

static void update_warp(World *w, float dt)
{
    w->warp_t += dt / WARP_TIME;
    if (w->warp_t < 1.0f) return;
    if (w->warp == WARP_SINK) {
        w->x = w->warp_to_x;
        w->y = GROUND_Y;
        w->camera = w->x - SCREEN_W * 0.35f;
        for (int i = 0; i < 16; i++) { w->trail_x[i] = w->x; w->trail_y[i] = w->y; }
        w->warp = WARP_RISE;
        w->warp_t = 0;
    } else {
        w->warp = WARP_NONE;
    }
}

static float approach(float v, float target, float step)
{
    if (v < target) return v + step > target ? target : v + step;
    return v - step < target ? target : v - step;
}

int world_update(World *w, const Input *in, float dt)
{
    if (w->warp != WARP_NONE) {
        update_warp(w, dt);
        return -1;
    }

    /* Shortcuts: L1/R1 hop between sections, B goes back to the lobby. */
    int sec = section_at(w, w->x);
    if (in->pressed[BTN_R1] && w->section_count > 0) {
        int next = sec + 1 < w->section_count ? sec + 1 : sec;
        if (next >= 0) start_warp(w, (float)w->sections[next].pipe_x, false);
        return -1;
    }
    if (in->pressed[BTN_L1] && w->section_count > 0) {
        if (sec > 0) start_warp(w, (float)w->sections[sec - 1].pipe_x, false);
        else start_warp(w, (float)w->lobby_start_x, false);
        return -1;
    }
    if (in->pressed[BTN_B] && sec >= 0) {
        start_warp(w, (float)w->sections[sec].lobby_pipe_x, false);
        return -1;
    }

    /* Into a pipe */
    if (in->pressed[BTN_DOWN] && w->on_ground) {
        int to = pipe_destination(w, w->x);
        if (to >= 0) {
            w->x = (float)nearest_stop(w, w->x);
            start_warp(w, (float)to, true);
            return -1;
        }
    }

    int dir = (in->held[BTN_RIGHT] ? 1 : 0) - (in->held[BTN_LEFT] ? 1 : 0);
    float speed = fabsf(w->vx);

    if (dir != 0) {
        w->facing = dir;
        if (w->vx * dir < 0) {
            w->vx += dir * SKID_DECEL * dt; /* turning around */
            w->boost_time = 0;
        } else if (speed < RUN_TOP) {
            w->vx = approach(w->vx, dir * RUN_TOP, RUN_ACCEL * dt);
            w->boost_time = 0;
        } else {
            w->boost_time += dt;
            if (w->boost_time > BOOST_DELAY) {
                w->vx = approach(w->vx, dir * BOOST_TOP, BOOST_ACCEL * dt);
            }
        }
    } else {
        w->boost_time = 0;
        int stop = nearest_stop(w, w->x + w->vx * 0.12f);
        bool in_lobby_start = w->x < LOBBY_PIPES_START - PIPE_RANGE * 2;
        if (!w->on_ground || speed > SNAP_BELOW_SPEED || stop < 0 || in_lobby_start) {
            w->vx = approach(w->vx, 0, FRICTION * (w->on_ground ? 1.0f : 0.25f) * dt);
        } else {
            /* Glide to the nearest game or pipe and settle there. */
            float want = (stop - w->x) * SNAP_STIFFNESS;
            if (want > SNAP_BELOW_SPEED) want = SNAP_BELOW_SPEED;
            if (want < -SNAP_BELOW_SPEED) want = -SNAP_BELOW_SPEED;
            w->vx = want;
            if (fabsf(stop - w->x) < 0.5f) { w->x = (float)stop; w->vx = 0; }
        }
    }

    /* Jump. Letting go early makes a smaller jump. */
    if (in->pressed[BTN_A] && w->on_ground) {
        w->vy = -JUMP_SPEED;
        w->on_ground = false;
    }
    if (in->released[BTN_A] && w->vy < 0) w->vy *= JUMP_CUT;

    w->vy += GRAVITY * dt;
    if (w->vy > MAX_FALL) w->vy = MAX_FALL;
    w->y += w->vy * dt;
    if (w->y >= GROUND_Y) {
        w->y = GROUND_Y;
        w->vy = 0;
        w->on_ground = true;
    }

    w->x += w->vx * dt;
    if (w->x < 30) { w->x = 30; w->vx = 0; }
    if (w->x > w->width - 30) { w->x = (float)(w->width - 30); w->vx = 0; }

    w->run_phase += fabsf(w->vx) * dt / 80.0f;
    w->run_phase -= floorf(w->run_phase);

    w->trail_head = (w->trail_head + 1) % 16;
    w->trail_x[w->trail_head] = w->x;
    w->trail_y[w->trail_head] = w->y;

    /* Camera: follow, and look ahead in the direction of travel. */
    float ahead = w->vx * CAMERA_LOOKAHEAD;
    if (ahead > CAMERA_LOOKAHEAD_MAX) ahead = CAMERA_LOOKAHEAD_MAX;
    if (ahead < -CAMERA_LOOKAHEAD_MAX) ahead = -CAMERA_LOOKAHEAD_MAX;
    float target = w->x - SCREEN_W * 0.5f + ahead;
    float k = CAMERA_FOLLOW * dt;
    if (k > 1) k = 1;
    w->camera += (target - w->camera) * k;
    if (w->camera < 0) w->camera = 0;
    if (w->camera > w->width - SCREEN_W) w->camera = (float)(w->width - SCREEN_W);

    /* The game in front of the player, once they've nearly stopped. */
    w->focus = (w->on_ground && fabsf(w->vx) < 120.0f) ? nearest_game(w, w->x, FOCUS_RANGE) : -1;

    if (w->focus >= 0 && (in->pressed[BTN_UP] || in->pressed[BTN_X])) return w->focus;
    return -1;
}

/* ---- drawing ------------------------------------------------------------ */

static Color mix(Color a, Color b, float t)
{
    int r = (int)(((a >> 16) & 0xff) * (1 - t) + ((b >> 16) & 0xff) * t);
    int g = (int)(((a >> 8) & 0xff) * (1 - t) + ((b >> 8) & 0xff) * t);
    int bl = (int)((a & 0xff) * (1 - t) + (b & 0xff) * t);
    return (Color)((r << 16) | (g << 8) | bl);
}


static void draw_background(const World *w, const Theme *t)
{
    /* Sky in bands */
    for (int i = 0; i < 12; i++) {
        draw_rect(0, i * 34, SCREEN_W, 34, mix(t->sky_top, t->sky_bottom, i / 11.0f));
    }
    /* Clouds, slow parallax */
    int cam_far = (int)(w->camera * 0.12f);
    for (int i = -1; i < 6; i++) {
        int base = (cam_far / 180) + i;
        int cx = base * 180 - cam_far + (base * 53 % 70);
        int cy = 50 + (base * 37 % 90 + 90) % 90;
        draw_rect(cx, cy, 70, 14, mix(t->sky_bottom, 0xFFFFFF, 0.6f));
        draw_rect(cx + 14, cy - 8, 38, 10, mix(t->sky_bottom, 0xFFFFFF, 0.6f));
    }
    /* Blocky hills, middle parallax */
    int cam_mid = (int)(w->camera * 0.35f);
    for (int col = -1; col < SCREEN_W / 16 + 2; col++) {
        int wx = (cam_mid / 16 + col);
        float h = 60 + 40 * sinf(wx * 0.11f) + 25 * sinf(wx * 0.37f + 1.3f);
        draw_rect(col * 16 - cam_mid % 16, GROUND_Y - (int)h, 16, (int)h, t->hills);
    }
}

static void draw_ground(const World *w, const Theme *t)
{
    int cam = (int)w->camera;
    draw_rect(0, GROUND_Y, SCREEN_W, SCREEN_H - GROUND_Y, t->ground);
    draw_rect(0, GROUND_Y, SCREEN_W, 6, mix(t->ground, 0xFFFFFF, 0.35f));
    /* Tiles, so you can see how fast you're going */
    int tile = 32;
    for (int i = -1; i < SCREEN_W / tile + 2; i++) {
        int wx = cam / tile + i;
        if (wx % 2 == 0) continue;
        draw_rect(i * tile - cam % tile, GROUND_Y + 6, tile, 24, t->ground_dark);
        draw_rect(i * tile - cam % tile + tile / 2, GROUND_Y + 30, tile, 24, t->ground_dark);
    }
}

static void draw_pipe(int sx, const char *label, bool lit)
{
    int top = GROUND_Y - PIPE_H;
    draw_rect(sx - PIPE_W / 2, top + 12, PIPE_W, PIPE_H - 12, PIPE_COLOR);
    draw_rect(sx - PIPE_W / 2 + 6, top + 12, 6, PIPE_H - 12, PIPE_LIGHT);
    draw_rect(sx - PIPE_W / 2 - 5, top, PIPE_W + 10, 14, lit ? 0xF2C230 : PIPE_COLOR);
    draw_rect(sx - PIPE_W / 2 - 5 + 6, top + 2, 6, 10, lit ? 0xFFE58A : PIPE_LIGHT);
    draw_frame(sx - PIPE_W / 2 - 5, top, PIPE_W + 10, 14, 2, PIPE_DARK);
    if (label) {
        Text *t = text_render(label, FONT_MEDIUM, 0xFFFFFF);
        draw_rect(sx - text_w(t) / 2 - 6, top - 34, text_w(t) + 12, text_h(t) + 4, 0x1A1A24);
        draw_text(t, sx - text_w(t) / 2, top - 32);
        text_free(t);
    }
}

/* Front of a pipe, drawn over the player while they sink or rise. */
static void draw_pipe_front(int sx)
{
    int top = GROUND_Y - PIPE_H;
    draw_rect(sx - PIPE_W / 2, top + 12, PIPE_W, PIPE_H - 12, PIPE_COLOR);
    draw_rect(sx - PIPE_W / 2 + 6, top + 12, 6, PIPE_H - 12, PIPE_LIGHT);
    draw_rect(sx - PIPE_W / 2 - 5, top, PIPE_W + 10, 14, PIPE_COLOR);
    draw_frame(sx - PIPE_W / 2 - 5, top, PIPE_W + 10, 14, 2, PIPE_DARK);
}

/* Shortens text to fit max_w, ending in "...". The result is cached by the caller. */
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

static void manage_assets(World *w)
{
    const Console *c = w->console;
    float near_l = w->camera - 500, near_r = w->camera + SCREEN_W + 500;
    float far_l = w->camera - 2000, far_r = w->camera + SCREEN_W + 2000;
    for (int g = 0; g < c->count; g++) {
        float gx = (float)w->game_x[g];
        if (gx >= near_l && gx <= near_r) {
            if (!w->art[g] && !w->art_missing[g]) {
                w->art[g] = image_load_fit(c->games[g].img, ART_W, ART_H);
                if (!w->art[g]) w->art_missing[g] = true;
            }
            if (!w->titles[g]) w->titles[g] = render_fitted(c->games[g].name, FONT_SMALL, 0xFFFFFF, GAME_SPACING - 10);
        } else if (gx < far_l || gx > far_r) {
            if (w->art[g]) { image_free(w->art[g]); w->art[g] = NULL; }
            if (w->titles[g]) { text_free(w->titles[g]); w->titles[g] = NULL; }
            if (w->initials[g]) { text_free(w->initials[g]); w->initials[g] = NULL; }
        }
    }
}

static void draw_game(World *w, int g, int sx, bool focused)
{
    const Console *c = w->console;
    int lift = focused ? 10 : 0;
    int art_top = GROUND_Y - STAND_H - ART_H - lift;

    /* Post */
    draw_rect(sx - 3, art_top + ART_H, 6, GROUND_Y - (art_top + ART_H), 0x5A4636);

    /* Box art, or a plain card with the first letter */
    Image *img = w->art[g];
    if (img) {
        int iw = image_w(img), ih = image_h(img);
        draw_rect(sx - iw / 2 - 3, art_top + ART_H - ih - 3, iw + 6, ih + 6, focused ? 0xF2C230 : 0x1A1A24);
        draw_image(img, sx - iw / 2, art_top + ART_H - ih);
    } else {
        Theme t = theme_for(c->id);
        draw_rect(sx - ART_W / 2 - 3, art_top - 3, ART_W + 6, ART_H + 6, focused ? 0xF2C230 : 0x1A1A24);
        draw_rect(sx - ART_W / 2, art_top, ART_W, ART_H, t.ground_dark);
        if (!w->initials[g]) {
            char s[2] = {c->games[g].name[0], 0};
            w->initials[g] = text_render(s, FONT_LARGE, 0xFFFFFF);
        }
        Text *it = w->initials[g];
        draw_text(it, sx - text_w(it) / 2, art_top + ART_H / 2 - text_h(it) / 2);
    }

    /* Name plate above the art, where the player never covers it */
    Text *title = w->titles[g];
    if (title) {
        int tw = text_w(title), th = text_h(title);
        int ty = art_top - th - 8;
        draw_rect(sx - tw / 2 - 4, ty - 2, tw + 8, th + 4, focused ? 0xF2C230 : 0x1A1A24);
        draw_text(title, sx - tw / 2, ty);
    }
    if (c->games[g].folder) {
        /* Games in subfolders get a small tag for now; doors come later. */
        draw_rect(sx - ART_W / 2 + 3, art_top + 3, 10, 10, 0xD05A9A);
    }
}

static void draw_section_sign(const Section *s, int sx)
{
    draw_rect(sx + 8, GROUND_Y - 120, 8, 120, 0x5A4636);
    draw_rect(sx + 84, GROUND_Y - 120, 8, 120, 0x5A4636);
    draw_rect(sx, GROUND_Y - 170, 100, 64, 0x1A1A24);
    draw_frame(sx, GROUND_Y - 170, 100, 64, 3, 0xF2C230);
    Text *t = text_render(s->label, FONT_LARGE, 0xFFFFFF);
    draw_text(t, sx + 50 - text_w(t) / 2, GROUND_Y - 138 - text_h(t) / 2);
    text_free(t);
}

static void draw_lobby(const World *w)
{
    int sx = 40 - (int)w->camera;
    if (sx > -400) {
        char line[96];
        snprintf(line, sizeof line, "%s", w->console->label);
        draw_rect(sx, GROUND_Y - 230, 240, 120, 0x1A1A24);
        draw_frame(sx, GROUND_Y - 230, 240, 120, 3, 0xF2C230);
        draw_text_now(line, FONT_LARGE, 0xFFFFFF, sx + 16, GROUND_Y - 218);
        snprintf(line, sizeof line, "%d games", w->console->count);
        draw_text_now(line, FONT_MEDIUM, 0xCCCCCC, sx + 16, GROUND_Y - 178);
        draw_text_now("Pipes go to letters", FONT_SMALL, 0xCCCCCC, sx + 16, GROUND_Y - 148);
        draw_rect(sx + 116, GROUND_Y - 110, 8, 110, 0x5A4636);
    }
}

void world_draw(World *w)
{
    const Console *c = w->console;
    Theme theme = theme_for(c->id);
    manage_assets(w);

    draw_background(w, &theme);
    draw_ground(w, &theme);
    draw_lobby(w);

    int cam = (int)w->camera;
    int stand_pipe = pipe_destination(w, w->x) >= 0 && w->on_ground && fabsf(w->vx) < 60 ? 1 : 0;

    for (int s = 0; s < w->section_count; s++) {
        const Section *sec = &w->sections[s];
        int lx = sec->lobby_pipe_x - cam;
        if (lx > -80 && lx < SCREEN_W + 80) {
            bool lit = stand_pipe && fabsf(w->x - sec->lobby_pipe_x) < PIPE_RANGE;
            draw_pipe(lx, sec->label, lit);
        }
        int sx = sec->x - cam;
        if (sx > -120 && sx < SCREEN_W + 20) draw_section_sign(sec, sx + 20);
        int px = sec->pipe_x - cam;
        if (px > -80 && px < SCREEN_W + 80) {
            bool lit = stand_pipe && fabsf(w->x - sec->pipe_x) < PIPE_RANGE;
            draw_pipe(px, "Lobby", lit);
        }
    }

    for (int g = 0; g < c->count; g++) {
        int sx = w->game_x[g] - cam;
        if (sx < -GAME_SPACING || sx > SCREEN_W + GAME_SPACING) continue;
        draw_game(w, g, sx, g == w->focus);
    }

    /* Speed trail while boosting */
    float speed = fabsf(w->vx);
    if (speed > RUN_TOP * 0.97f && w->warp == WARP_NONE) {
        Color trail = mix(theme.sky_bottom, 0xF07A2A, 0.5f);
        for (int k = 3; k >= 1; k--) {
            int idx = (w->trail_head - k * 3 + 32) % 16;
            character_draw(c->id, (int)w->trail_x[idx] - cam, (int)w->trail_y[idx], w->run_phase,
                           w->facing, !w->on_ground, 0, mix(trail, theme.sky_bottom, k / 4.0f));
        }
        if (speed > RUN_TOP * 1.2f) {
            for (int i = 0; i < 6; i++) {
                int ly = 120 + (i * 53 + (int)(w->run_phase * 97)) % 250;
                int lx = ((i * 211) + (int)(w->camera * 1.5f)) % (SCREEN_W + 200) - 100;
                draw_rect(SCREEN_W - lx, ly, 90, 2, 0xFFFFFF);
            }
        }
    }

    float squash = 0;
    if (w->warp == WARP_SINK) squash = w->warp_t;
    if (w->warp == WARP_RISE) squash = 1 - w->warp_t;
    if (squash > 1) squash = 1;
    character_draw(c->id, (int)w->x - cam, (int)w->y, w->run_phase, w->facing,
                   !w->on_ground, squash, CHARACTER_NORMAL);
    if (w->warp != WARP_NONE) draw_pipe_front((int)w->x - cam);

    /* Bouncing "play" marker over the focused game */
    if (w->focus >= 0) {
        int fx = w->game_x[w->focus] - cam;
        int bob = (int)(4 * sinf((float)platform_time() * 8));
        int top = GROUND_Y - STAND_H - ART_H - 10 - 34 + bob;
        draw_rect(fx - 9, top, 18, 6, 0xF2C230);
        draw_rect(fx - 5, top - 6, 10, 6, 0xF2C230);
        draw_rect(fx - 1, top - 10, 2, 4, 0xF2C230);
    }

    /* Top bar */
    draw_rect(0, 0, SCREEN_W, 44, 0x1A1A24);
    if (w->focus >= 0) {
        const Game *g = &c->games[w->focus];
        Text *t = render_fitted(g->name, FONT_MEDIUM, 0xFFFFFF, SCREEN_W - 190);
        draw_text(t, 12, 12);
        text_free(t);
        draw_text_now("Up: play", FONT_MEDIUM, 0xF2C230, SCREEN_W - 100, 12);
        if (g->folder) draw_text_now(g->folder, FONT_SMALL, 0xD05A9A, SCREEN_W - 180, 15);
    } else {
        int sec = section_at(w, w->x);
        char line[96];
        if (sec >= 0) snprintf(line, sizeof line, "%s  /  %s", c->label, w->sections[sec].label);
        else snprintf(line, sizeof line, "%s  /  Lobby", c->label);
        draw_text_now(line, FONT_MEDIUM, 0xFFFFFF, 12, 12);
        if (fabsf(w->vx) > RUN_TOP * 1.1f) draw_text_now("BOOST", FONT_MEDIUM, 0xF07A2A, SCREEN_W - 90, 12);
    }

    /* Bottom hints */
    draw_rect(0, SCREEN_H - 24, SCREEN_W, 24, 0x1A1A24);
    draw_text_now("Run  A: jump  Up: play  Down: pipe  L1/R1: section  B: lobby  L2/R2: console",
                  FONT_SMALL, 0xAAAAAA, 10, SCREEN_H - 21);
}
