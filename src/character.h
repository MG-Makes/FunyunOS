/* The default character: a plain body with the current console as its head.
 * Heads are simple shapes with no logos. */
#ifndef FUNYUN_CHARACTER_H
#define FUNYUN_CHARACTER_H

#include <stdbool.h>

#include "platform.h"

typedef struct {
    Color sky_top, sky_bottom, hills, ground, ground_dark; /* world colours */
} Theme;

/* Theme for a console folder name such as "GBA". Unknown ones get a default. */
Theme theme_for(const char *console_id);

/* Draws the character standing on (feet_x, feet_y).
 * run_phase: 0..1 through the running cycle. facing: +1 right, -1 left.
 * squash: 0..1, 1 means fully shrunk into a pipe (for warping). */
void character_draw(const char *console_id, int feet_x, int feet_y, float run_phase,
                    int facing, bool in_air, float squash, Color tint);

#define CHARACTER_HEIGHT 64

/* Pass as tint for the normal colours; any other value draws a flat
 * silhouette in that colour (used for the speed trail). */
#define CHARACTER_NORMAL 0xFFFFFFFFu

#endif
