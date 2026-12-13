#include "player.h"

#include <math.h>
#include <string.h>

#include "tuning.h"

void player_place(Player *p, float x, int level_width)
{
    memset(p, 0, sizeof *p);
    p->x = x;
    p->y = GROUND_Y;
    p->on_ground = true;
    p->facing = 1;
    p->level_width = level_width;
    p->blink_timer = 2.0f;
    p->camera = x - SCREEN_W * 0.5f;
    if (p->camera < 0) p->camera = 0;
    if (p->camera > level_width - SCREEN_W) p->camera = (float)(level_width - SCREEN_W);
    for (int i = 0; i < TRAIL_LEN; i++) { p->trail_x[i] = x; p->trail_y[i] = GROUND_Y; }
}

static void snap_camera(Player *p)
{
    p->camera = p->x - SCREEN_W * 0.5f;
    if (p->camera < 0) p->camera = 0;
    if (p->camera > p->level_width - SCREEN_W) p->camera = (float)(p->level_width - SCREEN_W);
    for (int i = 0; i < TRAIL_LEN; i++) { p->trail_x[i] = p->x; p->trail_y[i] = p->y; }
}

static void puff(Player *p, float x, float y, float r, float vx)
{
    for (int i = 0; i < MAX_PUFFS; i++) {
        if (p->puffs[i].life <= 0) {
            p->puffs[i] = (Puff){x, y, r, 1.0f, vx};
            return;
        }
    }
}

static float approach(float v, float target, float step)
{
    if (v < target) return v + step > target ? target : v + step;
    return v - step < target ? target : v - step;
}

int player_nearest_stop(const Player *p, const int *stops, int stop_count)
{
    float aim = p->x + p->vx * 0.12f;
    int best = -1;
    float best_d = 1e9f;
    for (int i = 0; i < stop_count; i++) {
        float d = fabsf(stops[i] - aim);
        if (d < best_d) { best_d = d; best = stops[i]; }
    }
    return best;
}

void player_warp(Player *p, float to_x, bool sink_first)
{
    p->warp = sink_first ? WARP_SINK : WARP_RISE;
    p->warp_t = 0;
    p->warp_to_x = to_x;
    p->vx = p->vy = 0;
    p->boost_time = 0;
    if (!sink_first) {
        p->x = to_x;
        p->y = GROUND_Y;
        p->on_ground = true;
        snap_camera(p);
    }
}

void player_drop(Player *p, float x)
{
    p->x = x;
    p->y = GROUND_Y - 520;
    p->vx = 0;
    p->vy = 200;
    p->on_ground = false;
    p->warp = WARP_DROP;
    p->stretch = 0.25f;
    snap_camera(p);
    p->camera = x - SCREEN_W * 0.5f; /* centre on the landing spot */
    if (p->camera < 0) p->camera = 0;
    if (p->camera > p->level_width - SCREEN_W) p->camera = (float)(p->level_width - SCREEN_W);
}

bool player_busy(const Player *p) { return p->warp != WARP_NONE; }

float player_sink(const Player *p)
{
    if (p->warp == WARP_SINK) return p->warp_t > 1 ? 1 : p->warp_t;
    if (p->warp == WARP_RISE) return p->warp_t > 1 ? 0 : 1 - p->warp_t;
    return 0;
}

static void land(Player *p, float impact)
{
    p->on_ground = true;
    p->stretch = -0.12f - impact * 0.25f;
    p->stretch_v = 0;
    if (impact > 0.3f) {
        puff(p, p->x - 10, GROUND_Y - 4, 6 + impact * 4, -60);
        puff(p, p->x + 10, GROUND_Y - 4, 6 + impact * 4, 60);
    }
}

