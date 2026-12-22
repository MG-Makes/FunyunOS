/* Console icons drawn pixel by pixel, made by design/theme/refresh.py. A
 * console without one falls back to the simple shape in character.c. */
#ifndef FUNYUN_ICONS_H
#define FUNYUN_ICONS_H

#include "platform.h"

typedef struct { unsigned char x, y, n; Color c; } IconRun;
typedef struct { const char *id; unsigned char w, h; unsigned short first, count; } IconArt;
extern const IconRun icon_runs[];
extern const IconArt icon_art[]; /* ends with a NULL id */

#endif
