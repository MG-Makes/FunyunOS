/* Draws the same close-up as tools/make_icon.py, which made the icon that
 * ships with the app. If you change one, change the other. */
#include "appicon.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "character.h"
#include "sprites.h"

#define SIZE 72   /* the icon, in pixels */
#define SCALE 3   /* icon pixels per art pixel */
#define ROWS 24   /* art rows from the tip of the cap to just under the screen */
#define ART 128   /* room for one drawing */
#define EMPTY 255

/* The PNG is stored without compression, so its size never changes. */
#define ROW_BYTES (1 + SIZE * 4)
#define RAW_BYTES (SIZE * ROW_BYTES)
#define DATA_BYTES (2 + 5 + RAW_BYTES + 4) /* zlib header, block header, pixels, checksum */
#define PNG_BYTES (8 + (12 + 13) + (12 + DATA_BYTES) + 12)

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v;
}

/* Adds one PNG chunk around the `len` bytes already at p + 8. */
static uint8_t *chunk(uint8_t *p, const char *type, uint32_t len)
{
    put32(p, len);
    memcpy(p + 4, type, 4);
    uint32_t crc = 0xFFFFFFFFu;
    for (uint32_t i = 0; i < len + 4; i++) {
        crc ^= p[4 + i];
        for (int k = 0; k < 8; k++) crc = crc & 1 ? (crc >> 1) ^ 0xEDB88320u : crc >> 1;
    }
    put32(p + 8 + len, ~crc);
    return p + 12 + len;
}

/* The smallest box around what's drawn in the first `rows` rows. */
static void bounds(uint8_t art[ART][ART], int rows, int *x0, int *y0, int *x1, int *y1)
{
    *x0 = *y0 = ART;
    *x1 = *y1 = -1;
    for (int y = 0; y < rows; y++) for (int x = 0; x < ART; x++) {
        if (art[y][x] == EMPTY) continue;
        if (x < *x0) *x0 = x;
        if (x > *x1) *x1 = x;
        if (y < *y0) *y0 = y;
        if (y > *y1) *y1 = y;
    }
}

static void draw_icon(uint8_t *raw)
{
    static uint8_t art[ART][ART];
    int x0, y0, x1, y1;
    memset(art, EMPTY, sizeof art);
    /* standing, with the happy face */
    const SpriteAnim *a = &sprite_anims[ANIM_STAND];
    const SpriteFrame *f = &sprite_frames[a->first + (a->faces == 3 ? a->frames : 0)];
    for (uint32_t i = f->first; i < f->first + f->count; i++) {
        const SpriteRun *r = &sprite_runs[i];
        for (int n = 0; n < r->len; n++) {
            int x = 64 + r->x + n, y = 100 + r->y;
            if (x >= 0 && x < ART && y >= 0 && y < ART) art[y][x] = r->colour;
        }
    }
    /* The tops of the gloves reach up beside the head: on the lower rows
     * keep only what's within the head's width, measured at the screen. */
    bounds(art, ART, &x0, &y0, &x1, &y1);
    int top = y0, left = ART, right = -1;
    for (int x = 0; x < ART; x++) {
        if (art[top + 14][x] == EMPTY) continue;
        if (x < left) left = x;
        right = x;
    }
    for (int y = top + 17; y < top + ROWS; y++)
        for (int x = 0; x < ART; x++) if (x < left || x > right) art[y][x] = EMPTY;
    bounds(art, top + ROWS, &x0, &y0, &x1, &y1);

    int ox = (SIZE - (x1 - x0 + 1) * SCALE) / 2, oy = (SIZE - (y1 - y0 + 1) * SCALE) / 2;
    memset(raw, 0, RAW_BYTES);
    for (int y = 0; y < SIZE; y++) for (int x = 0; x < SIZE; x++) {
        if (x < ox || y < oy) continue;
        int ax = x0 + (x - ox) / SCALE, ay = y0 + (y - oy) / SCALE;
        if (ax > x1 || ay > y1 || art[ay][ax] == EMPTY) continue;
        Color c = character_color(art[ay][ax]);
        uint8_t *p = raw + y * ROW_BYTES + 1 + x * 4;
        p[0] = c >> 16; p[1] = c >> 8; p[2] = c; p[3] = 255;
    }
}

static void make_png(uint8_t *png)
{
    static const uint8_t start[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    memcpy(png, start, 8);
    uint8_t *p = png + 8, *d = p + 8;
    put32(d, SIZE);
    put32(d + 4, SIZE);
    d[8] = 8; d[9] = 6; /* 8 bits each of red, green, blue and alpha */
    d[10] = d[11] = d[12] = 0;
    p = chunk(p, "IHDR", 13);

    d = p + 8;
    d[0] = 0x78; d[1] = 0x01;
    d[2] = 1; /* one block, not compressed */
    d[3] = RAW_BYTES & 255; d[4] = RAW_BYTES >> 8;
    d[5] = ~d[3]; d[6] = ~d[4];
    draw_icon(d + 7);
    uint32_t s1 = 1, s2 = 0;
    for (int i = 0; i < RAW_BYTES; i++) {
        s1 = (s1 + d[7 + i]) % 65521;
        s2 = (s2 + s1) % 65521;
    }
    put32(d + 7 + RAW_BYTES, s2 << 16 | s1);
    p = chunk(p, "IDAT", DATA_BYTES);
    chunk(p, "IEND", 0);
}

bool appicon_update(const char *path)
{
    static uint8_t png[PNG_BYTES], old[PNG_BYTES + 1];
    make_png(png);
    FILE *f = fopen(path, "rb");
    if (f) {
        size_t n = fread(old, 1, sizeof old, f);
        fclose(f);
        if (n == PNG_BYTES && !memcmp(old, png, PNG_BYTES)) return true;
    }
    /* A new file, then swapped in, so there's never half an icon. */
    char tmp[512];
    if (snprintf(tmp, sizeof tmp, "%s.tmp", path) >= (int)sizeof tmp) return false;
    f = fopen(tmp, "wb");
    if (!f) return false;
    bool ok = fwrite(png, 1, PNG_BYTES, f) == PNG_BYTES;
    if (fclose(f) != 0) ok = false;
    if (ok && rename(tmp, path) == 0) return true;
    remove(tmp);
    return false;
}
