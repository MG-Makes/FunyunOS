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
    int cur;       /* text cursor: where the next letter goes */
    int row, col;  /* on the on-screen keyboard: row 0-4, column 0-9 */
    int layer;     /* 0 lower case, 1 upper case, 2 symbols */
    int shift;     /* 0 off, 1 next letter only, 2 caps lock */
    double shift_at; /* when Shift was last pressed, for a double tap */
    bool in_results; /* Up from the top row moved into the results */
    int selected;  /* highlighted result */
    SearchHit hits[SEARCH_MAX_RESULTS];
    int hit_count;
    int total;     /* matches found, before cutting to SEARCH_MAX_RESULTS */
    bool naming;   /* typing your name: no games, a short limit, OK saves */
    bool first;    /* asked by itself, the first time FunyunOS opens: B skips it */
    char bonk;     /* the key that didn't fit in your name: it flashes red */
    double bonk_at;
    bool typed;    /* a real keyboard was used: Up/Down then pick results */
    int prefer_console; /* the console you're in ranks first on ties, or -1 */
} Search;

typedef enum { SEARCH_STAY, SEARCH_CANCEL, SEARCH_GO } SearchOutcome;

void search_open(Search *s, const Library *lib, int prefer_console);
/* The same keyboard for your name, starting with the current one. SEARCH_GO
 * then means: save s->query. */
void search_open_name(Search *s, const char *current);
void search_close(Search *s);

/* On SEARCH_GO, *console and *game say which game was picked. */
SearchOutcome search_update(Search *s, const Input *in, int *console, int *game);
void search_draw(Search *s);

/* For tests: sets the query as if typed. */
void search_set_query(Search *s, const char *q);

#endif
