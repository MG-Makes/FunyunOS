/* SDL 1.2 implementation of platform.h, for the browser and the Miyoo. */
#include "platform.h"
#include "sound.h"

#include <SDL/SDL.h>
#include <SDL/SDL_image.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "font.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#else
#include <pthread.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>

#include "paint.h"
#endif

/* Pixel font sizes: how big each font pixel is on screen, and how thick
 * the dark outline around light text is. */
/* Every size is a whole number of 2x2 blocks, so text sits on the same grid
 * as everything else. */
static const int FONT_SCALE[FONT_COUNT] = {2, 2, 4};
static const int FONT_OUTLINE[FONT_COUNT] = {2, 2, 2};
#define TEXT_OUTLINE 0x1E1620

struct Image {
    SDL_Surface *s;
#ifndef __EMSCRIPTEN__
    bool solid;      /* nothing in it is see-through */
    PaintRuns *runs; /* otherwise: which parts are */
#endif
};
struct Text {
    SDL_Surface *s;
    int users; /* text_render calls not yet freed, and the shelf below */
};

static SDL_Surface *screen; /* everything draws here */
#ifndef __EMSCRIPTEN__
/* On the Miyoo, screen is in normal memory, where drawing is fast. Each
 * frame it is copied to hw, and hw to the real screen, as Onion's apps do:
 * copies between graphics-memory surfaces go through the Miyoo's graphics
 * chip, which turns them 180 degrees to match how the panel is mounted.
 * Text and pictures stay in normal memory too; the chip turned them upside
 * down and drew see-through pixels black. */
static SDL_Surface *hw;
static SDL_Surface *video;

/* Where a frame's time goes, for the log: ms spent since it was last written. */
static Uint32 paint_ms, show_ms;
#endif
static Uint32 start_ticks;

/* ---- sound ---------------------------------------------------------------- */

static bool audio_on;

static void audio_callback(void *user, Uint8 *stream, int len)
{
    (void)user;
    sound_mix((int16_t *)stream, len / 2, 22050);
}

static void open_audio(void)
{
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return;
    SDL_AudioSpec want;
    memset(&want, 0, sizeof want);
    want.freq = 22050;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 512;
    want.callback = audio_callback;
    if (SDL_OpenAudio(&want, NULL) != 0) return;
    audio_on = true;
    SDL_PauseAudio(0);
}

void audio_lock(void) { if (audio_on) SDL_LockAudio(); }
void audio_unlock(void) { if (audio_on) SDL_UnlockAudio(); }

bool platform_init(const char *title)
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return false;
    open_audio();
#ifdef __EMSCRIPTEN__
    screen = SDL_SetVideoMode(SCREEN_W, SCREEN_H, 32, SDL_SWSURFACE);
#else
    video = SDL_SetVideoMode(SCREEN_W, SCREEN_H, 32, SDL_HWSURFACE);
    if (!video) return false;
    hw = SDL_CreateRGBSurface(SDL_HWSURFACE, SCREEN_W, SCREEN_H, 32, 0, 0, 0, 0);
    screen = SDL_CreateRGBSurface(SDL_SWSURFACE, SCREEN_W, SCREEN_H, 32, 0x00FF0000, 0x0000FF00, 0x000000FF, 0);
    if (!hw || !screen || screen->pitch != SCREEN_W * 4 || !paint_init(screen->pixels)) return false;
    SDL_ShowCursor(SDL_DISABLE);
    IMG_Init(IMG_INIT_PNG); /* here, so two threads never do it at once */
#endif
    if (!screen) return false;
    SDL_WM_SetCaption(title, title);
    start_ticks = SDL_GetTicks();
    return true;
}

#ifndef __EMSCRIPTEN__
static void wait_for_loader(void);
#endif

void platform_quit(void)
{
#ifndef __EMSCRIPTEN__
    wait_for_loader();
#endif
    SDL_Quit();
}

/* ---- main loop ---------------------------------------------------------- */

static bool (*frame_fn)(float);
static double last_time;

