#include "character.h"

#include <math.h>
#include <string.h>

/* A head is a rounded box with a screen (or panel) on it, plus one detail. */
typedef enum { DETAIL_NONE, DETAIL_SLOT, DETAIL_LID, DETAIL_MARQUEE, DETAIL_GRIPS, DETAIL_DPAD } Detail;

typedef struct {
    const char *id;
    int w, h;
    Color body;
    Color screen;
    int sx, sy, sw, sh; /* screen box inside the head */
    Detail detail;
    Color detail_color;
    Theme theme;
} Head;

static const Head HEADS[] = {
    /* handhelds: tall box, screen near the top, little d-pad below */
    {"GB", 30, 36, 0xD2D2C8, 0x7E9C36, 5, 5, 20, 15, DETAIL_DPAD, 0x3A3A44,
     {0xA8D8A0, 0xE8F4D0, 0x7FB070, 0x5C8A3A, 0x47702C, 0xF2C230}},
    {"GBC", 28, 34, 0x9C64D0, 0x22222A, 4, 5, 20, 14, DETAIL_DPAD, 0x2A1E3A,
     {0xC9A8E8, 0xF2E6FA, 0xA07CC8, 0x6E4E9A, 0x583E7E, 0xFFD34E}},
    {"GBA", 46, 26, 0x5C56C0, 0x1E1E2C, 13, 5, 20, 14, DETAIL_GRIPS, 0x4A44A6,
     {0x8E9CF0, 0xDCE2FF, 0x6E7ED8, 0x3E4A9C, 0x323C80, 0xF2C230}},
    /* home consoles: wide box with a dark panel or slot */
    {"FC", 46, 22, 0xD0D0D0, 0x2C2C2C, 5, 11, 36, 5, DETAIL_SLOT, 0xC03838,
     {0x70B8F0, 0xD8EEFF, 0x5A9AD0, 0xB0703C, 0x8C5A30, 0xF2C230}},
    {"SFC", 46, 24, 0xD8D8E2, 0x6A6A78, 9, 13, 28, 5, DETAIL_SLOT, 0x7A7A8A,
     {0x9AA0F8, 0xE6E8FF, 0x7E86E0, 0x7C7C8C, 0x626272, 0xF2C230}},
    {"MD", 48, 22, 0x2A2A2A, 0x444444, 11, 13, 26, 5, DETAIL_SLOT, 0xE04432,
     {0x3070D8, 0x90C8FF, 0x2458B0, 0x2A2A2A, 0x1A1A1A, 0xFF5C4A}},
    {"PS", 46, 24, 0xBEBEC6, 0x8A8A94, 5, 13, 14, 5, DETAIL_LID, 0x9A9AA4,
     {0x5A5A70, 0xB0B0C8, 0x484860, 0x5C5C66, 0x46464E, 0x7AC4FF}},
    {"ARCADE", 32, 42, 0x2A5ED8, 0x101018, 5, 13, 22, 16, DETAIL_MARQUEE, 0xF2C230,
     {0x241848, 0x6A3C90, 0x3A2A6A, 0x3A3A48, 0x2A2A36, 0xFF4FA0}},
};

static const Head DEFAULT_HEAD = {"", 36, 30, 0xE07A30, 0x2A2A2A, 6, 6, 24, 14, DETAIL_NONE, 0,
                                  {0x80C0E8, 0xE0F0FF, 0x6AA8D0, 0x6A9A4A, 0x557C3A, 0xF2C230}};

/* The hub's own head: a plain round handheld. */
static const Head HUB_HEAD = {"HUB", 34, 30, 0xF2F2F2, 0x2A2A36, 5, 5, 24, 14, DETAIL_NONE, 0,
                              {0x6EC6FF, 0xFFF1D6, 0x58A8E0, 0x5DAA56, 0x4A8E44, 0xF07A2A}};

static const Head *head_for(const char *id)
{
    if (!strcmp(id, "HUB")) return &HUB_HEAD;
    for (size_t i = 0; i < sizeof HEADS / sizeof HEADS[0]; i++) {
        if (!strcmp(HEADS[i].id, id)) return &HEADS[i];
    }
    return &DEFAULT_HEAD;
}

Theme theme_for(const char *console_id)
{
    return head_for(console_id)->theme;
}

/* ---- shapes ------------------------------------------------------------- */

void fill_ellipse(int cx, int cy, int rx, int ry, Color c)
{
    if (rx <= 0 || ry <= 0) return;
    for (int dy = -ry; dy <= ry; dy++) {
        float t = (float)dy / (float)ry;
        int half = (int)(rx * sqrtf(1.0f - t * t) + 0.5f);
        draw_rect(cx - half, cy + dy, half * 2 + 1, 1, c);
    }
}

