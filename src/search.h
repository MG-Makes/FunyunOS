/* The search screen: type part of a name, pick a match, and the player
 * drops in right in front of that game. */
#ifndef FUNYUN_SEARCH_H
#define FUNYUN_SEARCH_H

#include <stdbool.h>

#include "library.h"
#include "platform.h"

#define SEARCH_MAX_RESULTS 5

typedef struct {
    int console, game;
    int score;
    Image *thumb;
} SearchHit;

typedef struct {
    const Library *lib;
    char query[32];
    int len;
    int row, col;  /* cursor on the on-screen keyboard: row, and key in that row */
    int selected;  /* highlighted result */
    SearchHit hits[SEARCH_MAX_RESULTS];
    int hit_count;
    int total;     /* matches found, before cutting to SEARCH_MAX_RESULTS */
    bool typed;    /* a real keyboard was used: Up/Down then pick results */
    int prefer_console; /* the console you're in ranks first on ties, or -1 */
} Search;

typedef enum { SEARCH_STAY, SEARCH_CANCEL, SEARCH_GO } SearchOutcome;

void search_open(Search *s, const Library *lib, int prefer_console);
void search_close(Search *s);

/* On SEARCH_GO, *console and *game say which game was picked. */
SearchOutcome search_update(Search *s, const Input *in, int *console, int *game);
void search_draw(Search *s);

/* For tests: sets the query as if typed. */
void search_set_query(Search *s, const char *q);

#endif
