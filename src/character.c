#include "character.h"

#include <math.h>
#include <string.h>

#include "style.h"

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
     {0xC8D89A, 0xC8D89A, 0x8FA860, 0x4E7040, 0x1F3A24, 0xF2C230, SCENE_GB}},
    {"GBC", 28, 34, 0x9C64D0, 0x22222A, 4, 5, 20, 14, DETAIL_DPAD, 0x2A1E3A,
     {0xFFC8DE, 0xFFF2D8, 0x8EDCB8, 0xE0A070, 0xC4845A, 0xFFD34E, SCENE_GBC}},
    {"GBA", 46, 26, 0x5C56C0, 0x1E1E2C, 13, 5, 20, 14, DETAIL_GRIPS, 0x4A44A6,
     {0x4EA8F0, 0xC8EEFF, 0x3E9E58, 0xB8743E, 0x96592C, 0xF2C230, SCENE_GBA}},
    /* home consoles: wide box with a dark panel or slot */
    {"FC", 46, 22, 0xD0D0D0, 0x2C2C2C, 5, 11, 36, 5, DETAIL_SLOT, 0xC03838,
     {0x6C8CFC, 0x6C8CFC, 0x30A040, 0xC0662A, 0x7A3A14, 0xF2C230, SCENE_NES}},
    {"SFC", 46, 24, 0xD8D8E2, 0x6A6A78, 9, 13, 28, 5, DETAIL_SLOT, 0x7A7A8A,
     {0x5A78E0, 0xDCE8FF, 0x4C9A4C, 0x8C6A48, 0x6E5038, 0xF2C230, SCENE_SNES}},
    {"MD", 48, 22, 0x2A2A2A, 0x444444, 11, 13, 26, 5, DETAIL_SLOT, 0xE04432,
     {0x1A5CD8, 0x9CD4FF, 0x3FA03A, 0xB8682A, 0x8A4A1C, 0xFF5C4A, SCENE_MD}},
    {"PS", 46, 24, 0xBEBEC6, 0x8A8A94, 5, 13, 14, 5, DETAIL_LID, 0x9A9AA4,
     {0x232A5E, 0xEE9A66, 0x5A4A78, 0x6A6A78, 0x55556A, 0x7AC4FF, SCENE_PS}},
    {"ARCADE", 32, 42, 0x2A5ED8, 0x101018, 5, 13, 22, 16, DETAIL_MARQUEE, 0xF2C230,
     {0x07040E, 0x3A145A, 0x1A0F2E, 0x120A20, 0x0A0614, 0xFF4FA0, SCENE_ARCADE}},
};

static const Head DEFAULT_HEAD = {"", 36, 30, 0xE07A30, 0x2A2A2A, 6, 6, 24, 14, DETAIL_NONE, 0,
                                  {0x80C0E8, 0xE0F0FF, 0x6AA8D0, 0x6A9A4A, 0x557C3A, 0xF2C230, SCENE_PLAIN}};

/* The character's head everywhere: a squat white handheld with its face
 * on a wide screen (the hub head from the second version). */
static const Head PLAYER_HEAD = {"MMP", 34, 30, 0xF2F2F2, 0x2A2A36, 5, 5, 24, 14, DETAIL_NONE, 0,
                                 {0x6EC6FF, 0xFFF1D6, 0x58A8E0, 0x5DAA56, 0x4A8E44, 0x3FB0E8, SCENE_PLAIN}};

/* The hub's world colours. */
static const Head HUB_HEAD = {"HUB", 34, 30, 0xF2F2F2, 0x2A2A36, 5, 5, 24, 14, DETAIL_NONE, 0,
                              {0x6EC6FF, 0xFFF1D6, 0x58A8E0, 0x5DAA56, 0x4A8E44, 0xF07A2A, SCENE_PLAIN}};