static float next_dt(void)
{
    double now = platform_time();
    float dt = (float)(now - last_time);
    last_time = now;
    if (dt > 0.05f) dt = 0.05f; /* after a pause, don't jump far */
    if (dt < 0.0f) dt = 0.0f;
    return dt;
}

#ifdef __EMSCRIPTEN__
static void web_frame(void)
{
    if (!frame_fn(next_dt())) emscripten_cancel_main_loop();
}
#endif

void platform_run(bool (*frame)(float dt))
{
    frame_fn = frame;
    last_time = platform_time();
#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(web_frame, 0, 1); /* 0 = browser's own frame rate */
#else
    const Uint32 frame_ms = 1000 / 60;
    Uint32 busy = 0, slowest = 0, frames = 0, late = 0;
    for (;;) {
        Uint32 begin = SDL_GetTicks();
        if (!frame_fn(next_dt())) break;
        Uint32 spent = SDL_GetTicks() - begin;
        /* every 5 s, to the log: how long a frame takes (16 ms is 60 a second) */
        busy += spent;
        if (spent > slowest) slowest = spent;
        if (spent > frame_ms + 1) late++;
        if (++frames == 300) {
            printf("frames: %.1f ms on average (painting %.1f, showing %.1f), slowest %u ms, %u of 300 late\n",
                   busy / 300.0, paint_ms / 300.0, show_ms / 300.0, slowest, late);
            fflush(stdout);
            busy = slowest = frames = late = paint_ms = show_ms = 0;
        }
        if (spent < frame_ms) SDL_Delay(frame_ms - spent);
    }
#endif
}

/* ---- input -------------------------------------------------------------- */

/* The device's keys first, then extra keys for playing on a Mac keyboard. */
static int button_for_key(SDLKey k)
{
#ifdef __EMSCRIPTEN__
    /* the letters for the four face buttons, and Select, in the browser */
    switch (k) {
    case SDLK_x: return BTN_A;
    case SDLK_z: return BTN_B;
    case SDLK_s: return BTN_X;
    case SDLK_a: return BTN_Y;
    case SDLK_d: return BTN_SELECT;
    default: break;
    }
#endif
    switch (k) {
    case SDLK_UP: return BTN_UP;
    case SDLK_DOWN: return BTN_DOWN;
    case SDLK_LEFT: return BTN_LEFT;
    case SDLK_RIGHT: return BTN_RIGHT;
    case SDLK_SPACE: return BTN_A;
    case SDLK_LCTRL: return BTN_B;
    case SDLK_LSHIFT: return BTN_X;
    case SDLK_LALT: return BTN_Y;
    case SDLK_e: case SDLK_q: return BTN_L1;
    case SDLK_t: case SDLK_w: return BTN_R1;
    case SDLK_TAB: case SDLK_1: return BTN_L2;
    case SDLK_BACKSPACE: case SDLK_2: return BTN_R2;
    case SDLK_RCTRL: return BTN_SELECT;
    case SDLK_RETURN: return BTN_START;
    case SDLK_ESCAPE: return BTN_MENU;
    /* Keys the web page's on-screen buttons send: none of them type text,
     * so they work the same on the search screen. */
    case SDLK_INSERT: return BTN_A;
    case SDLK_DELETE: return BTN_B;
    case SDLK_HOME: return BTN_X;
    case SDLK_END: return BTN_Y;
    case SDLK_PAGEUP: return BTN_L1;
    case SDLK_PAGEDOWN: return BTN_R1;
    case SDLK_F1: return BTN_L2;
    case SDLK_F2: return BTN_R2;
    case SDLK_F3: return BTN_SELECT;
    default: return -1;
    }
}

static bool text_mode;

void platform_text_mode(bool on) { text_mode = on; }

/* In text mode (browser only): the character a key types, or 0. */
static char text_for_key(SDLKey k)
{
#ifdef __EMSCRIPTEN__
    if (!text_mode) return 0;
    if (k >= SDLK_a && k <= SDLK_z) return (char)('a' + (k - SDLK_a));
    if (k >= SDLK_0 && k <= SDLK_9) return (char)('0' + (k - SDLK_0));
    if (k == SDLK_SPACE) return ' ';
    if (k == SDLK_MINUS) return '-';
    if (k == SDLK_BACKSPACE) return '\b';
#else
    (void)k;
#endif
    return 0;
}

