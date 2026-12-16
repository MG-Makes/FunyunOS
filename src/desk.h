/* The overworld's desk: where everything on it stands, and how it's drawn.
 * The design is in design/theme/DESK_GUIDE.md. */
#ifndef FUNYUN_DESK_H
#define FUNYUN_DESK_H

#include <stdbool.h>

#include "level.h"

/* Where things are, in game pixels from the left end of the hub. */
#define DESK_START       250
#define DESK_BUTTON_X    198  /* the CRT's power button: jump into it to search */
#define DESK_BUTTON_Y    294
#define DESK_CAN_X       300
#define DESK_CAN_TOP     (GROUND_Y - 128)
#define DESK_DIE_ABOVE    96  /* the die's bottom, above the can's top */
#define DESK_CHEST_X     460
#define DESK_CHEST_MOUTH (GROUND_Y - 64)
#define DESK_STANDS        5  /* places to stand on the recent games pile */

extern const int DESK_STAND_X[DESK_STANDS], DESK_STAND_Y[DESK_STANDS], DESK_STAND_HALF[DESK_STANDS];

/* Works out the cartridge holders, one cartridge per console. Returns where
 * the last holder ends. Call before the other functions. */
int desk_layout(const Library *lib);
/* A console's cartridge: its middle, half its width and its top. */
void desk_cart(int console, int *x, int *half, int *top);

/* The room behind the desk. False if the pictures aren't there. */
bool desk_background(const Level *lv);
/* The desk top, between screen x0 and x1. */
void desk_top(const Level *lv, int x0, int x1);
/* Everything that stands on the desk. */
void desk_things(const Level *lv);

#endif
