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
    library_free(&lib);
    return 0;
}
