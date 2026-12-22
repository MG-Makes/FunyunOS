/* See paint.h. */
#ifndef __EMSCRIPTEN__
#include "paint.h"

#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif

#include "platform.h"

#define STRIP_H 16 /* 16 rows of the screen are 40 KB */
#define STRIPS (SCREEN_H / STRIP_H)
#define MAX_OPS 16384
#define MAX_ENTRIES 65536

typedef enum { OP_FILL, OP_BLEND, OP_PICTURE } OpKind;

typedef struct {
    int16_t x0, y0, x1, y1;
    uint8_t kind, alpha, stamp;
    bool solid;
    uint32_t color;
    /* pictures */
    int16_t ox, oy;
    int pitch;
    const uint32_t *pixels;
    const PaintRuns *runs;
} Op;

struct PaintRuns {
    uint32_t *row;  /* where each row's runs start in `run` */
    uint16_t *run;  /* RUN_* and how many pixels */
};
#define RUN_CLEAR 0x0000
#define RUN_SOLID 0x4000
#define RUN_MIXED 0x8000
#define RUN_KIND 0xC000
#define RUN_LEN 0x3FFF

static uint32_t *screen;
static uint8_t *stencil; /* which layer last touched each pixel */
static uint8_t stamp;
static int layer_alpha = 255;

static Op ops[MAX_OPS];
static int op_count, entry_count;
static int strip_ops[STRIPS];         /* how many ops touch each strip */
static uint16_t entries[MAX_ENTRIES]; /* those ops, strip after strip, in drawing order */
static int strip_first[STRIPS];

/* ---- one strip ------------------------------------------------------------ */

static inline void fill_row(uint32_t *p, int n, uint32_t c)
{
#ifdef __ARM_NEON
    uint32x4_t v = vdupq_n_u32(c);
    for (; n >= 8; n -= 8, p += 8) {
        vst1q_u32(p, v);
        vst1q_u32(p + 4, v);
    }
#endif
    while (n-- > 0) *p++ = c;
}

static inline uint32_t blended(uint32_t under, uint32_t c, int a)
{
    int r = (under >> 16) & 0xff, g = (under >> 8) & 0xff, b = under & 0xff;
    r += ((int)((c >> 16) & 0xff) - r) * a >> 8;
    g += ((int)((c >> 8) & 0xff) - g) * a >> 8;
    b += ((int)(c & 0xff) - b) * a >> 8;
    return (uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)b;
}

static inline void mix_row(uint32_t *out, const uint32_t *in, int n)
{
    for (int i = 0; i < n; i++) {
        uint32_t a = in[i] >> 24;
        if (a == 255) out[i] = in[i] & 0xffffff;
        else if (a) out[i] = blended(out[i], in[i], (int)a);
    }
}

static void picture_row(const Op *o, int y)
{
    uint32_t *out = screen + y * SCREEN_W;
    const uint32_t *in = o->pixels + (y - o->oy) * o->pitch;
    int from = o->x0 - o->ox, to = o->x1 - o->ox;
    out += o->ox;
    if (o->solid) {
        memcpy(out + from, in + from, (size_t)(to - from) * sizeof *out);
        return;
    }
    if (!o->runs) {
        mix_row(out + from, in + from, to - from);
        return;
    }
    const uint16_t *r = o->runs->run + o->runs->row[y - o->oy];
    for (int x = 0; x < to; r++) {
        int end = x + (*r & RUN_LEN), a = x < from ? from : x, b = end > to ? to : end;
        if (b > a) {
            int kind = *r & RUN_KIND;
            if (kind == RUN_SOLID) memcpy(out + a, in + a, (size_t)(b - a) * sizeof *out);
            else if (kind == RUN_MIXED) mix_row(out + a, in + a, b - a);
        }
        x = end;
    }
}

static void paint_strip(int strip)
{
    int top = strip * STRIP_H, bottom = top + STRIP_H;
    const uint16_t *e = entries + strip_first[strip];
    for (int i = 0; i < strip_ops[strip]; i++) {
        const Op *o = &ops[e[i]];
        int y0 = o->y0 < top ? top : o->y0, y1 = o->y1 > bottom ? bottom : o->y1;
        if (o->kind == OP_FILL) {
            uint32_t *p = screen + y0 * SCREEN_W + o->x0;
            for (int y = y0; y < y1; y++, p += SCREEN_W) fill_row(p, o->x1 - o->x0, o->color);
        } else if (o->kind == OP_PICTURE) {
            for (int y = y0; y < y1; y++) picture_row(o, y);
        } else {
            for (int y = y0; y < y1; y++) {
                uint32_t *p = screen + y * SCREEN_W;
                uint8_t *st = stencil + y * SCREEN_W;
                for (int x = o->x0; x < o->x1; x++) {
                    if (st[x] == o->stamp) continue;
                    st[x] = o->stamp;
                    p[x] = blended(p[x], o->color, o->alpha);
                }
            }
        }
    }
}

/* ---- the second thread ---------------------------------------------------- */

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t work = PTHREAD_COND_INITIALIZER, done = PTHREAD_COND_INITIALIZER;
static bool have_helper;
static int next_strip = STRIPS; /* the next one nobody has taken */
static int busy;                /* the helper is painting a strip */