void fill_round_rect(int x, int y, int w, int h, int r, Color c)
{
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    if (r <= 0) { draw_rect(x, y, w, h, c); return; }
    draw_rect(x, y + r, w, h - 2 * r, c);
    for (int i = 0; i < r; i++) {
        float dy = (float)(r - i) - 0.5f;
        int in = r - (int)(sqrtf((float)(r * r) - dy * dy) + 0.5f);
        draw_rect(x + in, y + i, w - 2 * in, 1, c);
        draw_rect(x + in, y + h - 1 - i, w - 2 * in, 1, c);
    }
}

static Color darker(Color c, float k)
{
    int r = (int)(((c >> 16) & 0xff) * k), g = (int)(((c >> 8) & 0xff) * k), b = (int)((c & 0xff) * k);
    return (Color)((r << 16) | (g << 8) | b);
}

static Color lighter(Color c, float k)
{
    int r = (c >> 16) & 0xff, g = (c >> 8) & 0xff, b = c & 0xff;
    r += (int)((255 - r) * k); g += (int)((255 - g) * k); b += (int)((255 - b) * k);
    return (Color)((r << 16) | (g << 8) | b);
}

#define OUTLINE 0x1E1620
#define BODY 0xF4822E   /* orange, like the snack */
#define BELLY 0xFFB66E
#define BLUSH 0xFF7A9A

/* Draws a head with its top-left at (x, y), w and h already scaled. */
static void draw_head(const Head *h, int x, int y, int w, int hh, const Pose *p, bool flat, Color tint)
{
    float kx = (float)w / h->w, ky = (float)hh / h->h;
    if (flat) {
        fill_round_rect(x, y, w, hh, 6, tint);
        return;
    }
    if (h->detail == DETAIL_GRIPS) {
        fill_round_rect(x - 4, y + 3, w + 8, hh - 4, 7, OUTLINE);
        fill_round_rect(x - 2, y + 5, w + 4, hh - 8, 6, h->detail_color);
    }
    fill_round_rect(x - 2, y - 2, w + 4, hh + 4, 7, OUTLINE);
    fill_round_rect(x, y, w, hh, 6, h->body);
    draw_rect(x + 3, y + 2, w - 10, 2, lighter(h->body, 0.45f)); /* shine */

    if (h->detail == DETAIL_MARQUEE) {
        fill_round_rect(x + 3, y + 3, w - 6, (int)(7 * ky), 2, h->detail_color);
    }
    if (h->detail == DETAIL_LID) {
        int cx = x + w - (int)(14 * kx), cy = y + hh / 2;
        fill_ellipse(cx, cy, (int)(9 * kx), (int)(8 * ky), darker(h->body, 0.85f));
        fill_ellipse(cx, cy, (int)(3 * kx), (int)(3 * ky), lighter(h->body, 0.3f));
    }
    if (h->detail == DETAIL_DPAD) {
        int cx = x + (int)(9 * kx), cy = y + hh - (int)(8 * ky);
        draw_rect(cx - 4, cy - 1, 9, 3, h->detail_color);
        draw_rect(cx - 1, cy - 4, 3, 9, h->detail_color);
        fill_ellipse(x + w - (int)(8 * kx), cy - 1, 2, 2, 0xB8344A);
        fill_ellipse(x + w - (int)(13 * kx), cy + 2, 2, 2, 0xB8344A);
    }
    if (h->detail == DETAIL_SLOT) {
        fill_ellipse(x + w - (int)(6 * kx), y + (int)(5 * ky), 2, 2, h->detail_color);
    }

    /* The face: on the screen if it's big enough, otherwise on the head. */
    int sx = x + (int)(h->sx * kx), sy = y + (int)(h->sy * ky);
    int sw = (int)(h->sw * kx), sh = (int)(h->sh * ky);
    bool face_on_screen = h->sh >= 10;
    fill_round_rect(sx, sy, sw, sh, 2, h->screen);
    if (!face_on_screen) {
        /* thin slot: the face sits above it */
        sh = (int)(10 * ky);
        sy = y + 1;
        sw = w - 8;
        sx = x + 4;
    }
    int ex = sx + sw / 2 + p->facing * 2;
    int ey = sy + sh / 2 - 2;
    Color eye = face_on_screen ? 0xFFFFFF : OUTLINE;
    if (p->blink) {
        draw_rect(ex - 7, ey + 2, 5, 2, eye);
        draw_rect(ex + 2, ey + 2, 5, 2, eye);
    } else if (face_on_screen) {
        fill_round_rect(ex - 7, ey - 1, 5, 7, 2, eye);
        fill_round_rect(ex + 2, ey - 1, 5, 7, 2, eye);
        draw_rect(ex - 6 + (p->facing > 0 ? 2 : 0), ey + 1, 2, 3, OUTLINE);
        draw_rect(ex + 3 + (p->facing > 0 ? 2 : 0), ey + 1, 2, 3, OUTLINE);
    } else {
        draw_rect(ex - 6, ey, 3, 5, eye);
        draw_rect(ex + 3, ey, 3, 5, eye);
    }
    /* blush */
    draw_rect(ex - 11, ey + 5, 3, 2, BLUSH);
    draw_rect(ex + 8, ey + 5, 3, 2, BLUSH);
}

