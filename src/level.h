/* A level: a strip of ground with things along it that the player can use.
 *
 * The hub:           a die block for a random game, the welcome sign with
 *                    stats, the search magnifier, a tunnel to the
 *                    favorites room, recent games on floating islands,
 *                    and a door into each console's world.
 * The favorites room: every favorite game in a row.
 * A console's world: a lobby (pipe back to the hub, die block, the
 *                    console's sign, search, a pipe per letter section, a
 *                    door per subfolder), then the letter sections of games.
 * A cave:            the same as a world, for the games in one subfolder. */
#ifndef FUNYUN_LEVEL_H
#define FUNYUN_LEVEL_H

#include <stdbool.h>

#include "character.h"
#include "library.h"
#include "platform.h"
#include "player.h"

typedef enum { LEVEL_HUB, LEVEL_WORLD, LEVEL_CAVE, LEVEL_FAVORITES } LevelKind;
typedef enum { SPOT_GAME, SPOT_PIPE, SPOT_DOOR, SPOT_SEARCH, SPOT_NAME, SPOT_HUB, SPOT_DIE, SPOT_UP } SpotKind;
typedef enum { ACT_NONE, ACT_PLAY, ACT_FAVORITE, ACT_DOOR, ACT_SEARCH, ACT_NAME, ACT_BACK, ACT_HUB, ACT_RANDOM,
               ACT_PLAYER /* a button on the cassette player; spot is which one */ } ActionKind;

typedef struct {
    SpotKind kind;
    int x, y;          /* y: the floor it stands on (the ground or a platform) */
    int console, game; /* SPOT_GAME: which game. SPOT_DOOR in the hub: which console */
    int dest_x;        /* SPOT_PIPE: where it leads */
    char *folder;      /* SPOT_DOOR in a world: the subfolder it leads to */
    char label[64];    /* pipes and doors */
    int count;         /* doors: how many games are behind them */
    bool is_return;    /* a section's pipe back to the lobby */
    Color color;       /* SPOT_PIPE: cable colour, the same at both ends */
    Image *art;
    ImageJob *art_job; /* while it's loading */
    bool art_missing;
    Text *title, *title2; /* the game's name, on up to two lines */
} Spot;

typedef struct { int x; char label[8]; } Section;

/* One number on a sign, next to its icon. extra: a smaller note after it. */
typedef struct {
    int icon; /* IconId from style.h */
    char text[24], extra[16];
} Stat;

typedef struct {
    int x, w;
    int base;           /* the floor its posts stand on */
    bool small;         /* a small name board ("Recent") rather than a big sign */
    char title[64];
    char console_id[32]; /* big signs in a world: the console stands on top */
    Stat stats[4];
    int stat_count;
    char most[96];      /* the most played game's name, or "" */
} Sign;

#define LEVEL_MAX_SECTIONS 28
#define LEVEL_MAX_SIGNS 40

typedef struct {
    LevelKind kind;
    const Library *lib;
    int console;          /* -1 for the hub */
    char *folder;         /* caves: the subfolder */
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
    int edge; /* where the hub's desk ends; 0 in other levels */
    Player player;
    int focus; /* spot in front of the player, or -1 */
    bool search_touched; /* jumped into the magnifier: not again until landing */
    bool jumped;         /* in the air because of a jump, not a fall */
    bool to_hub;         /* going down the hub pipe */
    float die_t;         /* 0..1 while the die rolls, otherwise -1 */
    int die_spot;
    bool asking;         /* the die has rolled: asking whether to go to a random game */
    float ask_t;         /* seconds the question has been showing */
    int rand_console, rand_game; /* the die's pick, asked about */

    /* Going into something (a door, a cartridge, the hub tube) plays a short
     * animation first. */
    float exit_t;      /* 0..1 while it plays, otherwise -1 */
    float still_t;     /* seconds the player has stood still, for the button bar */

    /* Stopped at a game or a door: a big panel over the top half of the
     * screen with a picture and details. Stepping off closes it. */
    int card_spot;     /* the spot it shows, or -1 */
    float card_t;      /* 0..1 while it opens */
    Image *card_art;
    ImageJob *card_job; /* while card_art is loading; the panel finishes opening after it */
    Text *card_lines[8];
    int card_icons[8];   /* IconId beside each info line (4..7) */
    int card_pic;        /* what the picture shows when there's no box art */
    char card_pic_id[32];/* console id for that picture */
    const char *card_verb; /* "Play" or "Go in" */
    int exit_spot;
    ActionKind exit_act;
    float exit_x0, exit_y0;
} Level;

typedef struct { ActionKind kind; int spot; } Action;

void level_build_hub(Level *lv, const Library *lib);
void level_build_world(Level *lv, const Library *lib, int console, const char *folder);
/* A favorites room: every favorite (console -1, behind the chest in the
 * hub), or one console's (behind the chest in its world). */
void level_build_favorites(Level *lv, const Library *lib, int console);
void level_free(Level *lv);
/* After favorites changed: the chest's count and the open panel. */
void level_favorites_changed(Level *lv);

Action level_update(Level *lv, const Input *in, float dt);
void level_draw(Level *lv);

/* Index of the spot for this game, or -1. */
int level_find_game(const Level *lv, int console, int game);
/* Stand in front of a spot (coming back out of a door). */
void level_stand_at(Level *lv, int spot);
/* Index of the door leading to this console (hub) or folder (world), or -1. */
int level_find_door(const Level *lv, int console, const char *folder);

#endif