void platform_poll_input(Input *in)
{
    memset(in->pressed, 0, sizeof in->pressed);
    memset(in->released, 0, sizeof in->released);
    in->text_len = 0;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) {
            in->quit = true;
        } else if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
            char ch = text_for_key(e.key.keysym.sym);
            if (ch) {
                if (e.type == SDL_KEYDOWN && in->text_len < (int)sizeof in->text - 1) {
                    in->text[in->text_len++] = ch;
                }
                continue;
            }
            int b = button_for_key(e.key.keysym.sym);
            if (b < 0) continue;
            bool down = e.type == SDL_KEYDOWN;
            if (down && !in->held[b]) in->pressed[b] = true;
            if (!down && in->held[b]) in->released[b] = true;
            in->held[b] = down;
        }
    }
}

/* ---- drawing ------------------------------------------------------------ */

#ifdef __EMSCRIPTEN__
static Uint32 map(Color c)
{
    return SDL_MapRGB(screen->format, (c >> 16) & 0xff, (c >> 8) & 0xff, c & 0xff);
}
#endif

/* ---- see-through drawing ---- */

static bool blending;
#ifdef __EMSCRIPTEN__
static int blend_alpha = 255;
static Uint8 *stencil; /* which layer last touched each pixel */
static Uint8 stamp;

void draw_blend_begin(void)
{
    if (!stencil) stencil = calloc((size_t)SCREEN_W * SCREEN_H, 1);
    if (!stencil || SDL_LockSurface(screen) != 0) return;
    blending = true;
}

void draw_blend_layer(int alpha)
{
    blend_alpha = alpha < 0 ? 0 : alpha > 255 ? 255 : alpha;
    if (++stamp == 0) {
        memset(stencil, 0, (size_t)SCREEN_W * SCREEN_H);
        stamp = 1;
    }
}

void draw_blend_end(void)
{
    if (!blending) return;
    blending = false;
    SDL_UnlockSurface(screen);
}
#else
void draw_blend_begin(void) { blending = true; }
void draw_blend_layer(int alpha) { paint_layer(alpha); }
void draw_blend_end(void) { blending = false; }
#endif

/* Nothing is drawn outside this: the whole screen unless a clip is set. */
static int clip_x0, clip_y0, clip_x = SCREEN_W, clip_y = SCREEN_H;

static int lift; /* how far the world is moved down, see draw_lift */

void draw_clip_rect(int x, int y, int w, int h)
{
    y += lift;
    clip_x0 = x < 0 ? 0 : x;
    clip_y0 = y < 0 ? 0 : y;
    clip_x = x + w > SCREEN_W ? SCREEN_W : x + w;
    clip_y = y + h > SCREEN_H ? SCREEN_H : y + h;
    if (clip_x < clip_x0) clip_x = clip_x0;
    if (clip_y < clip_y0) clip_y = clip_y0;
    SDL_Rect r = {(Sint16)clip_x0, (Sint16)clip_y0, (Uint16)(clip_x - clip_x0), (Uint16)(clip_y - clip_y0)};
    SDL_SetClipRect(screen, &r);
}

void draw_clip_bottom(int y) { draw_clip_rect(0, -lift, SCREEN_W, y + lift < 0 ? 0 : y + lift); }

void draw_clip_off(void)
{
    clip_x0 = clip_y0 = 0;
    clip_x = SCREEN_W;
    clip_y = SCREEN_H;
    SDL_SetClipRect(screen, NULL);
}

