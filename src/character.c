#include "character.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "style.h"

/* A head is a rounded box with a screen (or panel) on it, plus one detail. */
typedef enum {
    DETAIL_NONE,
    DETAIL_SLOT,    /* home console: a thin cartridge slot and a power light */
    DETAIL_LID,     /* disc console: a round lid */
    DETAIL_MARQUEE, /* arcade cabinet: a lit strip at the top */
    DETAIL_GRIPS,   /* wide handheld with grips */
    DETAIL_DPAD,    /* tall handheld: d-pad and two buttons below the screen */
    DETAIL_SIDE,    /* wide handheld: d-pad left, buttons right of the screen */
    DETAIL_CLAM,    /* two screens with a hinge */
    DETAIL_VISOR,   /* two lenses side by side */
    DETAIL_WOOD,    /* a wood-grain front */
    DETAIL_KEYS,    /* home computer: rows of keys */
    DETAIL_MONITOR, /* a big screen in a thick frame with a power light */
    DETAIL_CART,    /* a cartridge: grip ridges, a big label, contacts */
} Detail;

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

/* Every console folder Onion and RedOnion ship (Emu/<id>). Theme fields:
 * sky top, sky bottom, hills, ground, ground dark, accent, scene. Shapes and
 * colours are generic; no logos. */
