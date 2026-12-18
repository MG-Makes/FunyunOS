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
#define DESK_NAME_X      150  /* the button beside it: jump into it to set your name */
#define NAME_TYPED_MAX     8  /* letters you can type; name.txt may hold 15 */
#define DESK_CAN_X       436
#define DESK_CAN_TOP     (GROUND_Y - 128)
#define DESK_DIE_ABOVE    96  /* the die's bottom, above the can's top */
#define DESK_CHEST_X     644  /* the chest is 176 px wide */
#define DESK_CHEST_MOUTH (GROUND_Y - 96)
#define DESK_PILE_X      812  /* the left end of the recent games pile */
#define DESK_NOTE_X     (DESK_PILE_X + 784) /* and of the two blocks with the "My Consoles" note */
/* The shortest desk. The cassette player and its headphones sit further back and
 * scroll slowly; on a shorter desk they would stick out past its end. */
#define DESK_MIN_EDGE  3580
#define DESK_STANDS        5  /* places to stand on the recent games pile */
#define DESK_EXTRAS_MAX   24  /* room for the block platforms */

extern const int DESK_STAND_X[DESK_STANDS], DESK_STAND_Y[DESK_STANDS], DESK_STAND_HALF[DESK_STANDS];

/* The colour of the top of the pile's standing place at x, for shadows. */
Color desk_stand_color(int x);

/* Works out the cartridge holders, one cartridge per console. Returns where
 * the last holder ends. Call before the other functions. */
int desk_layout(const Library *lib);
/* A console's cartridge: its middle, half its width and its top. */
void desk_cart(int console, int *x, int *half, int *top);

/* The other things you can stand on: the books under the monitor, the
 * alphabet blocks behind the robot and the note's blocks. Fills out[] and
 * returns how many. */
typedef struct { int x0, x1, y; } DeskPlatform;
int desk_extras(DeskPlatform *out, int max);

/* The way back to the overworld at the start of a console's world: that
 * console's cartridge in its holder, or the chest (console -1), with its
 * middle at x. lit: you're at it or going in. */
void desk_way_back(const Level *lv, int x, int console, bool lit, bool entering);

/* The CRT's search button with its twinkle, centred at screen (sx, sy). */
void desk_search_button(int sx, int sy);

/* The name on the backpack and the note ("" for none), and saving a new one. */
const char *desk_name(void);
void desk_set_name(const char *name);

/* Browser tests: pretend this battery level (500: charging, -1: full). */
void desk_test_battery(int percent);

/* The room behind the desk. False if the pictures aren't there. */
bool desk_background(const Level *lv);
/* The desk top, between screen x0 and x1. */
void desk_top(const Level *lv, int x0, int x1);
/* Everything that stands on the desk. */
void desk_things(const Level *lv);

#endif