#ifdef __EMSCRIPTEN__
static void blend_rect(int x, int y, int w, int h, Color c)
{
    int x1 = x + w > SCREEN_W ? SCREEN_W : x + w, y1 = y + h > clip_y ? clip_y : y + h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    int a = blend_alpha, cr = (c >> 16) & 0xff, cg = (c >> 8) & 0xff, cb = c & 0xff;
    for (int yy = y; yy < y1; yy++) {
        Uint8 *row = (Uint8 *)screen->pixels + yy * screen->pitch;
        Uint8 *st = stencil + yy * SCREEN_W;
        for (int xx = x; xx < x1; xx++) {
            if (st[xx] == stamp) continue;
            st[xx] = stamp;
            /* the browser's surface is bytes in R, G, B, A order */
            Uint8 *px = row + xx * 4;
            px[0] = (Uint8)(px[0] + ((cr - px[0]) * a >> 8));
            px[1] = (Uint8)(px[1] + ((cg - px[1]) * a >> 8));
            px[2] = (Uint8)(px[2] + ((cb - px[2]) * a >> 8));
        }
    }
}
#endif

/* The game draws a 320x240 picture doubled to fill the 640x480 screen. The
 * code still works in screen pixels, but every rectangle is widened to whole
 * 2x2 blocks, so nothing on screen is finer than one block. */
#define SNAP_DOWN(v) ((v) & ~1)
#define SNAP_UP(v) (((v) + 1) & ~1)

long rect_count, blit_count;
static bool turned;
static int turn_x, turn_y;
void draw_lift(int dy) { lift = dy; }
void draw_turn_begin(int cx, int cy) { turned = true; turn_x = cx; turn_y = cy; }
void draw_turn_end(void) { turned = false; }

void draw_rect(int x, int y, int w, int h, Color c)
{
    rect_count++;
    if (w <= 0 || h <= 0) return;
    if (turned) {
        int nx = turn_x + (y - turn_y), ny = turn_y - (x + w - turn_x), t = w;
        x = nx; y = ny; w = h; h = t;
    }
    y += lift;
    {
        int x1 = SNAP_UP(x + w), y1 = SNAP_UP(y + h);
        x = SNAP_DOWN(x); y = SNAP_DOWN(y);
        w = x1 - x; h = y1 - y;
    }
    if (x + w <= 0 || y + h <= 0 || x >= SCREEN_W || y >= SCREEN_H) return;
#ifndef __EMSCRIPTEN__
    int x0 = x < clip_x0 ? clip_x0 : x, y0 = y < clip_y0 ? clip_y0 : y;
    int x1 = x + w > clip_x ? clip_x : x + w, y1 = y + h > clip_y ? clip_y : y + h;
    if (blending) paint_blend(x0, y0, x1, y1, c & 0xFFFFFF);
    else paint_fill(x0, y0, x1, y1, c & 0xFFFFFF);
#else
    if (blending) { blend_rect(x, y, w, h, c); return; }
    SDL_Rect r = {(Sint16)x, (Sint16)y, (Uint16)w, (Uint16)h};
    /* SDL 1.2 rects use 16-bit numbers: clip big ones to the screen first. */
    if (x < 0) { r.x = 0; r.w = (Uint16)(w + x); }
    if (y < 0) { r.y = 0; r.h = (Uint16)(h + y); }
    SDL_FillRect(screen, &r, map(c));
#endif
}

void draw_frame(int x, int y, int w, int h, int t, Color c)
{
    draw_rect(x, y, w, t, c);
    draw_rect(x, y + h - t, w, t, c);
    draw_rect(x, y + t, t, h - 2 * t, c);
    draw_rect(x + w - t, y + t, t, h - 2 * t, c);
}

static void blit(SDL_Surface *s, int x, int y, const Image *img)
{
    blit_count++;
    if (!s) return;
    x = SNAP_DOWN(x); y = SNAP_DOWN(y + lift);
    if (x + s->w <= 0 || y + s->h <= 0 || x >= SCREEN_W || y >= SCREEN_H) return;
    int x0 = x < clip_x0 ? clip_x0 : x, y0 = y < clip_y0 ? clip_y0 : y;
    int x1 = x + s->w < clip_x ? x + s->w : clip_x, y1 = y + s->h < clip_y ? y + s->h : clip_y;
    if (x1 <= x0 || y1 <= y0) return;
#ifndef __EMSCRIPTEN__
    paint_picture(s->pixels, s->pitch / 4, img && img->solid, img ? img->runs : NULL, x, y, x0, y0, x1, y1);
#else
    (void)img;
    SDL_Rect src = {(Sint16)(x0 - x), (Sint16)(y0 - y), (Uint16)(x1 - x0), (Uint16)(y1 - y0)};
    SDL_Rect dst = {(Sint16)x0, (Sint16)y0, src.w, src.h};
    SDL_BlitSurface(s, &src, screen, &dst);
#endif
}

