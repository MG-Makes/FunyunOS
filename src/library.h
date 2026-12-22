/* Reads the game library from an Onion SD card: which consoles are set up
 * (Emu/<SYS>/config.json) and which games each one has (Roms/<SYS>/...). */
#ifndef FUNYUN_LIBRARY_H
#define FUNYUN_LIBRARY_H

/* Where the SD card is mounted. The browser build loads the fake card
 * at the same path, so the code is the same on both. */
#define SDCARD "/mnt/SDCARD"

typedef struct {
    char *name;   /* shown to the player, e.g. "Crimson Knight II" */
    char *path;   /* full ROM path */
    char *img;    /* full box-art path (the file may not exist) */
    char *folder; /* subfolder inside the console's ROM folder, or NULL */
    char sort_key; /* first letter, upper case, or '#' for anything else */
    int play_time; /* seconds, from Onion's play activity database */
    int sessions;  /* how many times it was played */
    long last_played; /* when it was last started (Unix time), 0 if never */
    int rank;      /* 1 = most played game of its console, 0 if not played */
    int favorite;  /* in Onion's favorites list */
} Game;

typedef struct {
    char id[32];     /* folder name under Emu/ and Roms/, e.g. "GBA" */
    char label[64];  /* from config.json, e.g. "GBA"; short, used on doors */
    char name[64];   /* full name for signs: Onion's short labels spelled out ("ColecoVis" -> "ColecoVision") */
    char *launch;    /* full path to launch.sh */
    char *rompath;
    char *imgpath;
    char *extlist;   /* "gba|zip|7z" */
    Game *games;     /* sorted by name */
    int count;
    int played;      /* games with any play time */
    long play_time;  /* seconds, all games added up */
    int most_played; /* index into games, or -1 */
} Console;

/* A game from Onion's recents or favorites list (Roms/recentlist.json,
 * Roms/favourite.json). */
typedef struct {
    char *label;
    char *rompath;
    char *imgpath; /* may be NULL */
    char *launch;
    int console;   /* index into consoles, or -1 if the console wasn't found */
    int game;      /* index into that console's games, or -1 */
} Recent;

#define MAX_RECENTS 5
#define MAX_FAVORITES 200

typedef struct {
    Console *consoles;
    int count;
    Recent recents[MAX_RECENTS];
    int recent_count;
    Recent favorites[MAX_FAVORITES];
    int favorite_count;
    int games;          /* all consoles */
    int played;
    long play_time;     /* seconds */
    int most_console, most_game; /* the most played game, or -1 */
    int has_play_data;  /* Onion's play activity database was found */
} Library;

/* Reads everything under root (normally SDCARD). Consoles with no games
 * are left out, as in Onion's menu. */
void library_load(Library *lib, const char *root);
/* Makes the game a favorite, or stops it being one, in Onion's list.
 * 1: now a favorite, 0: not one, -1: couldn't save. */
int library_toggle_favorite(Library *lib, const char *root, int console, int game);

/* Puts the consoles in this order: their folder names with a / between, as in
 * "GBA/GB/MD". Any it doesn't name come after those, A to Z; "" is A to Z. */
void library_order(Library *lib, const char *order);

void library_free(Library *lib);

/* Puts a game at the front of the in-memory recents list (after launching it). */
void library_add_recent(Library *lib, int console, int game);

/* Index of the console with this folder name, or -1. */
int library_find_console(const Library *lib, const char *id);

#endif