static const Head HEADS[] = {
    /* ---- handhelds ---- */
    {"GB", 30, 36, 0xD2D2C8, 0x7E9C36, 5, 5, 20, 15, DETAIL_DPAD, 0x3A3A44,
     {0xC8D89A, 0xC8D89A, 0x8FA860, 0x4E7040, 0x1F3A24, 0xF2C230, SCENE_GB}},
    {"SGB", 36, 30, 0x8E8C9C, 0x7E9C36, 6, 9, 24, 14, DETAIL_CART, 0x6A6878,
     {0xF8E8C8, 0xF8E8C8, 0xD8A878, 0xA05838, 0x502818, 0xF2C230, SCENE_GB}},
    {"GBC", 28, 34, 0x9C64D0, 0x22222A, 4, 5, 20, 14, DETAIL_DPAD, 0x2A1E3A,
     {0xFFC8DE, 0xFFF2D8, 0x8EDCB8, 0xE0A070, 0xC4845A, 0xFFD34E, SCENE_GBC}},
    {"GBA", 46, 26, 0x5C56C0, 0x1E1E2C, 13, 5, 20, 14, DETAIL_GRIPS, 0x4A44A6,
     {0x4EA8F0, 0xC8EEFF, 0x3E9E58, 0xB8743E, 0x96592C, 0xF2C230, SCENE_GBA}},
    {"NDS", 34, 40, 0xE4E4EC, 0x2A2A36, 4, 4, 26, 14, DETAIL_CLAM, 0x9A9AAA,
     {0x70B8F8, 0xE0F4FF, 0x58B070, 0xC09060, 0x9A6A40, 0x9AA8C8, SCENE_GBA}},
    {"POKE", 26, 30, 0x6CB8E8, 0x8B956D, 4, 5, 18, 12, DETAIL_DPAD, 0x2A4A6A,
     {0xC4CFA1, 0xC4CFA1, 0x8B956D, 0x4D533C, 0x1F1F1F, 0xF2C230, SCENE_GB}},
    {"MEGADUCK", 28, 36, 0xEDE6D2, 0x3E7068, 4, 5, 20, 15, DETAIL_DPAD, 0x2A3A3A,
     {0xB8E0C8, 0xB8E0C8, 0x78B098, 0x3E7068, 0x1A3038, 0xF2C230, SCENE_GB}},
    {"SUPERVISION", 44, 30, 0x3A3E48, 0x8C9CB4, 12, 5, 20, 16, DETAIL_SIDE, 0x8A8E98,
     {0xC8D4E0, 0xC8D4E0, 0x8C9CB4, 0x50607C, 0x202838, 0xF2C230, SCENE_GB}},
    {"GW", 46, 28, 0xC8B898, 0xD8D4C0, 12, 5, 22, 16, DETAIL_SIDE, 0x4A4038,
     {0xD8D4C0, 0xD8D4C0, 0xA8A490, 0x5C5A50, 0x202020, 0xF2C230, SCENE_GB}},
    {"VB", 48, 24, 0x2A2A2E, 0xB01818, 6, 6, 36, 10, DETAIL_VISOR, 0x2A2A2E,
     {0x100000, 0x100000, 0x501010, 0xA01818, 0xE83030, 0xE83030, SCENE_GB}},
    {"GG", 48, 28, 0x2A2A2E, 0x203040, 13, 5, 22, 15, DETAIL_SIDE, 0x5A8AE8,
     {0x8CC0FF, 0xE8F4FF, 0x7AD0C0, 0xD89870, 0xB87A50, 0x5AA0FF, SCENE_GBC}},
    {"NGP", 40, 30, 0x3C78C8, 0x1E1E28, 13, 5, 18, 14, DETAIL_SIDE, 0xE8E8F0,
     {0xFFD0A0, 0xFFF4E0, 0xA8D888, 0xC89878, 0xA07858, 0xFF8A4A, SCENE_GBC}},
    {"WS", 46, 26, 0x60A0D8, 0x283828, 13, 5, 20, 14, DETAIL_SIDE, 0x2A4A6A,
     {0xA8C8FF, 0xF0F4FF, 0x98C8E8, 0xB8A0D0, 0x9480B0, 0x60A0E8, SCENE_GBC}},
    {"LYNX", 54, 28, 0x2E2E36, 0x1A2A3A, 16, 5, 22, 16, DETAIL_SIDE, 0xE06030,
     {0xFFB070, 0xFFE8C8, 0xE09878, 0xA86848, 0x804A30, 0xFF7030, SCENE_GBC}},

    /* ---- 8-bit and 16-bit home consoles ---- */
    {"FC", 46, 22, 0xD0D0D0, 0x2C2C2C, 5, 11, 36, 5, DETAIL_SLOT, 0xC03838,
     {0x6C8CFC, 0x6C8CFC, 0x30A040, 0xC0662A, 0x7A3A14, 0xF2C230, SCENE_NES}},
    {"FDS", 46, 24, 0xA83030, 0x2C2C2C, 6, 12, 34, 5, DETAIL_SLOT, 0xF0F0F0,
     {0xF8A860, 0xFCD8A8, 0x58A848, 0xB86A30, 0x6A3A14, 0xF2C230, SCENE_NES}},
    {"MS", 48, 22, 0x2A2A30, 0xC83030, 5, 12, 38, 4, DETAIL_SLOT, 0xC83030,
     {0x5CA8F8, 0x5CA8F8, 0x3C9848, 0x9C9CAC, 0x5C5C6C, 0xE04040, SCENE_NES}},
    {"SFC", 46, 24, 0xD8D8E2, 0x6A6A78, 9, 13, 28, 5, DETAIL_SLOT, 0x7A7A8A,
     {0x5A78E0, 0xDCE8FF, 0x4C9A4C, 0x8C6A48, 0x6E5038, 0xF2C230, SCENE_SNES}},
    {"SATELLAVIEW", 46, 22, 0x6A6A7A, 0x2A2A36, 8, 12, 30, 5, DETAIL_SLOT, 0xC080FF,
     {0x8A78D8, 0xF8C8D8, 0x5CA860, 0x9A7A58, 0x7A5A40, 0xC080FF, SCENE_SNES}},
    {"SUFAMI", 36, 30, 0xE8D090, 0xF4F0E4, 6, 9, 24, 14, DETAIL_CART, 0xB89A58,
     {0x78B8F0, 0xFFE0EC, 0x68B868, 0xA07850, 0x7A5838, 0xFF9AB8, SCENE_SNES}},
    {"MD", 48, 22, 0x2A2A2A, 0x444444, 11, 13, 26, 5, DETAIL_SLOT, 0xE04432,
     {0x1A5CD8, 0x9CD4FF, 0x3FA03A, 0xB8682A, 0x8A4A1C, 0xFF5C4A, SCENE_MD}},
    {"SEGACD", 46, 26, 0x2E2E34, 0x484850, 5, 15, 14, 5, DETAIL_LID, 0x2E2E34,
     {0x2A2A80, 0xC890E0, 0x3A9A5A, 0xA0603A, 0x7A4420, 0x50C0FF, SCENE_MD}},
    {"THIRTYTWOX", 40, 28, 0x2A2A2A, 0x444444, 7, 16, 26, 5, DETAIL_SLOT, 0xF0B030,
     {0xD85030, 0xFFC070, 0x4A9A3A, 0xB8682A, 0x8A4A1C, 0xFFD24A, SCENE_MD}},
    {"PCE", 34, 26, 0xF2F2F2, 0x3A3A40, 5, 14, 24, 5, DETAIL_SLOT, 0xE04040,
     {0x020212, 0x1A0A3A, 0x6A4AC8, 0x5A6070, 0x3A404C, 0xFF7040, SCENE_SPACE}},
    {"PCECD", 46, 24, 0xE8E8EC, 0x4A4A54, 5, 13, 14, 5, DETAIL_LID, 0xC8C8D0,
     {0x02060E, 0x0A2A3A, 0x30A0C8, 0x4A5868, 0x2E3848, 0xFFD040, SCENE_SPACE}},
    {"SGFX", 50, 26, 0x2A2A30, 0x8A8A94, 8, 14, 34, 5, DETAIL_SLOT, 0x50A0E0,
     {0x0E0210, 0x3A0A2A, 0xC84A6A, 0x605A70, 0x403A4C, 0x60E0FF, SCENE_SPACE}},

    /* ---- disc consoles ---- */
    {"PSX", 46, 24, 0xBEBEC6, 0x8A8A94, 5, 13, 14, 5, DETAIL_LID, 0x9A9AA4,
     {0x232A5E, 0xEE9A66, 0x5A4A78, 0x6A6A78, 0x55556A, 0x7AC4FF, SCENE_PS}},
    {"SATURN", 48, 26, 0x3A3A44, 0x2A2A30, 5, 15, 14, 5, DETAIL_LID, 0x5A5A68,
     {0x10204A, 0x60A8C8, 0x3A5A78, 0x5A6070, 0x40485A, 0x8AD0FF, SCENE_PS}},

    /* ---- arcade ---- */
    {"ARCADE", 32, 42, 0x2A5ED8, 0x101018, 5, 13, 22, 16, DETAIL_MARQUEE, 0xF2C230,
     {0x07040E, 0x3A145A, 0x1A0F2E, 0x120A20, 0x0A0614, 0xFF4FA0, SCENE_ARCADE}},
    {"CPS1", 32, 42, 0xE8C030, 0x101018, 5, 13, 22, 16, DETAIL_MARQUEE, 0xC02828,
     {0x0A0820, 0x4A1A3A, 0x1E1430, 0x140C20, 0x0A0614, 0xFFC030, SCENE_ARCADE}},
    {"CPS2", 32, 42, 0x6A3AB8, 0x101018, 5, 13, 22, 16, DETAIL_MARQUEE, 0x40D8FF,
     {0x060A20, 0x1A2A6A, 0x121A3A, 0x0C1024, 0x060814, 0x40B8FF, SCENE_ARCADE}},
    {"CPS3", 32, 42, 0x2A2A30, 0x101018, 5, 13, 22, 16, DETAIL_MARQUEE, 0x30C8A0,
     {0x04100E, 0x0E4A4A, 0x0C2A2A, 0x08181A, 0x040C0E, 0x30E8B0, SCENE_ARCADE}},
    {"NEOGEO", 32, 42, 0xC02828, 0x101018, 5, 13, 22, 16, DETAIL_MARQUEE, 0xF2C230,
     {0x100408, 0x5A1020, 0x2A0C14, 0x1A080E, 0x0C0408, 0xFFD040, SCENE_ARCADE}},
    {"NEOCD", 46, 24, 0x2A2A2A, 0x444444, 5, 13, 14, 5, DETAIL_LID, 0xC8A040,
     {0x0A0610, 0x3A1A40, 0x1E1028, 0x120A1A, 0x08040C, 0xFFA040, SCENE_ARCADE}},

    /* ---- early home consoles ---- */
    {"ATARI", 50, 22, 0x2A2422, 0x14100E, 14, 3, 22, 4, DETAIL_WOOD, 0x9A6430,
     {0x18186A, 0xF89848, 0x7A3A6A, 0x5A8A2A, 0x3A5A1A, 0xF8C848, SCENE_ATARI}},
    {"FIFTYTWOHUNDRED", 52, 24, 0x2A2A2E, 0x8A8A90, 6, 13, 40, 4, DETAIL_SLOT, 0xC0C0C8,
     {0x0A1A3A, 0x4AA8D8, 0x2A5A8A, 0x8A6A3A, 0x5A4424, 0xD8D8E0, SCENE_ATARI}},
    {"SEVENTYEIGHTHUNDRED", 48, 22, 0x2A2A2E, 0x4A4A50, 6, 12, 36, 4, DETAIL_SLOT, 0xC83030,
     {0x3A0A2A, 0xF86A4A, 0x8A2A4A, 0x6A6A2A, 0x44441A, 0xF8C030, SCENE_ATARI}},
    {"INTELLIVISION", 52, 22, 0xC8A050, 0x3A2A1A, 6, 3, 30, 4, DETAIL_WOOD, 0x6A4020,
     {0x2A3A1A, 0xC8B860, 0x5A7A3A, 0x8A6A2A, 0x5A441A, 0xE8C050, SCENE_ATARI}},
    {"COLECO", 50, 22, 0x2A2A2E, 0x8A8A94, 6, 12, 38, 4, DETAIL_SLOT, 0x40C8E8,
     {0x0A0A2A, 0x8A4AC8, 0x3A2A6A, 0x2A6A4A, 0x1A4430, 0x40C8E8, SCENE_ATARI}},
    {"ODYSSEY", 50, 22, 0x2A2A2E, 0xA8A8B0, 6, 12, 38, 4, DETAIL_SLOT, 0xE8E8F0,
     {0x0A0A0A, 0x3A3AAA, 0x2A2A6A, 0x4A4A4A, 0x2A2A2A, 0xE8E8F0, SCENE_ATARI}},
    {"VIDEOPAC", 50, 22, 0x4A4A54, 0x2A2A30, 6, 12, 38, 4, DETAIL_SLOT, 0x8AE8FF,
     {0x0A1A0A, 0x3AAA6A, 0x2A6A3A, 0x4A4A5A, 0x2A2A3A, 0x8AE8FF, SCENE_ATARI}},
    {"FAIRCHILD", 52, 22, 0x2A2422, 0xB8B8C0, 6, 3, 26, 4, DETAIL_WOOD, 0x8A5A2E,
     {0x2A1A0A, 0xE8B868, 0x8A5A2A, 0x6A8A3A, 0x445A24, 0xF8E070, SCENE_ATARI}},
    {"SEGASGONE", 46, 22, 0x343438, 0xC0C0C8, 6, 12, 34, 4, DETAIL_SLOT, 0xD03030,
     {0x0A2A4A, 0x58C8E8, 0x2A6A8A, 0x8A5A3A, 0x5A3A24, 0xE04040, SCENE_ATARI}},
    {"GAMETANK", 40, 24, 0x4A70C0, 0x2A2A30, 6, 13, 28, 5, DETAIL_SLOT, 0xF2C230,
     {0x101848, 0x58A0F0, 0x3A58A0, 0x5A5A6A, 0x3A3A48, 0xF2C230, SCENE_ATARI}},
    {"VECTREX", 30, 40, 0x2A2A2E, 0x0E1418, 4, 4, 22, 26, DETAIL_MONITOR, 0x9CF0FF,
     {0x000000, 0x06060E, 0x9CF0FF, 0x000000, 0x0A1A20, 0x9CF0FF, SCENE_VECTOR}},

    /* ---- home computers ---- */
    {"COMMODORE", 52, 22, 0x8A7A60, 0x4A3A2A, 4, 8, 44, 11, DETAIL_KEYS, 0xC8BCA0,
     {0x40318D, 0x7869C4, 0x6C5EB5, 0x352879, 0x241A58, 0xB8C76F, SCENE_COMPUTER}},
    {"VIC20", 52, 22, 0xE8E0D0, 0x5A4A3A, 4, 8, 44, 11, DETAIL_KEYS, 0xD8C8A8,
     {0x66D8F0, 0xE8F8F8, 0x2A9AB0, 0x6A3A8A, 0x4A2A6A, 0xF8F060, SCENE_COMPUTER}},
    {"ZXS", 50, 20, 0x2A2A2E, 0x3A3A44, 4, 6, 42, 11, DETAIL_KEYS, 0x9A9AA8,
     {0x000000, 0x0000C8, 0x00C800, 0xC80000, 0x800000, 0xFFFF00, SCENE_COMPUTER}},
    {"CPC", 54, 22, 0x2A2A30, 0x3A3A44, 4, 8, 46, 11, DETAIL_KEYS, 0x6A9AD8,
     {0x000080, 0x0080FF, 0x00C0C0, 0xC0C000, 0x808000, 0xFFFF80, SCENE_COMPUTER}},
    {"MSX", 52, 22, 0x3A3A44, 0x2A2A30, 4, 8, 44, 11, DETAIL_KEYS, 0xC8C8D0,
     {0x2020A8, 0x5A5AE8, 0x20A848, 0xB86030, 0x803818, 0x60D8F8, SCENE_COMPUTER}},
    {"AMIGA", 54, 22, 0xE8E4D8, 0xC8C2B0, 4, 8, 46, 11, DETAIL_KEYS, 0x8A8474,
     {0x0A1A5A, 0xF07A2A, 0x3A4A9A, 0x6A6A7A, 0x4A4A58, 0xF8A040, SCENE_COMPUTER}},
    {"DOS", 40, 34, 0xD8D0B8, 0x101418, 5, 4, 30, 20, DETAIL_MONITOR, 0x40C040,
     {0x000000, 0x0A0A2A, 0x00A8A8, 0xA800A8, 0x540054, 0x54FCFC, SCENE_COMPUTER}},
    {"SCUMMVM", 40, 34, 0x8A6AC8, 0x1A1030, 5, 4, 30, 20, DETAIL_MONITOR, 0xF8C070,
     {0x1A1040, 0xC86A8A, 0x3A2A6A, 0x5A4A3A, 0x3A2A24, 0xF8C070, SCENE_COMPUTER}},

    /* ---- fantasy consoles and ports ---- */
    {"PICO", 34, 32, 0x1D2B53, 0xFF004D, 5, 9, 24, 16, DETAIL_CART, 0x29ADFF,
     {0x1D2B53, 0x29ADFF, 0x00E436, 0xAB5236, 0x5F574F, 0xFF004D, SCENE_FANTASY}},
    {"TIC", 34, 32, 0x333C57, 0x41A6F6, 5, 9, 24, 16, DETAIL_CART, 0xFFCD75,
     {0x1A1C2C, 0x3B5DC9, 0x38B764, 0x5D275D, 0x333C57, 0xFFCD75, SCENE_FANTASY}},
    {"PORTS", 34, 32, 0x4E8A5A, 0xF2F2E0, 5, 9, 24, 16, DETAIL_CART, 0x3A6A44,
     {0x7AC8A0, 0xE8FFF0, 0x5AA87A, 0x8A7A5A, 0x6A5A40, 0x40C080, SCENE_PLAIN}},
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

static unsigned name_hash(const char *s)
{
    unsigned h = 2166136261u;
    for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
    return h;
}

/* A console folder we don't know (a user's own, or one added to Onion
 * later): a plain box whose colours come from its name, so it's stable. */
static const Head *unknown_head(const char *id)
{
    static const Color bodies[] = {0xE07A30, 0x3C8CD8, 0x5AAA5A, 0xC85A9A, 0xD8B040, 0x7A6AD0, 0x4AB0A8, 0xD84A4A};
    static const Color skies[] = {0x80C0E8, 0xF0A8C0, 0x98D8B0, 0xC0A8F0, 0xF8C890, 0x90D0F0, 0xB8E090, 0xF0B0A0};
    static Head cache[16];
    static char ids[16][32];
    static int used;
    for (int i = 0; i < used; i++) if (!strcmp(ids[i], id)) return &cache[i];
    int slot = used < 16 ? used++ : 15;
    snprintf(ids[slot], sizeof ids[slot], "%s", id);
    unsigned h = name_hash(id);
    Head *hd = &cache[slot];
    *hd = DEFAULT_HEAD;
    hd->id = ids[slot];
    hd->body = bodies[h % 8u];
    hd->theme.sky_top = skies[(h >> 4) % 8u];
    hd->theme.hills = mix(DEFAULT_HEAD.theme.hills, hd->body, 0.35f);
    hd->theme.accent = hd->body;
    return hd;
}

static const Head *head_for(const char *id)
{
    if (!strcmp(id, "HUB")) return &HUB_HEAD;
    if (!strcmp(id, "MMP")) return &PLAYER_HEAD;
    if (!strcmp(id, "PS")) id = "PSX"; /* older fake cards */
    for (size_t i = 0; i < sizeof HEADS / sizeof HEADS[0]; i++) {
        if (!strcmp(HEADS[i].id, id)) return &HEADS[i];
    }
    return unknown_head(id);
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
    if (h->detail == DETAIL_SIDE) {
        int cx = x + (int)(6 * kx), cy = y + hh / 2;
        draw_rect(cx - 4, cy - 1, 9, 3, h->detail_color);
        draw_rect(cx - 1, cy - 4, 3, 9, h->detail_color);
        fill_ellipse(x + w - (int)(6 * kx), cy - 3, 2, 2, h->detail_color);
        fill_ellipse(x + w - (int)(10 * kx), cy + 2, 2, 2, h->detail_color);
    }
    if (h->detail == DETAIL_WOOD) {
        int wy = y + hh / 2 - 1, wh = hh - (hh / 2 - 1) - 3;
        Color grain = darker(h->detail_color, 0.25f);
        draw_rect(x + 1, wy, w - 2, wh, h->detail_color);
        draw_rect(x + 1, wy, w - 2, 1, OUTLINE);
        draw_rect(x + 4, wy + 3, w / 2, 1, grain);
        draw_rect(x + w / 3, wy + wh - 3, w / 2, 1, grain);
        for (int i = 0; i < 3; i++) draw_rect(x + w - (int)((10 + i * 5) * kx), y + 4, 2, wy - y - 6, darker(h->body, 0.4f));
    }
    if (h->detail == DETAIL_MONITOR) {
        fill_ellipse(x + w - (int)(6 * kx), y + hh - (int)(5 * ky), 1, 1, h->detail_color);
        for (int i = 0; i < 3; i++) draw_rect(x + (int)(5 * kx), y + hh - (int)((7 - i * 2) * ky), (int)(10 * kx), 1, darker(h->body, 0.3f));
    }
    if (h->detail == DETAIL_CART) {
        for (int i = 0; i < 3; i++) draw_rect(x + (int)(8 * kx), y + (int)((3 + i * 2) * ky) + 2, w - (int)(16 * kx), 1, darker(h->body, 0.3f));
        draw_rect(x + (int)(7 * kx), y + hh - 3, w - (int)(14 * kx), 2, h->detail_color);
    }

    /* The face: on the screen if it's big enough, otherwise on the head. */
    int sx = x + (int)(h->sx * kx), sy = y + (int)(h->sy * ky);
    int sw = (int)(h->sw * kx), sh = (int)(h->sh * ky);
    bool face_on_screen = h->sh >= 10;
    fill_round_rect(sx, sy, sw, sh, 2, h->screen);
    if (h->detail == DETAIL_CLAM) {
        int hy = y + hh / 2;
        draw_rect(x + 1, hy - 1, w - 2, 2, h->detail_color);
        fill_round_rect(sx, hy + (sy - y), sw, sh, 2, darker(h->screen, 0.2f));
    }
    if (h->detail == DETAIL_VISOR) draw_rect(sx + sw / 2 - 2, sy, 4, sh, h->body);
    if (h->detail == DETAIL_KEYS) {
        int step = (int)(4 * kx) < 4 ? 4 : (int)(4 * kx), rows = sh / 3;
        for (int r = 0; r < rows; r++) {
            for (int kx0 = sx + 2 + (r % 2) * step / 2; kx0 + 3 <= sx + sw - 2; kx0 += step)
                draw_rect(kx0, sy + 1 + r * 3 + (sh - rows * 3) / 2, step - 1, 2, h->detail_color);
        }
        return;
    }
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