static void update_effects(Player *p, float dt)
{
    /* Squash and stretch spring back to normal, or towards a stretch in the air. */
    float target = 0;
    if (!p->on_ground) {
        target = -p->vy / 4000.0f;
        if (target > 0.18f) target = 0.18f;
        if (target < -0.06f) target = -0.06f;
    }
    float accel = (target - p->stretch) * 320.0f - p->stretch_v * 16.0f;
    p->stretch_v += accel * dt;
    p->stretch += p->stretch_v * dt;
    if (p->stretch > 0.35f) p->stretch = 0.35f;
    if (p->stretch < -0.4f) p->stretch = -0.4f;

    p->blink_timer -= dt;
    if (p->blink_timer < -0.12f) p->blink_timer = 2.2f + fmodf(p->x * 0.013f, 2.5f);

    for (int i = 0; i < MAX_PUFFS; i++) {
        Puff *f = &p->puffs[i];
        if (f->life <= 0) continue;
        f->life -= dt * 2.4f;
        f->x += f->vx * dt;
        f->y -= 30 * dt;
        f->r += 10 * dt;
    }

    p->trail_head = (p->trail_head + 1) % TRAIL_LEN;
    p->trail_x[p->trail_head] = p->x;
    p->trail_y[p->trail_head] = p->y;
}

static void update_camera(Player *p, float dt)
{
    float ahead = p->vx * CAMERA_LOOKAHEAD;
    if (ahead > CAMERA_LOOKAHEAD_MAX) ahead = CAMERA_LOOKAHEAD_MAX;
    if (ahead < -CAMERA_LOOKAHEAD_MAX) ahead = -CAMERA_LOOKAHEAD_MAX;
    float target = p->x - SCREEN_W * 0.5f + ahead;
    float k = CAMERA_FOLLOW * dt;
    if (k > 1) k = 1;
    p->camera += (target - p->camera) * k;
    if (p->camera < 0) p->camera = 0;
    if (p->camera > p->level_width - SCREEN_W) p->camera = (float)(p->level_width - SCREEN_W);
}

void player_update(Player *p, const Input *in, float dt, const int *stops, int stop_count,
                   int no_snap_before)
{
    if (p->warp == WARP_SINK || p->warp == WARP_RISE) {
        p->warp_t += dt / WARP_TIME;
        if (p->warp_t >= 1.0f) {
            if (p->warp == WARP_SINK) {
                p->x = p->warp_to_x;
                p->y = GROUND_Y;
                snap_camera(p);
                p->warp = WARP_RISE;
                p->warp_t = 0;
            } else {
                p->warp = WARP_NONE;
                p->stretch = 0.2f; /* pop out */
            }
        }
        update_effects(p, dt);
        return;
    }
    if (p->warp == WARP_DROP) {
        p->vy += GRAVITY * dt;
        if (p->vy > MAX_FALL * 1.4f) p->vy = MAX_FALL * 1.4f;
        p->y += p->vy * dt;
        if (p->y >= GROUND_Y) {
            p->y = GROUND_Y;
            p->vy = 0;
            p->warp = WARP_NONE;
            land(p, 1.0f);
            puff(p, p->x, GROUND_Y - 6, 10, 0);
        }
        update_effects(p, dt);
        update_camera(p, dt);
        return;
    }

    int dir = (in->held[BTN_RIGHT] ? 1 : 0) - (in->held[BTN_LEFT] ? 1 : 0);
    float speed = fabsf(p->vx);

    if (dir != 0) {
        p->facing = dir;
        if (p->vx * dir < 0) {
            p->vx += dir * SKID_DECEL * dt; /* turning around */
            p->boost_time = 0;
            if (p->on_ground && speed > 200 && ((int)(p->run_phase * 20) % 3 == 0)) {
                puff(p, p->x - dir * 8, GROUND_Y - 3, 5, -dir * 40.0f);
            }
        } else if (speed < RUN_TOP) {
            p->vx = approach(p->vx, dir * RUN_TOP, RUN_ACCEL * dt);
            p->boost_time = 0;
        } else {
            p->boost_time += dt;
            if (p->boost_time > BOOST_DELAY) {
                if (p->vx * dir < BOOST_TOP - 1 && p->boost_time - dt <= BOOST_DELAY) {
                    puff(p, p->x - dir * 14, GROUND_Y - 8, 9, -dir * 120.0f); /* boost kick */
                }
                p->vx = approach(p->vx, dir * BOOST_TOP, BOOST_ACCEL * dt);
            }
        }
    } else {
        p->boost_time = 0;
        int stop = player_nearest_stop(p, stops, stop_count);
        bool open_area = p->x < no_snap_before;
        if (!p->on_ground || speed > SNAP_BELOW_SPEED || stop < 0 || open_area) {
            if (p->on_ground && speed > 500 && ((int)(p->run_phase * 20) % 4 == 0)) {
                puff(p, p->x, GROUND_Y - 3, 4, p->vx * 0.05f); /* sliding dust */
            }
            p->vx = approach(p->vx, 0, FRICTION * (p->on_ground ? 1.0f : 0.25f) * dt);
        } else {
            float want = (stop - p->x) * SNAP_STIFFNESS;
            if (want > SNAP_BELOW_SPEED) want = SNAP_BELOW_SPEED;
            if (want < -SNAP_BELOW_SPEED) want = -SNAP_BELOW_SPEED;
            p->vx = want;
            if (fabsf(stop - p->x) < 0.5f) { p->x = (float)stop; p->vx = 0; }
        }
    }

    if (in->pressed[BTN_A] && p->on_ground) {
        p->vy = -JUMP_SPEED;
        p->on_ground = false;
        p->stretch = 0.3f;
        p->stretch_v = 0;
        puff(p, p->x, GROUND_Y - 3, 5, 0);
    }
    if (in->released[BTN_A] && p->vy < 0) p->vy *= JUMP_CUT;

    p->vy += GRAVITY * dt;
    if (p->vy > MAX_FALL) p->vy = MAX_FALL;
    p->y += p->vy * dt;
    if (p->y >= GROUND_Y) {
        float impact = p->on_ground ? 0 : p->vy / MAX_FALL;
        p->y = GROUND_Y;
        p->vy = 0;
        if (!p->on_ground) land(p, impact);
    }

    p->x += p->vx * dt;
    if (p->x < 30) { p->x = 30; p->vx = 0; }
    if (p->x > p->level_width - 30) { p->x = (float)(p->level_width - 30); p->vx = 0; }

    p->run_phase += fabsf(p->vx) * dt / 70.0f;
    p->run_phase -= floorf(p->run_phase);

    update_effects(p, dt);
    update_camera(p, dt);
}