#ifndef __EMSCRIPTEN__
/* The painter reads pictures and text when the frame is finished, so ones
 * that are done with wait here until then. */
#define MAX_BIN 512
static struct { SDL_Surface *s; PaintRuns *runs; } bin[MAX_BIN];
static int bin_count;

static void finish_painting(void)
{
    paint_finish();
    while (bin_count > 0) {
        bin_count--;
        SDL_FreeSurface(bin[bin_count].s);
        paint_runs_free(bin[bin_count].runs);
    }
}

static void throw_away(SDL_Surface *s, PaintRuns *runs)
{
    if (bin_count == MAX_BIN) finish_painting();
    bin[bin_count].s = s;
    bin[bin_count++].runs = runs;
}
#endif

/* Takes over s. */
static Image *image_from(SDL_Surface *s)
{
#ifndef __EMSCRIPTEN__
    /* Convert once to the painter's format (in normal memory: see hw above).
     * One with see-through parts keeps them, as text does. */
    bool alpha = s->format->Amask != 0;
    SDL_Surface *fast = SDL_CreateRGBSurface(SDL_SWSURFACE, s->w, s->h, 32, 0x00FF0000, 0x0000FF00, 0x000000FF,
                                             alpha ? 0xFF000000 : 0);
    if (!fast) { SDL_FreeSurface(s); return NULL; }
    SDL_SetAlpha(s, 0, 255);
    SDL_BlitSurface(s, NULL, fast, NULL);
    SDL_FreeSurface(s);
    s = fast;
#endif
    Image *img = calloc(1, sizeof *img);
    if (!img) { SDL_FreeSurface(s); return NULL; }
    img->s = s;
#ifndef __EMSCRIPTEN__
    img->solid = true;
    if (alpha) img->runs = paint_runs_make(s->pixels, s->pitch / 4, s->w, s->h, &img->solid);
#endif
    return img;
}

Image *image_load(const char *path)
{
    SDL_Surface *s = IMG_Load(path);
    return s ? image_from(s) : NULL;
}

static Uint32 get_pixel(SDL_Surface *s, int x, int y)
{
    Uint8 *p = (Uint8 *)s->pixels + y * s->pitch + x * s->format->BytesPerPixel;
    switch (s->format->BytesPerPixel) {
    case 1: return *p;
    case 2: return *(Uint16 *)p;
    case 3: return SDL_BYTEORDER == SDL_BIG_ENDIAN ? (Uint32)(p[0] << 16 | p[1] << 8 | p[2])
                                                    : (Uint32)(p[0] | p[1] << 8 | p[2] << 16);
    default: return *(Uint32 *)p;
    }
}

