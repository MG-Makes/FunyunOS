/* Hands a game to Onion to run. */
#ifndef FUNYUN_LAUNCH_H
#define FUNYUN_LAUNCH_H

#include <stddef.h>

#include "library.h"

/* The line Onion runs, in the same form AdvanceMENU's advexec.sh writes:
 * LD_PRELOAD=/mnt/SDCARD/miyoo/app/../lib/libpadsp.so "<launch.sh>" "<rom>" */
void launch_command(const Console *c, const Game *g, char *out, size_t size);

/* The line added to the top of Roms/recentlist.json, as random.sh writes it. */
void launch_recent_entry(const Console *c, const Game *g, char *out, size_t size);

/* On the device: writes the command and the recents entry, so Onion starts
 * the game once FunyunOS exits. Returns 0 on success. In the browser it
 * writes nothing and returns 0. */
int launch_game(const Console *c, const Game *g);

#endif
