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

/* A place to glide to a stop: x on the floor at height y. */
typedef struct { int x, y; } Stop;

/* A floating platform you can jump up through and land on. */
/* island: drawn as a floating rock island (otherwise something else, such
 * as a pipe, draws it). */
typedef struct { int x0, x1, y; bool island; } Platform;

typedef struct {
    float x, y, vx, vy;
    float shadow_y;   /* the floor below the player: the ground, or a platform under them */
    bool on_ground;   /* standing on the ground or a platform */
    float through;    /* seconds left dropping through platforms */
    int air_jumps;    /* jumps left before landing (the double jump) */
    float spin;       /* 1..0 while doing the double-jump flip */
    float dj_t;       /* seconds since the double jump started; 0 when not flipping */
    float arrive_t;   /* seconds left stepping out of a door */
    float punch_t;    /* seconds left with a fist up after hitting the die */
    float drop_t;     /* seconds since dropping through a platform (0 when not) */
    int fade; /* 255 = solid; the level lowers it while going into a door */
    int force_anim, force_frame; /* the level sets these for going into a door or choosing a game; -1 = none */
    int facing;
    float run_phase;
    float stride;     /* 0..1 through a walking or running step */
    float skid_t;     /* seconds spent braking; 0 when not */
    float rebound_t;  /* seconds left straightening up after a skid */
    float land_t;     /* seconds left in the landing squash */
    float land_cue;   /* seconds left since the landing sound played early; 0 = not played */
    float stretch, stretch_v; /* squash and stretch, with a little spring */
    float blink_timer;
    float idle;       /* seconds standing still, for breathing and looking around */
    float trail_x[TRAIL_LEN], trail_y[TRAIL_LEN];
    int trail_head;
    Puff puffs[MAX_PUFFS];

    float lift; /* how far up you are, eased: the background follows it (LIFT_* in tuning.h) */
    float camera;
    int level_width;
    float edge;       /* the floor ends here (the desk in the hub); 0 = it doesn't */
    float home_x;     /* where you drop back in after falling off */
    float teeter_t;   /* seconds teetering at the edge; 0 when not */
    float push_t;     /* seconds of holding right while teetering */
    bool fell;        /* just dropped back in after falling off; main.c clears it */

    WarpPhase warp;
    float warp_t;
    float warp_to_x, warp_to_y;
} Player;

/* Stands the player at x on the floor at height y. */
void player_place(Player *p, float x, float y, int level_width);

/* Moves the player. When the player lets go, they glide to the nearest
 * stop on the floor they're standing on. */
void player_update(Player *p, const Input *in, float dt, const Stop *stops, int stop_count,
                   const Platform *plats, int plat_count);

/* Starts a pipe warp. sink_first: sink into the pipe here, then rise out
 * of the pipe whose top is at (to_x, to_y). Otherwise rise straight out. */
void player_warp(Player *p, float to_x, float to_y, bool sink_first);

/* Drops the player from the sky at x (search results arrive this way). */
void player_drop(Player *p, float x);

bool player_busy(const Player *p); /* warping or dropping */

/* The x the player would glide to from here, or -1. */
int player_nearest_stop(const Player *p, const Stop *stops, int stop_count);

/* mood: the face on the screen (MOOD_ in character.h); going fast shows
 * the speed face whatever is passed. */
void player_draw(const Player *p, Color trail_color, int mood);

/* For drawing the pipe front over a sinking player. */
float player_sink(const Player *p);

#endif
