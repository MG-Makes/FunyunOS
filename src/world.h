/* One console's world: its games laid out along a level, the player,
 * the camera and the warp pipes. */
#ifndef FUNYUN_WORLD_H
#define FUNYUN_WORLD_H

#include <stdbool.h>

#include "library.h"
#include "platform.h"

#define MAX_SECTIONS 27

typedef struct {
    int first, count;  /* games in this section */
    char label[8];     /* "A-D" */
    int x;             /* where the section starts */
    int pipe_x;        /* its pipe back to the lobby */
    int lobby_pipe_x;  /* its pipe in the lobby */
} Section;

typedef enum { WARP_NONE, WARP_SINK, WARP_RISE } WarpPhase;

typedef struct {
    const Console *console;
    int width;
    int lobby_start_x;

    Section sections[MAX_SECTIONS];
    int section_count;

    int *game_x;       /* x of each game's stand */
    Image **art;       /* loaded when near the screen, freed when far */
    bool *art_missing;
    Text **titles;
    Text **initials;   /* big first letter, for games with no box art */

    int *stops;        /* every x the player can glide to a stop at: games and pipes */
    int stop_count;

    /* player */
    float x, y, vx, vy;
    bool on_ground;
    int facing;
    float boost_time;
    float run_phase;
    float trail_x[16], trail_y[16];
    int trail_head;

    float camera;
    int focus; /* game in front of the player, or -1 */

    WarpPhase warp;
    float warp_t;
    float warp_to_x;

    double entered_at; /* for measuring how long it takes to reach a game */
} World;

void world_init(World *w, const Console *c);
void world_free(World *w);

/* Moves everything on by dt seconds. Returns the game the player chose
 * to play this frame, or -1. */
int world_update(World *w, const Input *in, float dt);

void world_draw(World *w);

#endif
