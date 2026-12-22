/* The player's character (a little handheld in a cap), and the consoles:
 * simple shapes with no logos. */
#ifndef FUNYUN_CHARACTER_H
#define FUNYUN_CHARACTER_H

#include <stdbool.h>

#include "platform.h"

/* How a world's background and ground are drawn: each console gets the
 * look of its era (see scenery.c). */
typedef enum {
    SCENE_PLAIN,
    SCENE_GB,       /* four-shade handheld screens: GB, SGB, Pokemon Mini, Mega Duck, Supervision, Game & Watch, Virtual Boy */
    SCENE_GBC,      /* colour handhelds: GBC, Game Gear, Neo Geo Pocket, WonderSwan, Lynx */
    SCENE_GBA,      /* GBA, DS */
    SCENE_NES,      /* 8-bit consoles: NES, Famicom Disk System, Master System */
    SCENE_SNES,     /* SNES, Satellaview, Sufami Turbo */
    SCENE_MD,       /* Genesis, Sega CD, 32X */
    SCENE_PS,       /* PlayStation, Saturn */
    SCENE_ARCADE,   /* Arcade, CPS1-3, Neo Geo, Neo Geo CD */
    SCENE_ATARI,    /* early home consoles: Atari 2600/5200/7800, Intellivision, ColecoVision, Odyssey2, ... */
    SCENE_COMPUTER, /* home computers: C64, VIC-20, ZX Spectrum, CPC, MSX, Amiga, DOS, ScummVM */
    SCENE_VECTOR,   /* Vectrex: glowing lines on black */
    SCENE_SPACE,    /* PC Engine family: stars, a ringed planet, metal floor */
    SCENE_FANTASY,  /* PICO-8, TIC-80: big chunky pixels */
} Scene;

typedef struct {
    Color sky_top, sky_bottom, hills, ground, ground_dark; /* world colours */
    Color accent;                                           /* signs and highlights */
    Scene scene;
} Theme;

/* Theme for a console folder name such as "GBA". Unknown ones get a default. */
Theme theme_for(const char *console_id);

/* A console's shape with no face (doors, signs, cards without box art),
 * centred on cx, standing on bottom. */
void console_icon_draw(const char *console_id, int cx, int bottom, float scale);
/* Height of that drawing at scale 1. */
int console_icon_w(const char *console_id);
int console_icon_h(const char *console_id);
bool console_icon_drawn(const char *console_id);   /* has its own picture: always drawn whole */
bool console_icon_upright(const char *console_id); /* taller than wide: not turned on a cartridge */

/* What the face on the screen shows. */
enum { MOOD_NORMAL, MOOD_HAPPY, MOOD_SPEED, MOOD_LOVE };

typedef struct {
    int anim, frame; /* which drawing: an ANIM_ value from sprites.h, and the step in it */
    int facing;      /* +1 right, -1 left */
    float sink;      /* 0..1, 1 means fully sunk into a pipe */
    float spin;      /* 1..0 during the double-jump flip */
    int mood;        /* the face on the screen: one of the MOOD_ values */
} Pose;

#define CHARACTER_HEIGHT 60

/* Pass as tint for the normal colours; any other value draws a flat
 * silhouette in that colour (used for the speed trail). */
#define CHARACTER_NORMAL 0xFFFFFFFFu

/* The colours you can give the handheld and its cap, the same list for
 * both. */
#define LOOK_COLOURS 24
typedef struct { const char *name; Color rgb; } LookColour;
extern const LookColour LOOK_LIST[LOOK_COLOURS];
#define LOOK_WHITE 0 /* the handheld as drawn */
#define LOOK_RED   7 /* the cap as drawn */

/* The colour with this name, or `otherwise`. */
int look_colour(const char *name, int otherwise);
/* Draw the character in these colours from now on. */
void character_set_look(int shell, int cap);
/* A sprite palette entry in the current colours. */
Color character_color(int entry);

/* Draws the character standing on (feet_x, feet_y). */
void character_draw(int feet_x, int feet_y, const Pose *pose, Color tint);
/* The same with each sprite pixel `px` screen pixels wide (2 is the game's
 * size). */
void character_draw_scaled(int feet_x, int feet_y, const Pose *pose, Color tint, int px);

/* Filled shapes made of rows of rectangles. */
void fill_ellipse(int cx, int cy, int rx, int ry, Color c);
void fill_round_rect(int x, int y, int w, int h, int r, Color c);

#endif
