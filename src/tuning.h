/* Numbers that decide how FunyunOS feels. Change these first when tuning.
 * Distances are in pixels (the screen is 640 x 480), times in seconds. */
#ifndef FUNYUN_TUNING_H
#define FUNYUN_TUNING_H

/* Running */
#define RUN_DRAW_SPEED    320.0f /* faster than this is drawn as a run, slower as a walk */
#define FAST_DRAW_SPEED  1700.0f /* the last stretch, the boost: crescents, >> and the trail */
#define DJ_LEAD           0.06f /* the double jump flip: crouch, */
#define DJ_SPIN           0.29f /* four quarter turns, */
#define DJ_OPEN           0.06f /* two frames of opening up (this is the first) */
#define DJ_TOTAL          0.47f /* and the whole thing */
#define ARRIVE_TIME       0.4f  /* stepping out of a door on arriving in a level */
#define SKID_DRAW_SPEED   200.0f /* braking above this speed is drawn as a skid */
#define WALK_ACCEL       1900.0f /* speed gained per second up to a run */
#define RUN_ACCEL        1082.0f /* and from there, in one straight climb to the top */
#define BOOST_TOP        2300.0f /* top speed */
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
#define LAND_SOUND_LEAD     0.05f /* the landing sound starts this long before he touches down, so it meets the eye */
#define DOUBLE_JUMP         0.85f /* the second jump's speed, compared with the first */

/* Camera */
#define CAMERA_FOLLOW       9.0f /* higher follows more tightly */
#define CAMERA_LOOKAHEAD    0.2f  /* seconds of movement to look ahead */
#define CAMERA_LOOKAHEAD_MAX 220.0f

/* As you jump you see a bit more: the background rises behind the things in
 * front, far things more than near ones, and more of the desk's top shows */
#define LIFT_FOLLOW        12.0f  /* higher follows the jump more tightly */
#define LIFT_LIMIT        240.0f  /* higher than this above the ground changes nothing more */
#define LIFT_WORLD          0.09f /* in a world: per pixel jumped, for the farthest layer */
#define LIFT_SKY            0.12f /* the overworld's four layers, per pixel jumped */
#define LIFT_VIEW           0.10f
#define LIFT_WALL           0.07f
#define LIFT_PROPS          0.04f

/* Level layout */
#define GROUND_Y          404   /* top of the ground */
#define GAME_SPACING      120   /* distance between games */
/* Gaps in a level, from a short fixed list so the rhythm stays even */
#define DESK_PAST_HOLDER  170   /* the desk ends this far past the last cartridge holder */
#define TEETER_HOLD       0.8f  /* keep holding right this long at the edge and you fall */
#define TEETER_WOBBLE     0.3f  /* ...after this long of it, wobbling turns into panic */
#define STEP_DOOR         192   /* between doors */
#define STEP_PIPE         112   /* between pipes */
#define STEP_ISLAND       128   /* between recent games' islands */
#define STEP_AFTER_DOOR   160   /* from a door (or row) to the next group */
#define STEP_AFTER_SIGN   128   /* from a small sign's right edge to what it names */
#define SECTION_GAP       300   /* room for the sign and pipe at the start of a section */
#define TARGET_SECTIONS     6   /* letter sections per world, roughly */
#define ART_W              68   /* box art is shrunk to fit this box */
#define ART_H              98
#define FOCUS_RANGE        48   /* how close you must be to something to use it */
#define SNAP_RANGE         64   /* only glide to a stop this close; farther away, just slow down */

/* Warping */
#define WARP_TIME           0.2f  /* sinking in, and again rising out */

#endif
