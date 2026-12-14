/* A level: a strip of ground with things along it that the player can use.
 *
 * The hub:           the search magnifier, recent games on rising
 *                    platforms, and a way into each console's world.
 * A console's world: a lobby (tube back to the hub, search, a pipe per
 *                    letter section, a door per subfolder), then the
 *                    letter sections of games.
 * A cave:            the same as a world, for the games in one subfolder. */
#ifndef FUNYUN_LEVEL_H
#define FUNYUN_LEVEL_H

#include <stdbool.h>

#include "character.h"
#include "library.h"
#include "platform.h"
#include "player.h"

typedef enum { LEVEL_HUB, LEVEL_WORLD, LEVEL_CAVE } LevelKind;
typedef enum { SPOT_GAME, SPOT_PIPE, SPOT_DOOR, SPOT_SEARCH, SPOT_HUB } SpotKind;
typedef enum { ACT_NONE, ACT_PLAY, ACT_DOOR, ACT_SEARCH, ACT_BACK, ACT_HUB } ActionKind;

typedef struct {
    SpotKind kind;
    int x, y;          /* y: the floor it stands on (the ground or a platform) */
    int console, game; /* SPOT_GAME: which game. SPOT_DOOR in the hub: which console */
    int dest_x;        /* SPOT_PIPE: where it leads */
    char *folder;      /* SPOT_DOOR in a world: the subfolder it leads to */
    char label[64];    /* pipes and doors */
    int count;         /* doors: how many games are behind them */
    bool is_return;    /* a section's pipe back to the lobby */
    Image *art;
    bool art_missing;
    Text *title, *title2; /* the game's name, on up to two lines */
} Spot;

typedef struct { int x; char label[8]; } Section;

typedef struct {
    int x, w;
    bool arrow; /* a pointing signpost rather than a board */
    char title[64], line1[64], line2[64];
} Sign;

#define LEVEL_MAX_SECTIONS 28
#define LEVEL_MAX_SIGNS 40

typedef struct {
    LevelKind kind;
    const Library *lib;
    int console;          /* -1 for the hub */
    char *folder;         /* caves: the subfolder */
    char head_id[32];     /* which head the character wears */
    Theme theme;
    char title[96];

    Spot *spots;
    int spot_count, spot_cap;
    Sign signs[LEVEL_MAX_SIGNS];
    int sign_count;
    Section sections[LEVEL_MAX_SECTIONS];
    int section_count;
    Platform *plats; /* recent-game ledges and pipe tops */
    int plat_count, plat_cap;
    Stop *stops;
    int stop_count;

    int width, start_x;
    Player player;
    int focus; /* spot in front of the player, or -1 */
    bool search_touched; /* jumped into the magnifier: not again until landing */
    bool to_hub;         /* going down the hub pipe */

    /* Going into something (a door, a cartridge, the hub tube) plays a short
     * animation first. */
    float exit_t;      /* 0..1 while it plays, otherwise -1 */
    int exit_spot;
    ActionKind exit_act;
    float exit_x0, exit_y0;
} Level;

typedef struct { ActionKind kind; int spot; } Action;

void level_build_hub(Level *lv, const Library *lib);
void level_build_world(Level *lv, const Library *lib, int console, const char *folder);
void level_free(Level *lv);

Action level_update(Level *lv, const Input *in, float dt);
void level_draw(Level *lv);

/* Index of the spot for this game, or -1. */
int level_find_game(const Level *lv, int console, int game);
/* Stand in front of a spot (coming back out of a door). */
void level_stand_at(Level *lv, int spot);
/* Index of the door leading to this console (hub) or folder (world), or -1. */
int level_find_door(const Level *lv, int console, const char *folder);

#endif
