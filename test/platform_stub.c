/* A stand-in for platform_sdl.c, for the tests: no window, no SDL.
 *
 * Drawing does nothing but count, text has the same size the real one has,
 * pictures never load (so the no-box-art paths run) and the clock is
 * whatever the test says it is. */
#include <stdlib.h>
#include <string.h>

#include "../src/font.h"
#include "../src/platform.h"
#include "platform_stub.h"

double stub_now;
long stub_rects, stub_texts;

static const int FONT_SCALE[FONT_COUNT] = {2, 2, 4};
static const int FONT_OUTLINE[FONT_COUNT] = {2, 2, 2};

struct Text { int w, h; };

bool platform_init(const char *title) { (void)title; return true; }
void platform_quit(void) {}
void platform_run(bool (*frame)(float dt)) { (void)frame; }
void platform_poll_input(Input *in) { memset(in, 0, sizeof *in); }
void platform_text_mode(bool on) { (void)on; }

void draw_rect(int x, int y, int w, int h, Color c) { (void)x; (void)y; (void)w; (void)h; (void)c; stub_rects++; }
void draw_turn_begin(int cx, int cy) { (void)cx; (void)cy; }
void draw_turn_end(void) {}
void draw_lift(int dy) { (void)dy; }
void draw_frame(int x, int y, int w, int h, int t, Color c) { (void)t; draw_rect(x, y, w, h, c); }
void draw_clip_bottom(int y) { (void)y; }
void draw_clip_rect(int x, int y, int w, int h) { (void)x; (void)y; (void)w; (void)h; }
void draw_clip_off(void) {}
void draw_blend_begin(void) {}
void draw_blend_layer(int alpha) { (void)alpha; }
void draw_blend_end(void) {}

Image *image_load(const char *path) { (void)path; return NULL; }
Image *image_load_fit(const char *path, int max_w, int max_h) { (void)path; (void)max_w; (void)max_h; return NULL; }
void image_free(Image *img) { (void)img; }
/* Jobs take two frames' worth of asking, so the waiting paths run too. */
struct ImageJob { int asked; };
int stub_jobs;
ImageJob *image_job_start(const char *path, int max_w, int max_h, bool urgent)
{
    (void)path; (void)max_w; (void)max_h;
    if (stub_jobs >= 2 && !urgent) return NULL;
    stub_jobs++;
    return calloc(1, sizeof(ImageJob));
}
bool image_job_done(ImageJob *j, Image **img)
{
    if (++j->asked < 2) return false;
    free(j);
    stub_jobs--;
    *img = NULL;
    return true;
}
void image_job_cancel(ImageJob *j) { if (j) { free(j); stub_jobs--; } }
int image_w(const Image *img) { (void)img; return 0; }
int image_h(const Image *img) { (void)img; return 0; }
void draw_image(const Image *img, int x, int y) { (void)img; (void)x; (void)y; }

void text_outline(bool on) { (void)on; }
Text *text_render(const char *s, FontSize size, Color c)
{
    (void)c;
    if (!s || !*s) return NULL;
    Text *t = malloc(sizeof *t);
    int k = FONT_SCALE[size], o = FONT_OUTLINE[size];
    t->w = font_width(s) * k + 2 * o;
    t->h = FONT_ROWS * k + 2 * o;
    stub_texts++;
    return t;
}
void text_free(Text *t) { free(t); }
int text_measure(const char *s, FontSize size) { return font_width(s) * FONT_SCALE[size] + 2 * FONT_OUTLINE[size]; }
int text_w(const Text *t) { return t ? t->w : 0; }
int text_h(const Text *t) { return t ? t->h : 0; }
void draw_text(const Text *t, int x, int y) { (void)t; (void)x; (void)y; }
void draw_text_now(const char *s, FontSize size, Color c, int x, int y)
{
    Text *t = text_render(s, size, c);
    draw_text(t, x, y);
    text_free(t);
}

void audio_lock(void) {}
void audio_unlock(void) {}
void platform_present(void) {}
double platform_time(void) { return stub_now; }
