/* The background and ground of a level, in the look of each console's era,
 * and the sky's time of day. */
#ifndef FUNYUN_SCENERY_H
#define FUNYUN_SCENERY_H

#include <stdbool.h>

#include "character.h"

/* Call once a frame before drawing a level: works out the time of day. */
void scenery_begin(const Theme *t, bool cave);

/* lift: how far above the ground the player is. The background rises a little with it. */
void scenery_back(const Theme *t, bool cave, float camera, float lift);
/* The ground between screen x0 and x1. */
void scenery_ground(const Theme *t, int x0, int x1, float camera);

/* A world colour at the current time of day (darker at night). */
Color scenery_tint(Color c);

/* The hour used for the sky (0..24), or -1 when the clock can't be
 * trusted and the sky stays at daytime. */
float scenery_hour(void);
/* Whether the clock can be trusted (see scenery_hour). */
bool scenery_clock_trusted(void);
/* For tests: pretend it is this hour (-1 to use the real clock). */
void scenery_set_test_hour(float hour);

#endif
