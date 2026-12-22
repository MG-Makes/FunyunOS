#include "player.h"

#include <math.h>
#include <string.h>

#include "style.h"
#include "sound.h"
#include "sprites.h"
#include "tuning.h"

static float lift_now(const Player *p)
{
    float up = GROUND_Y - p->y;
    return up < 0 ? 0 : up > LIFT_LIMIT ? LIFT_LIMIT : up;
}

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
    p->force_anim = -1;
    p->fade = 255;
    p->lift = lift_now(p);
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
    if (p->edge > 0 && (p->x > p->edge || prev_y > GROUND_Y + 1)) floor = 1e9f; /* past the edge */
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
    p->lift = lift_now(p);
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
    p->dj_t = 0;
    p->stretch = -0.12f - impact * 0.25f;
    p->stretch_v = 0;
    p->land_t = impact > 0.15f ? 0.22f : 0;
    if (impact > 0.15f && p->land_cue <= 0) sound_play(SND_LAND); /* unless it already played early */
    p->land_cue = 0;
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
    if (p->land_t > 0) p->land_t -= dt;
    if (p->dj_t > 0) p->dj_t += dt;
    if (p->dj_t > DJ_TOTAL) p->dj_t = 0;
    if (p->arrive_t > 0) p->arrive_t -= dt;
    if (p->punch_t > 0) p->punch_t -= dt;
    if (p->drop_t > 0) p->drop_t += dt;
    if (p->drop_t > 0.45f || p->on_ground) p->drop_t = 0;
    if (p->rebound_t > 0) p->rebound_t -= dt;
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

/* Keeps track of what the character is doing, for choosing its drawing. */
static void update_moves(Player *p, int dir, float dt)
{
    float speed = fabsf(p->vx);
    /* The legs never slow down as the body speeds up: the run starts at the
     * pace the walk ends on. In step cycles a second. */
    float rate;
    if (speed <= 5) rate = 0;
    else if (speed < RUN_DRAW_SPEED) rate = 1.2f + 1.2f * speed / RUN_DRAW_SPEED;
    else if (speed <= FAST_DRAW_SPEED)
        rate = 2.4f + 1.2f * (speed - RUN_DRAW_SPEED) / (FAST_DRAW_SPEED - RUN_DRAW_SPEED);
    else /* the crescents: 6 turns a second, rising to 9 at top speed */
        rate = 6.0f + 3.0f * fminf(1.0f, (speed - FAST_DRAW_SPEED) / (BOOST_TOP - FAST_DRAW_SPEED));
    p->stride += rate * dt;
    p->stride -= floorf(p->stride);

    bool braking = p->on_ground && speed > SKID_DRAW_SPEED && (dir == 0 || p->vx * dir < 0);
    if (braking) {
        p->skid_t += dt;
    } else {
        if (p->skid_t > 0.05f && speed < SKID_DRAW_SPEED) p->rebound_t = 0.12f;
        p->skid_t = 0;
    }
}

