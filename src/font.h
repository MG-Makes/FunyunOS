/* FunyunOS's own pixel font. No font file needed on the device. */
#ifndef FUNYUN_FONT_H
#define FUNYUN_FONT_H

#include <stdbool.h>

#define FONT_ROWS 9     /* 7 above the baseline, 2 below */

typedef struct {
    unsigned char w;               /* width in font pixels */
    unsigned char rows[FONT_ROWS]; /* bit n = column n */
} Glyph;

const Glyph *font_glyph(unsigned char c);
/* Reads one character from UTF-8 text; returns where the next one starts. */
const char *font_next(const char *s, unsigned char *out);
/* Width of a line in font pixels (multiply by the scale). */
int font_width(const char *s);

#endif
