/* The Miyoo's painter: puts a frame's rectangles and pictures into memory,
 * using both processor cores.
 *
 * While a frame is being drawn, everything is only written down in a list.
 * paint_finish then paints the list one strip of the screen at a time, top
 * to bottom. A strip is small enough to stay in the processor's fast memory
 * even where things overlap, and two threads can each take strips.
 *
 * Everything passed in must already be cut to the screen, and a picture must
 * stay in memory until paint_finish. The browser build doesn't use this. */
#ifndef FUNYUN_PAINT_H
#define FUNYUN_PAINT_H

#include <stdbool.h>
#include <stdint.h>

/* Which parts of a picture are solid, clear and see-through, so that solid
 * parts can be copied whole and clear ones skipped. */
typedef struct PaintRuns PaintRuns;

/* pixels: SCREEN_W x SCREEN_H of 0x00RRGGBB, with no gaps between rows. */
bool paint_init(uint32_t *pixels);

void paint_fill(int x0, int y0, int x1, int y1, uint32_t color);

/* See-through rectangles. Each paint_layer starts a new shape: pixels it
 * covers twice are only blended once. */
void paint_layer(int alpha);
void paint_blend(int x0, int y0, int x1, int y1, uint32_t color);

/* Draws the part of a 0xAARRGGBB picture that falls in x0..x1, y0..y1, with
 * its top left corner at (ox, oy). pitch: pixels from one row to the next.
 * runs: from paint_runs_make, or NULL to look at every pixel. */
void paint_picture(const uint32_t *pixels, int pitch, bool solid, const PaintRuns *runs, int ox, int oy,
                   int x0, int y0, int x1, int y1);

/* NULL if there's no memory for it. *solid: nothing in it is see-through. */
PaintRuns *paint_runs_make(const uint32_t *pixels, int pitch, int w, int h, bool *solid);
void paint_runs_free(PaintRuns *r);

/* Paints everything since the last time. */
void paint_finish(void);

#endif
