#include "character.h"

#include <math.h>
#include <string.h>

/* A head is a box with a screen (or panel) cut into it, plus one extra detail. */
typedef enum { DETAIL_NONE, DETAIL_SLOT, DETAIL_LID, DETAIL_MARQUEE, DETAIL_GRIPS } Detail;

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
    /* handhelds: tall box, screen near the top */
    {"GB", 28, 36, 0xC8C8BE, 0x6E8C2E, 5, 5, 18, 14, DETAIL_NONE, 0,
     {0xA8D8A0, 0xE8F4D0, 0x7FB070, 0x5C8A3A, 0x47702C}},
    {"GBC", 26, 34, 0x8E5BC2, 0x22222A, 4, 5, 18, 13, DETAIL_NONE, 0,
     {0xC9A8E8, 0xF2E6FA, 0xA07CC8, 0x6E4E9A, 0x583E7E}},
    {"GBA", 44, 24, 0x5550B0, 0x1E1E2C, 13, 4, 18, 13, DETAIL_GRIPS, 0x45409A,
     {0x8E9CF0, 0xDCE2FF, 0x6E7ED8, 0x3E4A9C, 0x323C80}},
    /* home consoles: wide box, a dark panel or slot */
    {"FC", 44, 18, 0xC4C4C4, 0x2C2C2C, 4, 9, 36, 5, DETAIL_SLOT, 0xB03030,
     {0x70B8F0, 0xD8EEFF, 0x5A9AD0, 0xB0703C, 0x8C5A30}},
    {"SFC", 44, 22, 0xCFCFD8, 0x6A6A78, 8, 4, 28, 6, DETAIL_SLOT, 0x6A6A78,
     {0x9AA0F8, 0xE6E8FF, 0x7E86E0, 0x7C7C8C, 0x626272}},
    {"MD", 46, 18, 0x262626, 0x3C3C3C, 10, 3, 26, 6, DETAIL_SLOT, 0xD03A2A,
     {0x3070D8, 0x90C8FF, 0x2458B0, 0x2A2A2A, 0x1A1A1A}},
    {"PS", 44, 22, 0xB4B4BC, 0x8A8A94, 4, 4, 16, 14, DETAIL_LID, 0x9A9AA4,
     {0x5A5A70, 0xB0B0C8, 0x484860, 0x5C5C66, 0x46464E}},
    {"ARCADE", 30, 40, 0x2456C8, 0x101018, 5, 12, 20, 16, DETAIL_MARQUEE, 0xF2C230,
     {0x241848, 0x6A3C90, 0x3A2A6A, 0x3A3A48, 0x2A2A36}},
};

static const Head DEFAULT_HEAD = {"", 34, 28, 0xE07A30, 0x2A2A2A, 5, 5, 24, 14, DETAIL_NONE, 0,
                                  {0x80C0E8, 0xE0F0FF, 0x6AA8D0, 0x6A9A4A, 0x557C3A}};

static const Head *head_for(const char *id)
{
    for (size_t i = 0; i < sizeof HEADS / sizeof HEADS[0]; i++) {
        if (!strcmp(HEADS[i].id, id)) return &HEADS[i];
    }
    return &DEFAULT_HEAD;
}

Theme theme_for(const char *console_id)
{
    return head_for(console_id)->theme;
}

#define BODY 0xF07A2A   /* orange, like the snack */
#define LIMB 0x3A2A22

void character_draw(const char *console_id, int fx, int fy, float phase, int facing,
                    bool in_air, float squash, Color tint)
{
    const Head *h = head_for(console_id);
    bool flat = tint != CHARACTER_NORMAL;
    Color body = flat ? tint : BODY, limb = flat ? tint : LIMB;

    fy += (int)(squash * CHARACTER_HEIGHT); /* sink into a pipe */

    /* Legs: swing forward and back while running, tucked in the air. */
    float swing = sinf(phase * 6.2831853f);
    int leg_a = in_air ? 4 : (int)(swing * 7);
    int leg_b = in_air ? -3 : (int)(-swing * 7);
    int lift_a = in_air ? 4 : (swing > 0 ? (int)(swing * 4) : 0);
    int lift_b = in_air ? 2 : (swing < 0 ? (int)(-swing * 4) : 0);
    draw_rect(fx - 6 + leg_a * facing, fy - 16 - lift_a, 5, 16 - lift_a / 2, limb);
    draw_rect(fx + 1 + leg_b * facing, fy - 16 - lift_b, 5, 16 - lift_b / 2, limb);

    /* Torso */
    draw_rect(fx - 9, fy - 36, 18, 21, body);

    /* Arms swing opposite to the legs. */
    int arm = in_air ? -8 : (int)(-swing * 6);
    draw_rect(fx - 13 - arm * facing / 2, fy - 34, 4, 13, limb);
    draw_rect(fx + 9 + arm * facing / 2, fy - 34, 4, 13, limb);

    /* Head, sitting on the torso and bobbing a little. */
    int bob = in_air ? 0 : (int)(fabsf(swing) * 2);
    int hx = fx - h->w / 2;
    int hy = fy - 36 - h->h + 2 - bob;
    if (flat) {
        draw_rect(hx, hy, h->w, h->h, tint);
        return;
    }
    if (h->detail == DETAIL_GRIPS) {
        draw_rect(hx - 2, hy + 3, h->w + 4, h->h - 6, h->detail_color);
    }
    draw_rect(hx, hy, h->w, h->h, h->body);
    draw_frame(hx, hy, h->w, h->h, 1, 0x000000 | ((h->body >> 1) & 0x7F7F7F));
    if (h->detail == DETAIL_MARQUEE) {
        draw_rect(hx + 3, hy + 3, h->w - 6, 6, h->detail_color);
    }
    if (h->detail == DETAIL_LID) {
        /* round-ish lid on the right side */
        int cx = hx + h->w - 13, cy = hy + h->h / 2;
        draw_rect(cx - 7, cy - 4, 14, 8, h->detail_color);
        draw_rect(cx - 4, cy - 7, 8, 14, h->detail_color);
    }
    draw_rect(hx + h->sx, hy + h->sy, h->sw, h->sh, h->screen);
    if (h->detail == DETAIL_SLOT) {
        draw_rect(hx + h->w - 7, hy + h->h - 5, 3, 3, h->detail_color);
    }

    /* Eyes on the screen, looking where it's going. */
    int ex = hx + h->sx + h->sw / 2 + facing * 2;
    int ey = hy + h->sy + h->sh / 2 - 2;
    if (h->sh < 8) ey = hy + h->sy - 1; /* thin slot: put the eyes just above it */
    draw_rect(ex - 6, ey, 4, 5, 0xFFFFFF);
    draw_rect(ex + 2, ey, 4, 5, 0xFFFFFF);
    draw_rect(ex - 5 + (facing > 0), ey + 1, 2, 3, 0x000000);
    draw_rect(ex + 3 + (facing > 0), ey + 1, 2, 3, 0x000000);
}