Image *image_load_fit(const char *path, int max_w, int max_h)
{
    SDL_Surface *src = IMG_Load(path);
    if (!src) return NULL;
    if (src->w <= max_w && src->h <= max_h) return image_from(src);

    /* Keep the shape: shrink by whichever side is further over. */
    int w = max_w, h = src->h * max_w / src->w;
    if (h > max_h) { h = max_h; w = src->w * max_h / src->h; }
    if (w < 1) w = 1;
    if (h < 1) h = 1;

    /* With an alpha channel set to fully opaque: the browser build draws
     * pixels with alpha 0 as invisible. */
    SDL_Surface *dst = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, 0x00FF0000, 0x0000FF00,
                                            0x000000FF, 0xFF000000);
    if (!dst) return image_from(src);
    SDL_LockSurface(src);
    SDL_LockSurface(dst);
    /* Average the source pixels under each new pixel, so text and edges
     * in the box art stay readable. */
    for (int y = 0; y < h; y++) {
        int y0 = y * src->h / h, y1 = (y + 1) * src->h / h;
        if (y1 <= y0) y1 = y0 + 1;
        for (int x = 0; x < w; x++) {
            int x0 = x * src->w / w, x1 = (x + 1) * src->w / w;
            if (x1 <= x0) x1 = x0 + 1;
            unsigned r = 0, g = 0, b = 0, n = 0;
            for (int sy = y0; sy < y1; sy += 1 + (y1 - y0) / 4) {
                for (int sx = x0; sx < x1; sx += 1 + (x1 - x0) / 4) {
                    Uint8 pr, pg, pb;
                    SDL_GetRGB(get_pixel(src, sx, sy), src->format, &pr, &pg, &pb);
                    r += pr; g += pg; b += pb; n++;
                }
            }
            Uint32 *out = (Uint32 *)((Uint8 *)dst->pixels + y * dst->pitch) + x;
            *out = 0xFF000000u | (r / n) << 16 | (g / n) << 8 | (b / n);
        }
    }
    SDL_UnlockSurface(dst);
    SDL_UnlockSurface(src);
    SDL_FreeSurface(src);
    Image *img = calloc(1, sizeof *img);
    if (!img) { SDL_FreeSurface(dst); return NULL; }
    img->s = dst; /* already in the painter's format */
#ifndef __EMSCRIPTEN__
    img->solid = true;
#endif
    return img;
}

void image_free(Image *img)
{
    if (!img) return;
#ifndef __EMSCRIPTEN__
    throw_away(img->s, img->runs);
#else
    SDL_FreeSurface(img->s);
#endif
    free(img);
}

/* ---- loading in the background ---- */

#ifndef __EMSCRIPTEN__
/* On the Miyoo a second thread does it: one piece of box art takes longer
 * than a whole frame, and at top speed you pass 19 games a second. */
struct ImageJob {
    char *path;
    int max_w, max_h;
    Image *img;
    bool started, finished, dropped;
    ImageJob *next;
};

static pthread_mutex_t jobs_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t jobs_work = PTHREAD_COND_INITIALIZER, jobs_idle = PTHREAD_COND_INITIALIZER;
static bool loading;
static ImageJob *jobs; /* waiting, next one first */
static int jobs_waiting;

static void job_free(ImageJob *j)
{
    free(j->path);
    free(j);
}

static void *load_jobs(void *arg)
{
    (void)arg;
#ifdef __linux__
    /* let drawing and sound go first when all three want the processor */
    setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 10);
#endif
    pthread_mutex_lock(&jobs_lock);
    for (;;) {
        while (!jobs) {
            loading = false;
            pthread_cond_signal(&jobs_idle);
            pthread_cond_wait(&jobs_work, &jobs_lock);
        }
        loading = true;
        ImageJob *j = jobs;
        jobs = j->next;
        jobs_waiting--;
        j->started = true;
        pthread_mutex_unlock(&jobs_lock);
        Image *img = image_load_fit(j->path, j->max_w, j->max_h);
        pthread_mutex_lock(&jobs_lock);
        if (j->dropped) {
            /* never drawn, so it needn't wait for the painter */
            if (img) {
                SDL_FreeSurface(img->s);
                paint_runs_free(img->runs);
                free(img);
            }
            job_free(j);
        } else {
            j->img = img;
            j->finished = true;
        }
    }
    return NULL;
}

/* Before exiting: a crash on the way out would stop Onion starting the game. */
static void wait_for_loader(void)
{
    pthread_mutex_lock(&jobs_lock);
    while (loading) pthread_cond_wait(&jobs_idle, &jobs_lock);
    pthread_mutex_unlock(&jobs_lock);
}

