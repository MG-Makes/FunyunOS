/* The overworld's desk: where everything on it stands, and how it's drawn.
 * The design is in design/theme/DESK_GUIDE.md. */
#ifndef FUNYUN_DESK_H
#define FUNYUN_DESK_H

#include <stdbool.h>

#include "level.h"

/* Which room the desk is in: a kid's in the 1990s, or a 30-year-old's in 2026. */
typedef enum { ROOM_RETRO, ROOM_MODERN, ROOMS } Room;
extern Room desk_room; /* change it with desk_set_room, then build the hub again */
extern const char *const ROOM_NAMES[ROOMS];
void desk_set_room(Room room);
/* Each frame that a screen covers the desk: loads its pictures in the background. */
void desk_load_tick(float dt);

/* Where things are, in game pixels from the left end of the hub. */
#define DESK_START       250
#define DESK_BUTTON_X    198  /* the CRT's power button: jump into it to search */
#define DESK_BUTTON_Y    294
#define DESK_NAME_X      150  /* the button beside it: jump into it to set your name */
#define NAME_TYPED_MAX     8  /* letters you can type; name.txt may hold 15 */
#define DESK_CAN_X       480
#define DESK_PHONE_X     142 /* the left end of the modem, behind the computer */
#define DESK_CAN_TOP     (GROUND_Y - 128)
#define DESK_DIE_ABOVE    96  /* the die's bottom, above the can's top */
#define DESK_CHEST_X     644  /* the chest is 176 px wide */
#define DESK_CHEST_TOP   (GROUND_Y - 150) /* the lid, to stand on */
#define DESK_CHEST_HALF  84
#define DESK_CHEST_MOUTH (GROUND_Y - 96)
#define DESK_PILE_X      812  /* the left end of the recent games pile */
#define DESK_PLAYER_X   (DESK_PILE_X + 894) /* the middle of the cassette player, 268 px wide, after the recent games */
#define DESK_PLAYER_HALF 128  /* half the width of its row of buttons, each as wide as the character */
#define DESK_PLAYER_TOP  (GROUND_Y - (desk_room == ROOM_MODERN ? 170 : 146)) /* the top of the buttons: a double jump */
#define DESK_PLAYER_BUTTONS 4
#define DESK_NOTE_X     (DESK_PILE_X + 1056) /* and of the two blocks with the "My Consoles" note */
#define DESK_STANDS        5  /* places to stand on the recent games pile */
#define DESK_EXTRAS_MAX   24  /* room for the block platforms */

/* Its middle, its height, half its width, and the colour of its top. */
typedef struct { int x, y, half; Color top; } DeskStand;
const DeskStand *desk_stands(void);

/* The colour of the top of the pile's standing place at x, for shadows. */
Color desk_stand_color(int x);
Color desk_color(void); /* the desk's own top */

/* Works out the cartridge holders, one cartridge per console. Returns where
 * the last holder ends. Call before the other functions. */
int desk_layout(const Library *lib);
/* A console's cartridge: its middle, half its width and its top. */
void desk_cart(int console, int *x, int *half, int *top);

/* The other things you can stand on: the books under the monitor, the
 * alphabet blocks behind the robot and the note's blocks. Fills out[] and
 * returns how many. */
typedef struct { int x0, x1, y; } DeskPlatform;
/* With one console: how much wider than usual its note is, in pixels (set by
 * desk_layout). What stands after the note moves along by this. */
int desk_note_extra(void);
int desk_extras(DeskPlatform *out, int max);

/* The way back to the overworld at the start of a console's world: that
 * console's cartridge in its holder, or the chest (console -1), with its
 * middle at x. lit: you're at it or going in. */
void desk_way_back(const Level *lv, int x, int console, bool lit, bool entering);

/* The kitchen timer (MODERN only): jump onto it and it counts down a minute,
 * silently. Jumping on it again starts it over. */
void desk_timer_start(void);
void desk_timer_tick(float dt);
int desk_timer_seconds(void); /* what's left, for the tests */
#define DESK_TIMER_STAND 1 /* which of desk_stands() it is */

/* A button on the cassette player was jumped on: it goes down for a moment. */
typedef enum { PLAYER_PREV, PLAYER_NEXT, PLAYER_QUIETER, PLAYER_LOUDER } PlayerButton;
void desk_player_press(int button);

/* The CRT's search button with its twinkle, centred at screen (sx, sy). */
void desk_search_button(int sx, int sy);

/* The name on the backpack and the note ("" for none), and saving a new one. */
const char *desk_name(void);
/* The backpack with this name on it, cut to a frame: shown while you type it. */
void desk_name_preview(const char *name, int x, int y, int w, int h, Color edge);
void desk_set_name(const char *name);

/* 0-100, DESK_CHARGING while plugged in, or -1 if not known. */
#define DESK_CHARGING 500
int desk_battery(void);
/* Wi-Fi: 0 not connected, 1 weak to 3 strong, -1 none on this device (the plain
 * Mini). The modem under the phone shows it. */
int desk_wifi(void);

/* Browser tests: pretend this battery level (500: charging, -1: full). */
void desk_test_battery(int percent);
void desk_test_wifi(int level); /* -2: the real one */

/* The picture that stands for My Room: a bed. */
void desk_home_picture(int x, int y, int w, int h);

/* The room behind the desk. False if the pictures aren't there. */
bool desk_background(const Level *lv);
/* The desk top, between screen x0 and x1. */
void desk_top(const Level *lv, int x0, int x1, int slid);
/* Everything that stands on the desk. */
void desk_things(const Level *lv);

#endif