/* The drawing that fits what the player is doing. */
static void choose_frame(const Player *p, Pose *pose)
{
    float speed = fabsf(p->vx);
    pose->frame = 0;
    if (p->force_anim >= 0) {
        pose->anim = p->force_anim;
        pose->frame = p->force_frame;
        if (pose->anim != ANIM_WALK) pose->facing = 1; /* front and back views are drawn symmetric */
    } else if (p->warp == WARP_SINK || p->warp == WARP_RISE) {
        pose->anim = ANIM_PIPE;
        pose->frame = (int)(fminf(1.0f, p->warp == WARP_SINK ? p->warp_t : 1 - p->warp_t) * 6.99f);
        pose->facing = 1;
    } else if (p->warp == WARP_DROP) {
        pose->anim = ANIM_DROPIN;
        pose->frame = (int)(p->y * 0.25f) % 6;
        pose->facing = 1;
    } else if (!p->on_ground && p->dj_t > 0 && p->warp == WARP_NONE) {
        /* crouch, four quarter turns, then two frames of opening up */
        float t = p->dj_t;
        if (t < DJ_LEAD) { pose->anim = ANIM_SQUASH; pose->frame = 1; }
        else if (t < DJ_LEAD + DJ_SPIN) {
            pose->anim = ANIM_SPIN;
            pose->frame = (int)((t - DJ_LEAD) / DJ_SPIN * 3.99f);
        } else {
            pose->anim = ANIM_UNTUCK;
            pose->frame = t < DJ_LEAD + DJ_SPIN + DJ_OPEN ? 0 : 1;
        }
        pose->facing = p->facing;
    } else if (!p->on_ground && p->punch_t > 0) {
        pose->anim = ANIM_PUNCH;
        pose->frame = 1;
        pose->facing = 1;
    } else if (!p->on_ground && p->drop_t > 0 && p->drop_t < 0.3f) {
        pose->anim = ANIM_DROPTHRU;
        pose->frame = p->drop_t > 0.14f;
        pose->facing = 1;
    } else if (!p->on_ground) {
        pose->anim = p->vy < -450 ? ANIM_TAKEOFF : p->vy < -150 ? ANIM_RISE : p->vy < 150 ? ANIM_APEX : ANIM_FALL;
    } else if (p->land_t > 0 && speed < SKID_DRAW_SPEED) {
        pose->anim = p->land_t > 0.08f ? ANIM_SQUASH : ANIM_SPRING;
        pose->frame = p->land_t > 0.15f ? 0 : 1;
    } else if (p->teeter_t > 0) {
        /* rocking on the edge; keep pushing and it turns into a panic */
        if (p->push_t > TEETER_WOBBLE) {
            pose->anim = ANIM_PANIC;
            pose->frame = (int)(p->teeter_t * 12) % 4;
        } else {
            pose->anim = ANIM_WOBBLE;
            pose->frame = (int)(p->teeter_t * 8) % 4;
        }
        pose->facing = 1;
    } else if (p->skid_t > 0) {
        pose->anim = ANIM_SKID;
        pose->frame = p->skid_t > 0.06f;
        pose->facing = p->vx > 0 ? 1 : -1; /* feet first, the way it's sliding */
    } else if (speed > FAST_DRAW_SPEED) {
        pose->anim = ANIM_FAST;
        pose->frame = (int)(p->stride * 4); /* one turn of the crescent */
    } else if (speed > RUN_DRAW_SPEED) {
        pose->anim = ANIM_RUN;
        pose->frame = (int)(p->stride * 12);
    } else if (speed > 5) {
        pose->anim = ANIM_WALK;
        pose->frame = (int)(p->stride * 12);
    } else if (p->rebound_t > 0) {
        pose->anim = ANIM_REBOUND;
    } else if (p->arrive_t > 0) {
        pose->anim = ANIM_DOOROUT;
        pose->frame = (int)((1 - p->arrive_t / ARRIVE_TIME) * 4.99f);
        pose->facing = 1;
    } else {
        float c = fmodf(p->idle, 6.0f);
        bool tip = ((int)(p->idle / 6.0f)) % 2 == 1; /* every other time: tip the cap instead of waving */
        if (p->idle > 3 && c > 4.0f && c < 5.2f && tip) {
            static const int seq[] = {0, 1, 1, 2, 3, 3, 4, 4, 3, 2, 1, 0};
            pose->anim = ANIM_CAPTIP;
            pose->frame = seq[(int)((c - 4.0f) * 10) % 12];
            pose->facing = 1;
        } else if (p->idle > 3 && c > 4.0f && c < 4.8f && !tip) {
            pose->anim = ANIM_WAVE;
            pose->frame = (int)((c - 4.0f) * 5) % 2;
        } else if (p->blink_timer < 0 && pose->mood == MOOD_NORMAL) {
            pose->anim = ANIM_BLINK;
        } else {
            pose->anim = ANIM_STAND;
            pose->frame = fmodf(p->idle, 1.6f) > 1.1f; /* breathing */
        }
    }
}