ImageJob *image_job_start(const char *path, int max_w, int max_h, bool urgent)
{
    static int running; /* 1 yes, -1 it couldn't start */
    if (!running) {
        pthread_t t;
        running = pthread_create(&t, NULL, load_jobs, NULL) == 0 ? 1 : -1;
        if (running > 0) pthread_detach(t);
    }
    pthread_mutex_lock(&jobs_lock);
    bool full = jobs_waiting >= 2 && !urgent;
    pthread_mutex_unlock(&jobs_lock);
    if (full) return NULL;
    ImageJob *j = calloc(1, sizeof *j);
    if (!j || !(j->path = strdup(path))) { free(j); return NULL; }
    j->max_w = max_w;
    j->max_h = max_h;
    if (running < 0) {
        j->img = image_load_fit(path, max_w, max_h);
        j->finished = true;
        return j;
    }
    pthread_mutex_lock(&jobs_lock);
    ImageJob **at = &jobs;
    while (*at && !urgent) at = &(*at)->next;
    j->next = *at;
    *at = j;
    jobs_waiting++;
    pthread_cond_signal(&jobs_work);
    pthread_mutex_unlock(&jobs_lock);
    return j;
}

bool image_job_done(ImageJob *j, Image **img)
{
    pthread_mutex_lock(&jobs_lock);
    bool finished = j->finished;
    pthread_mutex_unlock(&jobs_lock);
    if (!finished) return false;
    *img = j->img;
    job_free(j);
    return true;
}

void image_job_cancel(ImageJob *j)
{
    if (!j) return;
    pthread_mutex_lock(&jobs_lock);
    bool mine = true; /* nobody else will free it */
    if (!j->started && !j->finished) {
        ImageJob **at = &jobs;
        while (*at != j) at = &(*at)->next;
        *at = j->next;
        jobs_waiting--;
    } else if (!j->finished) {
        j->dropped = true;
        mine = false;
    }
    pthread_mutex_unlock(&jobs_lock);
    if (!mine) return;
    image_free(j->img);
    job_free(j);
}
#else
/* The browser has one thread: load right away, one picture a frame. */
struct ImageJob { Image *img; };
static bool loaded_this_frame;

ImageJob *image_job_start(const char *path, int max_w, int max_h, bool urgent)
{
    if (loaded_this_frame && !urgent) return NULL;
    loaded_this_frame = true;
    ImageJob *j = malloc(sizeof *j);
    if (j) j->img = image_load_fit(path, max_w, max_h);
    return j;
}

bool image_job_done(ImageJob *j, Image **img)
{
    *img = j->img;
    free(j);
    return true;
}

void image_job_cancel(ImageJob *j)
{
    if (!j) return;
    image_free(j->img);
    free(j);
}
#endif

int image_w(const Image *img) { return img ? img->s->w : 0; }
int image_h(const Image *img) { return img ? img->s->h : 0; }
void draw_image(const Image *img, int x, int y) { if (img) blit(img->s, x, y, img); }

/* Light text gets a dark outline so it reads on any background.
 * Dark text (on signs) gets none. */
static bool is_light(Color c)
{
    int r = (c >> 16) & 0xff, g = (c >> 8) & 0xff, b = c & 0xff;
    return r * 3 + g * 6 + b > 1100;
}

static void put_block(SDL_Surface *s, int x, int y, int n, Uint32 px)
{
    for (int yy = y; yy < y + n; yy++) {
        if (yy < 0 || yy >= s->h) continue;
        Uint32 *row = (Uint32 *)((Uint8 *)s->pixels + yy * s->pitch);
        for (int xx = x; xx < x + n; xx++) {
            if (xx >= 0 && xx < s->w) row[xx] = px;
        }
    }
}

static bool outlines = true;
void text_outline(bool on) { outlines = on; }