void console_icon_draw(const char *console_id, int cx, int bottom, int scale)
{
    const Head *h = head_for(console_id);
    Pose p = {0};
    p.facing = 1;
    int w = h->w * scale, hh = h->h * scale;
    draw_head(h, cx - w / 2, bottom - hh, w, hh, &p, false, 0);
}

void character_draw(const char *console_id, int fx, int fy, const Pose *p, Color tint)
{
    const Head *h = head_for(console_id);
    bool flat = tint != CHARACTER_NORMAL;
    Color outline = flat ? tint : OUTLINE;

    fy += (int)(p->sink * CHARACTER_HEIGHT);

    /* Squash and stretch: taller and thinner when jumping, flatter on landing. */
    float sy = 1.0f + p->stretch, sx = 1.0f - p->stretch * 0.7f;
    float swing = sinf(p->run_phase * 6.2831853f);
    int bob = p->in_air ? 0 : (int)(fabsf(swing) * 3 * (p->speed > 0.05f ? 1 : 0));
    int lean = (int)(p->speed * 4) * p->facing;

    /* Body: a round blob sitting on stubby feet. */
    int brx = (int)(17 * sx), bry = (int)(13 * sy);
    int bcx = fx + lean, bcy = fy - 7 - bry - bob;

    /* Feet: two little ovals that paddle back and forth. */
    int fa = p->in_air ? 5 : (int)(swing * 7);
    int fb = p->in_air ? -4 : (int)(-swing * 7);
    int la = p->in_air ? 3 : (swing > 0 ? (int)(swing * 4) : 0);
    int lb = p->in_air ? 1 : (swing < 0 ? (int)(-swing * 4) : 0);
    fill_ellipse(fx - 6 + fa * p->facing, fy - 4 - la, 7, 5, outline);
    fill_ellipse(fx + 6 + fb * p->facing, fy - 4 - lb, 7, 5, outline);
    if (!flat) {
        fill_ellipse(fx - 6 + fa * p->facing, fy - 5 - la, 5, 3, 0x5A3A2A);
        fill_ellipse(fx + 6 + fb * p->facing, fy - 5 - lb, 5, 3, 0x5A3A2A);
    }

    fill_ellipse(bcx, bcy, brx + 2, bry + 2, outline);
    if (!flat) {
        fill_ellipse(bcx, bcy, brx, bry, BODY);
        fill_ellipse(bcx + p->facing * 3, bcy + 4, brx - 9, bry - 6, BELLY);
        fill_ellipse(bcx - p->facing * 6, bcy - bry / 2, 3, 2, lighter(BODY, 0.5f)); /* shine */
    }

    /* Nub arms that swing opposite the feet */
    int arm = p->in_air ? -6 : (int)(-swing * 5);
    fill_ellipse(bcx - brx - 1, bcy + 2 + arm / 2, 4, 5, outline);
    fill_ellipse(bcx + brx + 1, bcy + 2 - arm / 2, 4, 5, outline);
    if (!flat) {
        fill_ellipse(bcx - brx - 1, bcy + 2 + arm / 2, 2, 3, BODY);
        fill_ellipse(bcx + brx + 1, bcy + 2 - arm / 2, 2, 3, BODY);
    }

    /* Head sits on top, squashing with the body. */
    int hw = (int)(h->w * (1.0f - p->stretch * 0.4f));
    int hh = (int)(h->h * (1.0f + p->stretch * 0.5f));
    int hx = bcx - hw / 2 + lean / 2;
    int hy = bcy - bry - hh + 6;
    draw_head(h, hx, hy, hw, hh, p, flat, tint);
}
