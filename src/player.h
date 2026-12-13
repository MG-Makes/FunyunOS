/* The player: movement, jumping, gliding to a stop, warps, the camera and
 * the little effects around them. Shared by every level. */
#ifndef FUNYUN_PLAYER_H
#define FUNYUN_PLAYER_H

#include <stdbool.h>

#include "character.h"
#include "platform.h"

#define TRAIL_LEN 16
#define MAX_PUFFS 24

typedef struct { float x, y, r, life, vx; } Puff;

typedef enum { WARP_NONE, WARP_SINK, WARP_RISE, WARP_DROP } WarpPhase;

typedef struct {
    float x, y, vx, vy;
    bool on_ground;
    int facing;
    float boost_time;
    float run_phase;
    float stretch, stretch_v; /* squash and stretch, with a little spring */
    float blink_timer;
    float trail_x[TRAIL_LEN], trail_y[TRAIL_LEN];
    int trail_head;
    Puff puffs[MAX_PUFFS];

    float camera;
    int level_width;

    WarpPhase warp;
    float warp_t;
    float warp_to_x;
} Player;

void player_place(Player *p, float x, int level_width);

/* Moves the player. stops: sorted x positions to glide to a stop at.
 * no_snap_before: no gliding to stops left of this x (the open start area). */
void player_update(Player *p, const Input *in, float dt, const int *stops, int stop_count,
                   int no_snap_before);

/* Starts a pipe warp. sink_first: sink here, then rise at to_x.
 * Otherwise rise straight out at to_x. */
void player_warp(Player *p, float to_x, bool sink_first);

/* Drops the player from the sky at x (search results arrive this way). */
void player_drop(Player *p, float x);

bool player_busy(const Player *p); /* warping or dropping */

/* The x the player would glide to from here, or -1. */
int player_nearest_stop(const Player *p, const int *stops, int stop_count);

void player_draw(const Player *p, const char *head_id, Color trail_color);

/* For drawing the pipe front over a sinking player. */
float player_sink(const Player *p);

#endif