static void update_lift(Player *p, float dt)
{
    float k = LIFT_FOLLOW * dt;
    p->lift += (lift_now(p) - p->lift) * (k > 1 ? 1 : k);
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
    update_lift(p, dt);
    if (p->through > 0) p->through -= dt;
    /* where the shadow falls: the nearest platform under the feet, else the ground */
    p->shadow_y = GROUND_Y;
    if (p->through <= 0) {
        for (int i = 0; i < plat_count; i++) {
            if (p->x < plats[i].x0 || p->x > plats[i].x1) continue;
            if (plats[i].y >= p->y - 1 && plats[i].y < p->shadow_y) p->shadow_y = (float)plats[i].y;
        }
    }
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
            if (p->on_ground && speed > 200 && ((int)(p->run_phase * 20) % 3 == 0)) {
                puff(p, p->x - dir * 8, p->y - 3, 5, -dir * 40.0f);
            }
        } else {
            float accel = speed < RUN_DRAW_SPEED ? WALK_ACCEL : RUN_ACCEL;
            p->vx = approach(p->vx, dir * BOOST_TOP, accel * dt);
            if (p->on_ground && speed < FAST_DRAW_SPEED && fabsf(p->vx) >= FAST_DRAW_SPEED) {
                puff(p, p->x - dir * 14, p->y - 8, 9, -dir * 120.0f); /* boost kick */
            }
        }
    } else {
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
        p->dj_t = 0.0001f;
        p->arrive_t = 0;
        puff(p, p->x - 8, p->y + 2, 7, -40);
        puff(p, p->x + 8, p->y + 2, 7, 40);
    }
    if (in->released[BTN_A] && p->vy < 0) p->vy *= JUMP_CUT;
    /* Down on a platform drops through it */
    if (in->pressed[BTN_DOWN] && p->on_ground && p->y < GROUND_Y - 1) {
        p->through = 0.18f;
        p->on_ground = false;
        p->drop_t = 0.001f;
    }

    p->x += p->vx * dt;
    /* Walked off the edge of a platform */
    if (p->on_ground && p->y < GROUND_Y - 1 && platform_at(plats, plat_count, p->x, p->y) < 0) {
        p->on_ground = false;
    }

    if (!p->on_ground) {
        float prev = p->y;
        if (p->land_cue > 0) p->land_cue -= dt;
        p->vy += GRAVITY * dt;
        if (p->vy > MAX_FALL) p->vy = MAX_FALL;
        p->y += p->vy * dt;
        if (p->vy > 0 && fall_onto(p, prev, plats, plat_count)) {
            float impact = p->vy / MAX_FALL;
            p->vy = 0;
            land(p, impact);
        } else if (p->vy > 0 && p->land_cue <= 0) {
            /* Sound takes a moment to reach the ears, so if he'll touch down
             * within LAND_SOUND_LEAD, play the landing sound now. */
            Player ahead = *p;
            float vy = p->vy + GRAVITY * LAND_SOUND_LEAD;
            if (vy > MAX_FALL) vy = MAX_FALL;
            ahead.x += p->vx * LAND_SOUND_LEAD;
            ahead.y += (p->vy + vy) * 0.5f * LAND_SOUND_LEAD;
            if (vy / MAX_FALL > 0.15f && fall_onto(&ahead, p->y, plats, plat_count)) {
                sound_play(SND_LAND);
                p->land_cue = 2 * LAND_SOUND_LEAD;
            }
        }
    }

    if (p->x < 30) { p->x = 30; p->vx = 0; }
    if (p->x > p->level_width - 30) { p->x = (float)(p->level_width - 30); p->vx = 0; }

    /* The end of the desk. Running into it stops you, teetering. You only go
     * over if you jump off or keep holding right. */
    if (p->edge > 0) {
        if (p->on_ground && p->y >= GROUND_Y - 1 && p->x >= p->edge && p->vx >= 0) {
            p->x = p->edge;
            p->vx = 0;
            p->skid_t = 0;
            if (p->teeter_t == 0) {
                puff(p, p->x - 12, p->y - 3, 7, -60);
                sound_play(SND_LAND);
            }
            p->teeter_t += dt;
            p->push_t = dir > 0 ? p->push_t + dt : 0;
            if (p->push_t > TEETER_HOLD) {
                p->x += 16;
                p->vx = 120;
                p->vy = -240;
                p->on_ground = false;
                p->teeter_t = p->push_t = 0;
            }
        } else {
            p->teeter_t = p->push_t = 0;
        }
        if (p->y > GROUND_Y + 1 && p->x < p->edge + 14) p->x = p->edge + 14; /* below the desk top */
        if (p->y > SCREEN_H + 90) { /* gone: drop back in at the start */
            player_drop(p, p->home_x);
            p->facing = 1;
            p->fell = true;
            return;
        }
    }

    p->run_phase += fabsf(p->vx) * dt / 70.0f;
    p->run_phase -= floorf(p->run_phase);
    update_moves(p, dir, dt);

    update_effects(p, dt);
    update_camera(p, dt);
}

void player_draw(const Player *p, Color trail_color, int mood)
{
    int cam = (int)p->camera;
    float speed = fabsf(p->vx);
    Pose pose = {
        .facing = p->facing,
        .sink = player_sink(p),
        .spin = p->spin,
        .mood = mood,
    };
    choose_frame(p, &pose);

    /* A soft shadow on whatever is below, smaller the higher up */
    if (p->warp != WARP_SINK && p->warp != WARP_RISE) {
        float floor = p->shadow_y > 0 ? p->shadow_y : GROUND_Y;
        float h = floor - p->y;
        if (h < 0) h = 0;
        float k = 1.0f - h / 300.0f;
        if (p->edge > 0 && p->x > p->edge) {
            /* nothing under you */
        } else if (k > 0.2f && p->on_ground) {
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

    /* Speed trail: four see-through copies, close together, purple right behind, then
     * pinker and fainter further back */
    if (speed > FAST_DRAW_SPEED && p->warp == WARP_NONE) {
        static const Color tint[] = {0x8A4AE8, 0xB054DE, 0xD660D2, 0xFF78C0};
        static const int alpha[] = {180, 130, 85, 45};
        draw_blend_begin();
        for (int k = 4; k >= 1; k--) {
            int idx = (p->trail_head - k + TRAIL_LEN) % TRAIL_LEN;
            Pose ghost = pose;
            ghost.mood = MOOD_NORMAL;
            draw_blend_layer(alpha[k - 1]);
            character_draw((int)p->trail_x[idx] - cam, (int)p->trail_y[idx], &ghost, tint[k - 1]);
        }
        draw_blend_end();
    }

    if (p->fade < 255) {
        if (p->fade > 0) {
            draw_blend_begin();
            draw_blend_layer(p->fade);
            character_draw((int)p->x - cam, (int)p->y, &pose, CHARACTER_NORMAL);
            draw_blend_end();
        }
        return;
    }
    character_draw((int)p->x - cam, (int)p->y, &pose, CHARACTER_NORMAL);
}