static const Head *head_for(const char *id)
{
    if (!strcmp(id, "HUB")) return &HUB_HEAD;
    if (!strcmp(id, "MMP")) return &PLAYER_HEAD;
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

#define BODY 0xF4822E   /* orange, like the snack */
#define BODY_SHADE 0xD0611E
#define BELLY 0xFFC27E
#define FOOT 0x6A3A2A

/* Draws a head with its top-left at (x, y), w and h already scaled. */
static void draw_head(const Head *h, int x, int y, int w, int hh, const Pose *p, bool flat, Color tint, bool face)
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
    if (!face) {
        /* just a glint on the screen */
        if (face_on_screen) draw_rect(sx + 2, sy + 2, sw / 3, 2, lighter(h->screen, 0.35f));
        return;
    }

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

int console_icon_h(const char *console_id) { return head_for(console_id)->h; }

void console_icon_draw(const char *console_id, int cx, int bottom, float scale)
{
    const Head *h = head_for(console_id);
    Pose p = {0};
    p.facing = 1;
    int w = (int)(h->w * scale), hh = (int)(h->h * scale);
    draw_head(h, cx - w / 2, bottom - hh, w, hh, &p, false, 0, false);
}

void character_draw(const char *console_id, int fx, int fy, const Pose *pose, Color tint)
{
    const Head *h = head_for(console_id);
    /* The double-jump flip: squeeze sideways like a turning coin and face
     * the other way for the middle half of it. */
    Pose flipped = *pose;
    float turn = pose->spin > 0 ? cosf(pose->spin * 6.2831853f) : 1.0f;
    if (turn < 0) flipped.facing = -pose->facing;
    float squeeze = 0.3f + 0.7f * fabsf(turn);
    const Pose *p = &flipped;
    bool flat = tint != CHARACTER_NORMAL;
    Color outline = flat ? tint : OUTLINE;

    fy += (int)(p->sink * (CHARACTER_HEIGHT + 30));

    /* Squash and stretch: taller and thinner when jumping, flatter on landing. */
    float sy = 1.0f + p->stretch, sx = (1.0f - p->stretch * 0.7f) * squeeze;
    float swing = sinf(p->run_phase * 6.2831853f);
    int bob = p->in_air ? 0 : (int)(fabsf(swing) * 3 * (p->speed > 0.05f ? 1 : 0));
    int lean = (int)(p->speed * 4) * p->facing;

    /* Body: a soft pear, wider at the bottom, on two little feet. */
    int brx = (int)(14 * sx), bry = (int)(14 * sy);
    int bcx = fx + lean, bcy = fy - 5 - bry - bob;

    /* Feet: small nubs that paddle under the body. */
    int fa = p->in_air ? 4 : (int)(swing * 6);
    int fb = p->in_air ? -3 : (int)(-swing * 6);
    int la = p->in_air ? 3 : (swing > 0 ? (int)(swing * 4) : 0);
    int lb = p->in_air ? 1 : (swing < 0 ? (int)(-swing * 4) : 0);
    fill_ellipse(fx - 6 + fa * p->facing, fy - 3 - la, 6, 4, outline);
    fill_ellipse(fx + 6 + fb * p->facing, fy - 3 - lb, 6, 4, outline);
    if (!flat) {
        fill_ellipse(fx - 6 + fa * p->facing, fy - 4 - la, 4, 2, FOOT);
        fill_ellipse(fx + 6 + fb * p->facing, fy - 4 - lb, 4, 2, FOOT);
    }

    /* Scarf tails flapping behind, longer the faster you go */
    Color scarf = h->theme.accent;
    int neck_y = bcy - bry + 7;
    if (!flat) {
        int len = 6 + (int)(p->speed * 14) + (p->in_air ? 4 : 0);
        float flap = sinf((float)platform_time() * (10 + p->speed * 18));
        for (int i = 0; i < len; i += 2) {
            int tx = bcx - p->facing * (brx - 6 + i);
            int ty = neck_y + 3 + i / 3 + (int)(flap * i / 6);
            fill_ellipse(tx, ty, 3, 3, OUTLINE);
        }
        for (int i = 0; i < len; i += 2) {
            int tx = bcx - p->facing * (brx - 6 + i);
            int ty = neck_y + 3 + i / 3 + (int)(flap * i / 6);
            fill_ellipse(tx, ty, 2, 1, scarf);
        }
    }

    /* The body: outline, a shaded bottom, the main colour, then belly and shine */
    fill_ellipse(bcx, bcy + 2, brx + 2, bry + 1, outline);
    fill_ellipse(bcx, bcy - 2, brx - 1, bry - 1, outline);
    if (!flat) {
        fill_ellipse(bcx, bcy + 2, brx, bry - 1, BODY_SHADE);
        fill_ellipse(bcx, bcy - 2, brx - 3, bry - 3, BODY);
        fill_ellipse(bcx, bcy + 1, brx - 1, bry - 3, BODY);
        fill_ellipse(bcx + p->facing * 2, bcy + 4, brx - 7, bry - 6, BELLY);
        fill_ellipse(bcx - p->facing * 7, bcy - bry / 2, 3, 2, lighter(BODY, 0.55f));
        /* the scarf's knot at the neck */
        fill_round_rect(bcx - brx + 4, neck_y - 2, brx * 2 - 8, 6, 3, OUTLINE);
        fill_round_rect(bcx - brx + 5, neck_y - 1, brx * 2 - 10, 4, 2, scarf);
    }

    /* Round little mitts that swing opposite the feet */
    int arm = p->in_air ? -7 : (int)(-swing * 5);
    int ay = bcy + 3;
    fill_ellipse(bcx - brx - 1, ay + arm / 2, 5, 5, outline);
    fill_ellipse(bcx + brx + 1, ay - arm / 2, 5, 5, outline);
    if (!flat) {
        fill_ellipse(bcx - brx - 1, ay + arm / 2, 3, 3, BODY);
        fill_ellipse(bcx + brx + 1, ay - arm / 2, 3, 3, BODY);
    }

    /* Head sits on top, squashing with the body. */
    int hw = (int)(h->w * (1.0f - p->stretch * 0.4f) * squeeze);
    int hh = (int)(h->h * (1.0f + p->stretch * 0.5f));
    int hx = bcx - hw / 2 + lean / 2;
    int hy = bcy - bry - hh + 4;
    draw_head(h, hx, hy, hw, hh, p, flat, tint, true);
}
