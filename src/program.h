/* Starts one of Onion's programs beside the game (not in the browser). */
#ifndef FUNYUN_PROGRAM_H
#define FUNYUN_PROGRAM_H

#include <sys/types.h>

/* No shell. Its words go to the files out and err. It gets its own process
 * group, so kill(-pid) also stops what it started. 0 if it couldn't start. */
pid_t program_start(const char *path, char *const args[], const char *out, const char *err);

#endif
