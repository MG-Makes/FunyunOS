#include "player.h"

#include <math.h>
#include <string.h>

#include "style.h"
#include "sound.h"
#include "tuning.h"

void player_place(Player *p, float x, float y, int level_width)
{
    memset(p, 0, sizeof *p);
    p->x = x;
    p->y = y;
    p->on_ground = true;
    p->air_jumps = 1;
    p->facing = 1;
    p->level_width = level_width;
    p->blink_timer = 2.0f;
    p->camera = x - SCREEN_W * 0.5f;
    if (p->camera < 0) p->camera = 0;
    if (p->camera > level_width - SCREEN_W) p->camera = (float)(level_width - SCREEN_W);
    for (int i = 0; i < TRAIL_LEN; i++) { p->trail_x[i] = x; p->trail_y[i] = y; }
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

int player_nearest_stop(const Player *p, const Stop *stops, int stop_count)
{
    float aim = p->x + p->vx * 0.12f;
    int best = -1;
    float best_d = 1e9f;
    for (int i = 0; i < stop_count; i++) {
        if (fabsf(stops[i].y - p->y) > 1.0f) continue; /* on another floor */
        float d = fabsf(stops[i].x - aim);
        if (d < best_d) { best_d = d; best = stops[i].x; }
    }
    return best_d < SNAP_RANGE ? best : -1; /* nothing close: just slow down */
}

/* The platform under x at height y, or -1. */
static int platform_at(const Platform *plats, int n, float x, float y)
{
    for (int i = 0; i < n; i++) {
        if (x >= plats[i].x0 && x <= plats[i].x1 && fabsf(plats[i].y - y) < 1.0f) return i;
    }
    return -1;
}

/* Falling from prev_y to p->y: lands on the ground or the first platform
 * crossed. Returns true on landing. */
static bool fall_onto(Player *p, float prev_y, const Platform *plats, int n)
{
    float floor = GROUND_Y;
    if (p->through <= 0) {
        for (int i = 0; i < n; i++) {
            if (p->x < plats[i].x0 || p->x > plats[i].x1) continue;
            if (prev_y <= plats[i].y && p->y >= plats[i].y && plats[i].y < floor) floor = (float)plats[i].y;
        }
    }
    if (p->y < floor) return false;
    p->y = floor;
    return true;
}

void player_warp(Player *p, float to_x, float to_y, bool sink_first)
{
    p->warp = sink_first ? WARP_SINK : WARP_RISE;
    p->warp_t = 0;
    p->warp_to_x = to_x;
    p->warp_to_y = to_y;
    p->vx = p->vy = 0;
    p->boost_time = 0;
    p->on_ground = true;
    if (sink_first) {
        sound_play(SND_PIPE);
        p->stretch = -0.25f; /* crouch before going down */
    } else {
        p->x = to_x;
        p->y = to_y;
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
    float t = p->warp_t > 1 ? 1 : p->warp_t;
    if (p->warp == WARP_SINK) return t * t;                     /* slow start, then down */
    if (p->warp == WARP_RISE) return (1 - t) * (1 - t);         /* fast out, then ease */
    return 0;
}

static void land(Player *p, float impact)
{
    p->on_ground = true;
    p->air_jumps = 1;
    p->spin = 0;
    p->stretch = -0.12f - impact * 0.25f;
    p->stretch_v = 0;
    if (impact > 0.15f) sound_play(SND_LAND);
    if (impact > 0.3f) {
        puff(p, p->x - 10, p->y - 4, 6 + impact * 4, -60);
        puff(p, p->x + 10, p->y - 4, 6 + impact * 4, 60);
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

    if (p->spin > 0) p->spin -= dt * 3.5f;
    if (p->spin < 0) p->spin = 0;
    if (p->on_ground && fabsf(p->vx) < 1 && p->warp == WARP_NONE) p->idle += dt;
    else p->idle = 0;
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

void player_update(Player *p, const Input *in, float dt, const Stop *stops, int stop_count,
                   const Platform *plats, int plat_count)
{
    if (p->through > 0) p->through -= dt;
    if (p->warp == WARP_SINK || p->warp == WARP_RISE) {
        p->warp_t += dt / WARP_TIME;
        if (p->warp_t >= 1.0f) {
            if (p->warp == WARP_SINK) {
                p->x = p->warp_to_x;
                p->y = p->warp_to_y;
                snap_camera(p);
                p->warp = WARP_RISE;
                p->warp_t = 0;
            } else {
                /* pop out of the pipe with a little hop */
                p->warp = WARP_NONE;
                p->vy = -420;
                p->on_ground = false;
                p->stretch = 0.3f;
                puff(p, p->x - 12, p->y - 4, 6, -50);
                puff(p, p->x + 12, p->y - 4, 6, 50);
            }
        }
        update_effects(p, dt);
        return;
    }
    if (p->warp == WARP_DROP) {
        p->vy += GRAVITY * dt;
        if (p->vy > MAX_FALL * 1.4f) p->vy = MAX_FALL * 1.4f;
        float prev = p->y;
        p->y += p->vy * dt;
        if (fall_onto(p, prev, plats, plat_count)) {
            p->vy = 0;
            p->warp = WARP_NONE;
            land(p, 1.0f);
            puff(p, p->x, p->y - 6, 10, 0);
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
                puff(p, p->x - dir * 8, p->y - 3, 5, -dir * 40.0f);
            }
        } else if (speed < RUN_TOP) {
            p->vx = approach(p->vx, dir * RUN_TOP, RUN_ACCEL * dt);
            p->boost_time = 0;
        } else {
            p->boost_time += dt;
            if (p->boost_time > BOOST_DELAY) {
                if (p->vx * dir < BOOST_TOP - 1 && p->boost_time - dt <= BOOST_DELAY) {
                    puff(p, p->x - dir * 14, p->y - 8, 9, -dir * 120.0f); /* boost kick */
                }
                p->vx = approach(p->vx, dir * BOOST_TOP, BOOST_ACCEL * dt);
            }
        }
    } else {
        p->boost_time = 0;
        int stop = player_nearest_stop(p, stops, stop_count);
        if (!p->on_ground || speed > SNAP_BELOW_SPEED || stop < 0) {
            if (p->on_ground && speed > 500 && ((int)(p->run_phase * 20) % 4 == 0)) {
                puff(p, p->x, p->y - 3, 4, p->vx * 0.05f); /* sliding dust */
            }
            p->vx = approach(p->vx, 0, FRICTION * (p->on_ground ? 1.0f : 0.25f) * dt);
        } else {
            float want = (stop - p->x) * SNAP_STIFFNESS;
            if (want > SNAP_BELOW_SPEED) want = SNAP_BELOW_SPEED;
            if (want < -SNAP_BELOW_SPEED) want = -SNAP_BELOW_SPEED;
            p->vx = want;
            if (fabsf(stop - p->x) < 0.5f) {
                if (fabsf(p->vx) > 1) { /* arriving: a little squash and two puffs of dust */
                    p->stretch = -0.2f;
                    p->stretch_v = 0;
                    puff(p, p->x - 10, p->y - 3, 4, -40);
                    puff(p, p->x + 10, p->y - 3, 4, 40);
                }
                p->x = (float)stop;
                p->vx = 0;
            }
        }
    }

    if (in->pressed[BTN_A] && p->on_ground) {
        p->vy = -JUMP_SPEED;
        p->on_ground = false;
        p->air_jumps = 1;
        p->stretch = 0.3f;
        p->stretch_v = 0;
        puff(p, p->x, p->y - 3, 5, 0);
        sound_play(SND_JUMP);
    } else if (in->pressed[BTN_A] && p->air_jumps > 0) {
        /* double jump: a second, slightly smaller jump with a puff under the feet */
        p->air_jumps--;
        p->vy = -JUMP_SPEED * DOUBLE_JUMP;
        sound_play(SND_JUMP2);
        p->stretch = 0.35f;
        p->stretch_v = 0;
        p->spin = 1;
        puff(p, p->x - 8, p->y + 2, 7, -40);
        puff(p, p->x + 8, p->y + 2, 7, 40);
    }
    if (in->released[BTN_A] && p->vy < 0) p->vy *= JUMP_CUT;
    /* Down on a platform drops through it */
    if (in->pressed[BTN_DOWN] && p->on_ground && p->y < GROUND_Y - 1) {
        p->through = 0.18f;
        p->on_ground = false;
    }

    p->x += p->vx * dt;
    /* Walked off the edge of a platform */
    if (p->on_ground && p->y < GROUND_Y - 1 && platform_at(plats, plat_count, p->x, p->y) < 0) {
        p->on_ground = false;
    }

    if (!p->on_ground) {
        float prev = p->y;
        p->vy += GRAVITY * dt;
        if (p->vy > MAX_FALL) p->vy = MAX_FALL;
        p->y += p->vy * dt;
        if (p->vy > 0 && fall_onto(p, prev, plats, plat_count)) {
            float impact = p->vy / MAX_FALL;
            p->vy = 0;
            land(p, impact);
        }
    }

    if (p->x < 30) { p->x = 30; p->vx = 0; }
    if (p->x > p->level_width - 30) { p->x = (float)(p->level_width - 30); p->vx = 0; }

    p->run_phase += fabsf(p->vx) * dt / 70.0f;
    p->run_phase -= floorf(p->run_phase);

    update_effects(p, dt);
    update_camera(p, dt);
}

void player_draw(const Player *p, const char *head_id, Color trail_color, int mood)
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
        .spin = p->spin,
        .mood = speed > RUN_TOP * 0.97f ? MOOD_SPEED : mood,
    };
    /* Standing still: breathe, and after a while look around */
    if (p->idle > 0.4f) {
        pose.stretch += 0.05f * sinf(p->idle * 2.6f);
        float c = fmodf(p->idle, 7.0f);
        if (p->idle > 3 && ((c > 4.0f && c < 4.7f) || (c > 5.3f && c < 5.8f))) pose.facing = -pose.facing;
    }

    /* A soft shadow on whatever is below, smaller the higher up */
    if (p->warp != WARP_SINK && p->warp != WARP_RISE) {
        float floor = GROUND_Y;
        float h = floor - p->y;
        if (h < 0) h = 0;
        float k = 1.0f - h / 300.0f;
        if (k > 0.2f && p->on_ground) {
            fill_ellipse((int)p->x - cam, (int)p->y, (int)(16 * k), 3, mix(trail_color, 0x000000, 0.45f));
        } else if (k > 0.2f) {
            fill_ellipse((int)p->x - cam, (int)floor, (int)(14 * k), 3, mix(trail_color, 0x000000, 0.35f));
        }
    }

    /* Dust puffs behind the player */
    for (int i = 0; i < MAX_PUFFS; i++) {
        const Puff *f = &p->puffs[i];
        if (f->life <= 0) continue;
        fill_ellipse((int)f->x - cam, (int)f->y, (int)f->r, (int)(f->r * 0.8f), mix(trail_color, 0xFFFFFF, 0.7f));
    }

    /* Speed trail: five see-through copies, purple right behind, then
     * pinker and fainter further back */
    if (speed > RUN_TOP * 0.97f && p->warp == WARP_NONE) {
        static const Color tint[] = {0x8A4AE8, 0xA650E2, 0xC458D8, 0xE268CC, 0xFF78C0};
        static const int alpha[] = {180, 140, 100, 65, 35};
        draw_blend_begin();
        for (int k = 5; k >= 1; k--) {
            int idx = (p->trail_head - k * 3 + TRAIL_LEN * 2) % TRAIL_LEN;
            Pose ghost = pose;
            ghost.blink = false;
            ghost.mood = MOOD_NORMAL;
            draw_blend_layer(alpha[k - 1]);
            character_draw(head_id, (int)p->trail_x[idx] - cam, (int)p->trail_y[idx], &ghost, tint[k - 1]);
        }
        draw_blend_end();
    }

    character_draw(head_id, (int)p->x - cam, (int)p->y, &pose, CHARACTER_NORMAL);
}
