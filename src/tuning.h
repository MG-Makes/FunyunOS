/* Numbers that decide how FunyunOS feels. Change these first when tuning.
 * Distances are in pixels (the screen is 640 x 480), times in seconds. */
#ifndef FUNYUN_TUNING_H
#define FUNYUN_TUNING_H

/* Running */
#define RUN_ACCEL        1900.0f /* speed gained per second while holding a direction */
#define RUN_TOP           900.0f /* normal top speed */
#define BOOST_DELAY         0.45f /* time at top speed before the boost starts */
#define BOOST_ACCEL      1300.0f
#define BOOST_TOP        2300.0f /* top speed while boosting */
#define SKID_DECEL       6000.0f /* slowing down when pressing the other way */
#define FRICTION         3000.0f /* slowing down with no direction held */

/* Stopping in front of a game */
#define SNAP_BELOW_SPEED  160.0f /* below this speed with nothing held, glide to the nearest stop */
#define SNAP_STIFFNESS      6.0f /* how quickly the glide settles; higher is snappier */

/* Jumping */
#define GRAVITY          2100.0f
#define JUMP_SPEED        700.0f
#define JUMP_CUT            0.45f /* letting go of jump early keeps this much of the upward speed */
#define MAX_FALL         1100.0f
#define DOUBLE_JUMP         0.85f /* the second jump's speed, compared with the first */

/* Camera */
#define CAMERA_FOLLOW       9.0f /* higher follows more tightly */
#define CAMERA_LOOKAHEAD    0.2f  /* seconds of movement to look ahead */
#define CAMERA_LOOKAHEAD_MAX 220.0f

/* Level layout */
#define GROUND_Y          404   /* top of the ground */
#define GAME_SPACING      120   /* distance between games */
/* Gaps in a level, from a short fixed list so the rhythm stays even */
#define STEP_DOOR         192   /* between doors */
#define STEP_PIPE         112   /* between pipes */
#define STEP_ISLAND       128   /* between recent games' islands */
#define STEP_AFTER_DOOR   160   /* from a door (or row) to the next group */
#define STEP_AFTER_SIGN   128   /* from a small sign's right edge to what it names */
#define SECTION_GAP       300   /* room for the sign and pipe at the start of a section */
#define TARGET_SECTIONS     6   /* letter sections per world, roughly */
#define ART_W              64   /* box art is shrunk to fit this box */
#define ART_H              88
#define FOCUS_RANGE        48   /* how close you must be to something to use it */
#define SNAP_RANGE         64   /* only glide to a stop this close; farther away, just slow down */

/* Warping */
#define WARP_TIME           0.2f  /* sinking in, and again rising out */

#endif
