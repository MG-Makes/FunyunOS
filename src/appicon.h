/* The picture Onion shows for FunyunOS in its Apps list: the character's
 * face and cap, in the player's colours. */
#ifndef FUNYUN_APPICON_H
#define FUNYUN_APPICON_H

#include <stdbool.h>

/* Make the PNG at `path` match the colours set with character_set_look.
 * Writes only if the file is different. True if it matches afterwards. */
bool appicon_update(const char *path);

#endif
