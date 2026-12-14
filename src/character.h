/* The default character: a small pudgy body with the current console as its
 * head. Heads are simple shapes with no logos. */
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
int console_icon_h(const char *console_id);

/* What the face on the screen shows. */
enum { MOOD_NORMAL, MOOD_HAPPY, MOOD_SPEED, MOOD_LOVE };

typedef struct {
    float run_phase; /* 0..1 through the running cycle */
    int facing;      /* +1 right, -1 left */
    bool in_air;
    float sink;      /* 0..1, 1 means fully sunk into a pipe */
    float stretch;   /* 0 normal, >0 tall and thin, <0 squashed flat */
    bool blink;
    float speed;     /* 0..1 of top speed, leans the body forward */
    float spin;      /* 1..0 during the double-jump flip */
    int mood;        /* the face on the screen: one of the MOOD_ values */
} Pose;

#define CHARACTER_HEIGHT 60

/* Pass as tint for the normal colours; any other value draws a flat
 * silhouette in that colour (used for the speed trail). */
#define CHARACTER_NORMAL 0xFFFFFFFFu

/* Draws the character standing on (feet_x, feet_y). */
void character_draw(const char *console_id, int feet_x, int feet_y, const Pose *pose, Color tint);

/* Filled shapes made of rows of rectangles. */
void fill_ellipse(int cx, int cy, int rx, int ry, Color c);
void fill_round_rect(int x, int y, int w, int h, int r, Color c);

#endif
