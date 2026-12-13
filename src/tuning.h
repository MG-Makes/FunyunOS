/* Numbers that decide how FunyunOS feels. Change these first when tuning.
 * Distances are in pixels (the screen is 640 x 480), times in seconds. */
#ifndef FUNYUN_TUNING_H
#define FUNYUN_TUNING_H

/* Running */
#define RUN_ACCEL        1500.0f /* speed gained per second while holding a direction */
#define RUN_TOP           700.0f /* normal top speed */
#define BOOST_DELAY         0.6f /* time at top speed before the boost starts */
#define BOOST_ACCEL       900.0f
#define BOOST_TOP        1700.0f /* top speed while boosting */
#define SKID_DECEL       5000.0f /* slowing down when pressing the other way */
#define FRICTION         2600.0f /* slowing down with no direction held */

/* Stopping in front of a game */
#define SNAP_BELOW_SPEED  260.0f /* below this speed with nothing held, glide to the nearest game */
#define SNAP_STIFFNESS     14.0f /* how quickly the glide settles; higher is snappier */

/* Jumping */
#define GRAVITY          2000.0f
#define JUMP_SPEED        680.0f
#define JUMP_CUT            0.45f /* letting go of jump early keeps this much of the upward speed */
#define MAX_FALL          1000.0f

/* Camera */
#define CAMERA_FOLLOW       9.0f /* higher follows more tightly */
#define CAMERA_LOOKAHEAD    0.22f /* seconds of movement to look ahead */
#define CAMERA_LOOKAHEAD_MAX 200.0f

/* Level layout */
#define GROUND_Y          404   /* top of the ground */
#define GAME_SPACING      120   /* distance between games */
#define SECTION_GAP       260   /* room for the sign and pipe at the start of a section */
#define TARGET_SECTIONS     6   /* letter sections per world, roughly */
#define ART_W              64   /* box art is shrunk to fit this box */
#define ART_H              88
#define FOCUS_RANGE        48   /* how close you must be to a game to pick it */

/* Warping through pipes */
#define WARP_TIME           0.18f /* sinking in, and again rising out */

#endif