static Color mix(Color a, Color b, float t)
{
    int r = (int)(((a >> 16) & 0xff) * (1 - t) + ((b >> 16) & 0xff) * t);
    int g = (int)(((a >> 8) & 0xff) * (1 - t) + ((b >> 8) & 0xff) * t);
    int bl = (int)((a & 0xff) * (1 - t) + (b & 0xff) * t);
    return (Color)((r << 16) | (g << 8) | bl);
}

void player_draw(const Player *p, const char *head_id, Color trail_color)
{
    int cam = (int)p->camera;
    float speed = fabsf(p->vx);
    Pose pose = {
        .run_phase = p->run_phase,
        .facing = p->facing,
        .in_air = !p->on_ground,
        .sink = player_sink(p),
        .stretch = p->stretch,
        .blink = p->blink_timer < 0,
        .speed = speed / BOOST_TOP,
    };

    /* Dust puffs behind the player */
    for (int i = 0; i < MAX_PUFFS; i++) {
        const Puff *f = &p->puffs[i];
        if (f->life <= 0) continue;
        fill_ellipse((int)f->x - cam, (int)f->y, (int)f->r, (int)(f->r * 0.8f), mix(trail_color, 0xFFFFFF, 0.7f));
    }

    /* Speed trail of fading copies */
    if (speed > RUN_TOP * 0.97f && p->warp == WARP_NONE) {
        for (int k = 3; k >= 1; k--) {
            int idx = (p->trail_head - k * 3 + TRAIL_LEN * 2) % TRAIL_LEN;
            Pose ghost = pose;
            ghost.blink = false;
            character_draw(head_id, (int)p->trail_x[idx] - cam, (int)p->trail_y[idx], &ghost,
                           mix(trail_color, 0xFFFFFF, k / 5.0f));
        }
    }

    character_draw(head_id, (int)p->x - cam, (int)p->y, &pose, CHARACTER_NORMAL);
}