/* Paints strips until none are left. Called and returns with the lock held. */
static void take_strips(bool helper)
{
    while (next_strip < STRIPS) {
        int s = next_strip++;
        if (helper) busy = 1;
        pthread_mutex_unlock(&lock);
        paint_strip(s);
        pthread_mutex_lock(&lock);
        if (helper) busy = 0;
    }
}

static void *help(void *arg)
{
    (void)arg;
    pthread_mutex_lock(&lock);
    for (;;) {
        while (next_strip >= STRIPS) pthread_cond_wait(&work, &lock);
        take_strips(true);
        pthread_cond_signal(&done);
    }
    return NULL;
}

bool paint_init(uint32_t *pixels)
{
    screen = pixels;
    stencil = calloc((size_t)SCREEN_W * SCREEN_H, 1);
    if (!stencil) return false;
    pthread_t t;
    /* without a second thread, the first paints everything */
    have_helper = pthread_create(&t, NULL, help, NULL) == 0;
    if (have_helper) pthread_detach(t);
    return true;
}

void paint_finish(void)
{
    if (!op_count) return;
    int at[STRIPS], n = 0;
    for (int s = 0; s < STRIPS; s++) {
        strip_first[s] = at[s] = n;
        n += strip_ops[s];
    }
    for (int i = 0; i < op_count; i++) {
        for (int s = ops[i].y0 / STRIP_H; s <= (ops[i].y1 - 1) / STRIP_H; s++) entries[at[s]++] = (uint16_t)i;
    }
    pthread_mutex_lock(&lock);
    next_strip = 0;
    if (have_helper) pthread_cond_signal(&work);
    take_strips(false);
    while (busy) pthread_cond_wait(&done, &lock);
    pthread_mutex_unlock(&lock);
    op_count = entry_count = 0;
    memset(strip_ops, 0, sizeof strip_ops);
}

/* ---- the list ------------------------------------------------------------- */

static Op *add(OpKind kind, int x0, int y0, int x1, int y1)
{
    if (x1 <= x0 || y1 <= y0) return NULL;
    int a = y0 / STRIP_H, b = (y1 - 1) / STRIP_H;
    if (op_count == MAX_OPS || entry_count + b - a + 1 > MAX_ENTRIES) paint_finish();
    for (int s = a; s <= b; s++) strip_ops[s]++;
    entry_count += b - a + 1;
    Op *o = &ops[op_count++];
    o->kind = (uint8_t)kind;
    o->x0 = (int16_t)x0; o->y0 = (int16_t)y0; o->x1 = (int16_t)x1; o->y1 = (int16_t)y1;
    return o;
}

void paint_fill(int x0, int y0, int x1, int y1, uint32_t color)
{
    Op *o = add(OP_FILL, x0, y0, x1, y1);
    if (o) o->color = color;
}

void paint_layer(int alpha)
{
    layer_alpha = alpha < 0 ? 0 : alpha > 255 ? 255 : alpha;
    if (++stamp == 0) { /* out of numbers: finish with the old ones first */
        paint_finish();
        memset(stencil, 0, (size_t)SCREEN_W * SCREEN_H);
        stamp = 1;
    }
}

void paint_blend(int x0, int y0, int x1, int y1, uint32_t color)
{
    Op *o = add(OP_BLEND, x0, y0, x1, y1);
    if (!o) return;
    o->color = color;
    o->alpha = (uint8_t)layer_alpha;
    o->stamp = stamp;
}

void paint_picture(const uint32_t *pixels, int pitch, bool solid, const PaintRuns *runs, int ox, int oy,
                   int x0, int y0, int x1, int y1)
{
    Op *o = add(OP_PICTURE, x0, y0, x1, y1);
    if (!o) return;
    o->pixels = pixels;
    o->pitch = pitch;
    o->solid = solid;
    o->runs = runs;
    o->ox = (int16_t)ox;
    o->oy = (int16_t)oy;
}

/* ---- pictures' runs ------------------------------------------------------- */

static int run_kind(uint32_t px)
{
    uint32_t a = px >> 24;
    return a == 255 ? RUN_SOLID : a ? RUN_MIXED : RUN_CLEAR;
}

PaintRuns *paint_runs_make(const uint32_t *pixels, int pitch, int w, int h, bool *solid)
{
    *solid = true;
    PaintRuns *r = malloc(sizeof *r);
    if (!r) return NULL;
    r->row = malloc((size_t)h * sizeof *r->row);
    r->run = NULL;
    /* count them first, then write them down */
    for (int pass = 0; pass < 2 && r->row; pass++) {
        uint32_t n = 0;
        for (int y = 0; y < h; y++) {
            const uint32_t *p = pixels + y * pitch;
            r->row[y] = n;
            for (int x = 0; x < w;) {
                int kind = run_kind(p[x]), from = x;
                while (x < w && x - from < RUN_LEN && run_kind(p[x]) == kind) x++;
                if (kind != RUN_SOLID) *solid = false;
                if (r->run) r->run[n] = (uint16_t)(kind | (x - from));
                n++;
            }
        }
        if (pass == 0 && !(r->run = malloc(n * sizeof *r->run))) break;
    }
    if (!r->run || *solid) {
        paint_runs_free(r);
        return NULL;
    }
    return r;
}

void paint_runs_free(PaintRuns *r)
{
    if (!r) return;
    free(r->row);
    free(r->run);
    free(r);
}
#else
typedef int paint_not_used_in_the_browser;
#endif
