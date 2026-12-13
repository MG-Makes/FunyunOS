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
} Game;

typedef struct {
    char id[32];     /* folder name under Emu/ and Roms/, e.g. "GBA" */
    char label[64];  /* from config.json, e.g. "GBA" */
    char *launch;    /* full path to launch.sh */
    char *rompath;
    char *imgpath;
    char *extlist;   /* "gba|zip|7z" */
    Game *games;     /* sorted by name */
    int count;
} Console;

/* A game from Onion's recents list (Roms/recentlist.json). */
typedef struct {
    char *label;
    char *rompath;
    char *imgpath; /* may be NULL */
    char *launch;
    int console;   /* index into consoles, or -1 if the console wasn't found */
    int game;      /* index into that console's games, or -1 */
} Recent;

#define MAX_RECENTS 12

typedef struct {
    Console *consoles;
    int count;
    Recent recents[MAX_RECENTS];
    int recent_count;
} Library;

/* Reads everything under root (normally SDCARD). Consoles with no games
 * are left out, as in Onion's menu. */
void library_load(Library *lib, const char *root);
void library_free(Library *lib);

/* Puts a game at the front of the in-memory recents list (after launching it). */
void library_add_recent(Library *lib, int console, int game);

/* Index of the console with this folder name, or -1. */
int library_find_console(const Library *lib, const char *id);

#endif