static Text *text_make(const char *s, FontSize size, Color c)
{
    int k = FONT_SCALE[size], o = FONT_OUTLINE[size];
    int w = font_width(s) * k + 2 * o, h = FONT_ROWS * k + 2 * o;
    SDL_Surface *surf = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, 0x00FF0000, 0x0000FF00,
                                             0x000000FF, 0xFF000000);
    if (!surf) return NULL;
    SDL_LockSurface(surf);
    memset(surf->pixels, 0, (size_t)surf->pitch * (size_t)h);
    /* SDL_MapRGBA, not raw 0xAARRGGBB: the browser's SDL keeps pixels in
     * RGBA byte order whatever the masks say, which swapped red and blue. */
    Uint32 fill = SDL_MapRGBA(surf->format, (c >> 16) & 0xff, (c >> 8) & 0xff, c & 0xff, 0xff);
    Uint32 edge = SDL_MapRGBA(surf->format, (TEXT_OUTLINE >> 16) & 0xff, (TEXT_OUTLINE >> 8) & 0xff,
                              TEXT_OUTLINE & 0xff, 0xff);
    bool outline = outlines && is_light(c);
    for (int pass = outline ? 0 : 1; pass < 2; pass++) {
        int x = o;
        const char *p = s;
        while (*p) {
            unsigned char ch;
            p = font_next(p, &ch);
            const Glyph *g = font_glyph(ch);
            for (int row = 0; row < FONT_ROWS; row++) {
                for (int col = 0; col < g->w; col++) {
                    if (!(g->rows[row] >> col & 1)) continue;
                    int px = x + col * k, py = o + row * k;
                    if (pass == 0) put_block(surf, px - o, py - o, k + 2 * o, edge);
                    else put_block(surf, px, py, k, fill);
                }
            }
            x += (g->w + 1) * k;
        }
    }
    SDL_UnlockSurface(surf);
    Text *t = malloc(sizeof *t);
    if (!t) { SDL_FreeSurface(surf); return NULL; }
    t->s = surf;
    t->users = 1;
    return t;
}

/* Most text on screen is the same from one frame to the next, so the last
 * ones made are kept on a shelf and handed out again. */
#define SHELF 64
static struct { char s[64]; FontSize size; Color c; bool outline; unsigned used; Text *t; } shelf[SHELF];

Text *text_render(const char *s, FontSize size, Color c)
{
    static unsigned now;
    if (!s || !*s) return NULL;
    if (strlen(s) >= sizeof shelf[0].s) return text_make(s, size, c);
    int oldest = 0;
    now++;
    for (int i = 0; i < SHELF; i++) {
        if (shelf[i].t && shelf[i].c == c && shelf[i].size == size && shelf[i].outline == outlines &&
            !strcmp(shelf[i].s, s)) {
            shelf[i].used = now;
            shelf[i].t->users++;
            return shelf[i].t;
        }
        if (shelf[i].used < shelf[oldest].used) oldest = i;
    }
    Text *t = text_make(s, size, c);
    if (!t) return NULL;
    text_free(shelf[oldest].t);
    strcpy(shelf[oldest].s, s);
    shelf[oldest].size = size;
    shelf[oldest].c = c;
    shelf[oldest].outline = outlines;
    shelf[oldest].used = now;
    shelf[oldest].t = t;
    t->users++;
    return t;
}

void text_free(Text *t)
{
    if (!t || --t->users > 0) return;
#ifndef __EMSCRIPTEN__
    throw_away(t->s, NULL);
#else
    SDL_FreeSurface(t->s);
#endif
    free(t);
}

int text_measure(const char *s, FontSize size) { return font_width(s) * FONT_SCALE[size] + 2 * FONT_OUTLINE[size]; }
int text_w(const Text *t) { return t ? t->s->w : 0; }
int text_h(const Text *t) { return t ? t->s->h : 0; }
void draw_text(const Text *t, int x, int y) { if (t) blit(t->s, x, y, NULL); }

void draw_text_now(const char *s, FontSize size, Color c, int x, int y)
{
    Text *t = text_render(s, size, c);
    draw_text(t, x, y);
    text_free(t);
}

void platform_present(void)
{
#ifdef __EMSCRIPTEN__
    SDL_Flip(screen);
    loaded_this_frame = false;
#else
    Uint32 begin = SDL_GetTicks();
    finish_painting();
    Uint32 painted = SDL_GetTicks();
    SDL_BlitSurface(screen, NULL, hw, NULL);
    SDL_BlitSurface(hw, NULL, video, NULL);
    SDL_Flip(video);
    paint_ms += painted - begin;
    show_ms += SDL_GetTicks() - painted;
#endif
}

double platform_time(void)
{
    return (SDL_GetTicks() - start_ticks) / 1000.0;
}
