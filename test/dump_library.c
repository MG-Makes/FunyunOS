/* Prints what FunyunOS reads from an SD card folder: consoles, games and
 * letter sections. Runs on the Mac, no SDL needed.
 *   make dump            (uses test/sdcard)
 *   make dump CARD=/Volumes/SDCARD */
#include <stdio.h>

#include "../src/library.h"

int main(int argc, char **argv)
{
    const char *root = argc > 1 ? argv[1] : "test/sdcard";
    Library lib;
    library_load(&lib, root);
    for (int i = 0; i < lib.count; i++) {
        const Console *c = &lib.consoles[i];
        printf("%s (%s): %d games\n", c->label, c->id, c->count);
        for (int g = 0; g < c->count; g++) {
            printf("  %c  %s%s%s%s\n", c->games[g].sort_key, c->games[g].name,
                   c->games[g].folder ? "  [" : "", c->games[g].folder ? c->games[g].folder : "",
                   c->games[g].folder ? "]" : "");
        }
    }
    printf("Recents:\n");
    for (int i = 0; i < lib.recent_count; i++) {
        const Recent *r = &lib.recents[i];
        printf("  %s  (console %d, game %d)\n", r->label, r->console, r->game);
    }
    int matched = 0;
    for (int i = 0; i < lib.favorite_count; i++) matched += lib.favorites[i].console >= 0;
    printf("Favorites: %d, %d found in the library\n", lib.favorite_count, matched);
    printf("Games: %d. Played: %d, %ld minutes in all. Play data: %s\n", lib.games, lib.played,
           lib.play_time / 60, lib.has_play_data ? "yes" : "no");
    if (lib.most_console >= 0)
        printf("Most played: %s\n", lib.consoles[lib.most_console].games[lib.most_game].name);
    library_free(&lib);
    return 0;
}
