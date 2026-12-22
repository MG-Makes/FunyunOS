/* Thin layer between the game and SDL 1.2.
 *
 * Everything that differs between the browser build (Emscripten) and the
 * Miyoo build lives behind these functions, so the rest of the code is the
 * same on both. */
#ifndef FUNYUN_PLATFORM_H
#define FUNYUN_PLATFORM_H

#include <stdbool.h>
#include <stdint.h>

#define SCREEN_W 640
#define SCREEN_H 480

/* Miyoo buttons. On the device each one arrives as a keyboard key
 * (see Onion's src/common/system/keymap_sw.h). */
typedef enum {
    BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT,
    BTN_A, BTN_B, BTN_X, BTN_Y,
    BTN_L1, BTN_R1, BTN_L2, BTN_R2,
    BTN_SELECT, BTN_START, BTN_MENU,
    BTN_COUNT
} Button;

typedef struct {
    bool held[BTN_COUNT];
    bool pressed[BTN_COUNT];  /* went down this frame */
    bool released[BTN_COUNT]; /* went up this frame */
    bool quit;
    /* Letters typed on a real keyboard while text mode is on (browser only).
     * '\b' means backspace. */
    char text[32];
    int text_len;
} Input;

typedef uint32_t Color; /* 0xRRGGBB */

typedef struct Image Image; /* a loaded picture, owned by the platform */
typedef struct Text Text;   /* a rendered line of text */

bool platform_init(const char *title);
void platform_quit(void);

/* Calls frame(dt) about 60 times a second until it returns false.
 * dt is the time since the last frame, in seconds. */
void platform_run(bool (*frame)(float dt));

void platform_poll_input(Input *in);

/* While on, letter and number keys on a real keyboard type text instead of
 * acting as buttons. Only the browser build has a keyboard; on the device
 * this does nothing. */
void platform_text_mode(bool on);

void draw_rect(int x, int y, int w, int h, Color c);
void draw_frame(int x, int y, int w, int h, int thickness, Color c);
/* Between begin and end, rectangles are turned a quarter to the left about
 * (cx, cy): for things lying on their side. */
/* Everything drawn until draw_lift(0) is moved dy pixels down: the camera
 * looking up. Keep dy even. */
void draw_lift(int dy);
void draw_turn_begin(int cx, int cy);
void draw_turn_end(void);
/* Nothing is drawn at or below screen row y until draw_clip_off. */
void draw_clip_bottom(int y);
/* Only what's inside this rectangle is drawn, until draw_clip_off. */
void draw_clip_rect(int x, int y, int w, int h);
void draw_clip_off(void);

/* See-through drawing. Between begin and end, draw_rect blends with what's
 * already on screen at the given opacity (0..255) instead of covering it.
 * Each draw_blend_layer starts a new shape: pixels it covers twice are only
 * blended once, so overlapping parts of one shape don't get darker. Draw
 * nothing else between begin and end. */
void draw_blend_begin(void);
void draw_blend_layer(int alpha);
void draw_blend_end(void);

/* NULL if the file is missing or can't be read. */
Image *image_load(const char *path);
/* Loads and shrinks the picture to fit inside max_w x max_h, keeping its shape.
 * Small pictures are left as they are. */
Image *image_load_fit(const char *path, int max_w, int max_h);
void image_free(Image *img);

/* The same as image_load_fit, without making the game wait for it. Returns
 * NULL when enough are waiting already: ask again next frame. An urgent one
 * is always taken, and goes first. */
typedef struct ImageJob ImageJob;
ImageJob *image_job_start(const char *path, int max_w, int max_h, bool urgent);
/* False while it's still loading. Once true, the job is gone and *img is the
 * picture, or NULL if there is none. */
bool image_job_done(ImageJob *j, Image **img);
void image_job_cancel(ImageJob *j);
int image_w(const Image *img);
int image_h(const Image *img);
void draw_image(const Image *img, int x, int y);

typedef enum { FONT_SMALL, FONT_MEDIUM, FONT_LARGE, FONT_COUNT } FontSize;

Text *text_render(const char *s, FontSize size, Color c);
/* Off: light text gets no dark outline (the computer's screens). */
void text_outline(bool on);
void text_free(Text *t);
/* How wide text_render would make it. */
int text_measure(const char *s, FontSize size);
int text_w(const Text *t);
int text_h(const Text *t);
void draw_text(const Text *t, int x, int y);

/* Renders, draws and frees in one go. For text that changes often. */
void draw_text_now(const char *s, FontSize size, Color c, int x, int y);

/* Sound: the platform opens the audio device and calls sound_mix from its
 * audio thread. audio_lock/unlock keep the game and that thread apart.
 * If there is no audio device, nothing plays and nothing breaks. */
void audio_lock(void);
void audio_unlock(void);

void platform_present(void);
double platform_time(void); /* seconds since start */

#endif
