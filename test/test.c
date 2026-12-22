/* FunyunOS tests. Run with: make test
 *
 * Runs the real game code (everything except main.c and the SDL layer)
 * against the fake SD card in test/sdcard, with a stand-in screen
 * (platform_stub.c). Prints each failure and exits with 1 if any failed.
 *
 * What it checks:
 *   - reading the card: consoles, games, names, recents in Onion's three
 *     path forms, favorites, play time
 *   - the launch line and the recents entry FunyunOS writes for Onion
 *   - the Apps icon: a file per colour choice, rewritten only when it changes
 *   - search: matches and their order
 *   - every level: each game and door can be reached and picked, every game
 *     is in exactly one place, and running end to end doesn't crash */
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "../src/sprites.h"
#include "../src/appicon.h"
#include "../src/character.h"
#include "../src/launch.h"
#include "../src/desk.h"
#include "../src/level.h"
#include "../src/library.h"
#include "../src/search.h"
#include "../src/tuning.h"
#include "platform_stub.h"

#define CARD "test/sdcard"

static int checks, fails;

#define CHECK(cond, ...)                                       \
    do {                                                       \
        checks++;                                              \
        if (!(cond)) {                                         \
            fails++;                                           \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);        \
            printf(__VA_ARGS__);                               \
            printf("\n");                                      \
        }                                                      \
    } while (0)

static bool ends_with(const char *s, const char *end)
{
    size_t a = strlen(s), b = strlen(end);
    return a >= b && !strcmp(s + a - b, end);
}

static bool contains_nocase(const char *s, const char *part)
{
    size_t n = strlen(part);
    for (; *s; s++) {
        size_t i = 0;
        while (i < n && s[i] && tolower((unsigned char)s[i]) == tolower((unsigned char)part[i])) i++;
        if (i == n) return true;
    }
    return false;
}

/* ---- reading the card ------------------------------------------------------ */

static void test_library(const Library *lib)
{
    CHECK(lib->count == 56, "56 consoles on the fake card, got %d", lib->count);
    CHECK(lib->games == 1456, "1456 games on the fake card, got %d", lib->games);
    CHECK(lib->recent_count == MAX_RECENTS, "%d recents, got %d", MAX_RECENTS, lib->recent_count);
    for (int i = 0; i < lib->recent_count; i++) {
        /* the second and third use Onion's "Emu/<id>/../.." and "launch.sh:rom" forms */
        CHECK(lib->recents[i].console >= 0 && lib->recents[i].game >= 0,
              "recent %d (%s) found in the library", i, lib->recents[i].rompath);
    }
    CHECK(lib->favorite_count == 9, "9 favorites, got %d", lib->favorite_count);
    for (int i = 0; i < lib->favorite_count; i++)
        CHECK(lib->favorites[i].console >= 0, "favorite %d (%s) found", i, lib->favorites[i].rompath);
    CHECK(lib->has_play_data, "play activity database read");
    CHECK(lib->played == 240, "240 games played, got %d", lib->played);
    CHECK(lib->most_console >= 0 && lib->most_game >= 0, "a most played game");

    int favs = 0;
    for (int c = 0; c < lib->count; c++) {
        const Console *con = &lib->consoles[c];
        CHECK(con->count > 0, "%s has games", con->id);
        CHECK(con->name[0] && con->label[0], "%s has a name and label", con->id);
        CHECK(con->launch && ends_with(con->launch, "/launch.sh"), "%s launch.sh path", con->id);
        for (int g = 0; g < con->count; g++) {
            const Game *gm = &con->games[g];
            favs += gm->favorite != 0;
            CHECK(gm->name && gm->name[0], "%s game %d has a name", con->id, g);
            CHECK(!ends_with(gm->name, ")") && !ends_with(gm->name, "]"),
                  "region tags dropped from \"%s\"", gm->name);
            const char *dot = strrchr(gm->path, '.');
            CHECK(!dot || !ends_with(gm->name, dot), "extension dropped from \"%s\"", gm->name);
            CHECK(!strncmp(gm->path, CARD "/Roms/", strlen(CARD "/Roms/")), "ROM under Roms/: %s", gm->path);
            CHECK(gm->img && ends_with(gm->img, ".png"), "box art path for %s", gm->name);
            if (g > 0) {
                CHECK(strcasecmp(con->games[g - 1].name, gm->name) <= 0, "%s sorted: \"%s\" before \"%s\"",
                      con->id, con->games[g - 1].name, gm->name);
            }
            CHECK(gm->play_time == 0 || gm->sessions > 0, "%s has sessions with its play time", gm->name);
            CHECK((gm->play_time > 0) == (gm->rank > 0), "%s ranked only when played", gm->name);
        }
    }
    CHECK(favs == 9, "9 games marked favorite, got %d", favs);

    /* arcade names come from miyoogamelist.xml, not the short file names */
    int arcade = library_find_console(lib, "ARCADE");
    CHECK(arcade >= 0, "ARCADE console found");
    if (arcade >= 0) CHECK(strchr(lib->consoles[arcade].games[0].name, ' ') != NULL,
                           "arcade name from the game list: \"%s\"", lib->consoles[arcade].games[0].name);
    /* Onion's PlayStation folder is Emu/PSX with ROMs in Roms/PS */
    int psx = library_find_console(lib, "PSX");
    CHECK(psx >= 0 && strstr(lib->consoles[psx].games[0].path, "/Roms/PS/"), "PSX games in Roms/PS");
}

/* ---- the launch line --------------------------------------------------------- */

static void test_launch(void)
{
    Console c = {0};
    snprintf(c.id, sizeof c.id, "GBA");
    c.launch = "/mnt/SDCARD/Emu/GBA/launch.sh";
    Game g = {0};
    g.name = "Crimson \"Knight\" II";
    g.path = "/mnt/SDCARD/Roms/GBA/Crimson Knight II (USA).gba";
    g.img = "/mnt/SDCARD/Roms/GBA/Imgs/Crimson Knight II (USA).png"; /* doesn't exist here */

    char out[2048];
    launch_command(&c, &g, out, sizeof out);
    CHECK(!strcmp(out, "LD_PRELOAD=/mnt/SDCARD/miyoo/app/../lib/libpadsp.so "
                       "\"/mnt/SDCARD/Emu/GBA/launch.sh\" \"/mnt/SDCARD/Roms/GBA/Crimson Knight II (USA).gba\""),
          "launch line: %s", out);

    launch_recent_entry(&c, &g, out, sizeof out);
    CHECK(!strcmp(out, "{\"label\":\"Crimson \\\"Knight\\\" II\","
                       "\"rompath\":\"/mnt/SDCARD/Emu/GBA/../../Roms/GBA/Crimson Knight II (USA).gba\","
                       "\"launch\":\"/mnt/SDCARD/Emu/GBA/launch.sh\",\"type\":5}"),
          "recents entry: %s", out);
    CHECK(!strchr(out, '\n'), "recents entry is one line");
}

/* ---- search ------------------------------------------------------------------ */

static void test_search(const Library *lib)
{
    Search s;
    search_open(&s, lib, -1);
    search_set_query(&s, "dragon");
    CHECK(s.hit_count > 0, "\"dragon\" finds games");
    CHECK(s.total >= s.hit_count, "total counts every match");
    bool any_starts = false;
    for (int c = 0; c < lib->count; c++)
        for (int g = 0; g < lib->consoles[c].count; g++)
            if (!strncasecmp(lib->consoles[c].games[g].name, "dragon", 6)) any_starts = true;
    for (int i = 0; i < s.hit_count; i++) {
        const char *name = lib->consoles[s.hits[i].console].games[s.hits[i].game].name;
        CHECK(contains_nocase(name, "dragon"), "hit \"%s\" contains the query", name);
        if (i > 0) CHECK(s.hits[i - 1].score >= s.hits[i].score, "hits best first");
    }
    if (any_starts && s.hit_count > 0) {
        const char *first = lib->consoles[s.hits[0].console].games[s.hits[0].game].name;
        CHECK(!strncasecmp(first, "dragon", 6), "a name starting with the query comes first, got \"%s\"", first);
    }
    search_set_query(&s, "qqzzxxjj");
    CHECK(s.hit_count == 0 && s.total == 0, "nonsense finds nothing");
    search_close(&s);
}

/* ---- playing the levels -------------------------------------------------------- */

static unsigned prev_held;

/* One frame at 60 a second with these buttons held (bit n = Button n). */
static Action step(Level *lv, unsigned held)
{
    Input in;
    memset(&in, 0, sizeof in);
    for (int b = 0; b < BTN_COUNT; b++) {
        in.held[b] = held >> b & 1;
        in.pressed[b] = in.held[b] && !(prev_held >> b & 1);
        in.released[b] = !in.held[b] && (prev_held >> b & 1);
    }
    prev_held = held;
    Action a = level_update(lv, &in, 1.0f / 60);
    level_draw(lv);
    stub_now += 1.0 / 60;
    return a;
}

/* Stand at a spot, press Up, and wait for what it does. */
static Action go_into(Level *lv, int spot)
{
    level_stand_at(lv, spot);
    for (int i = 0; i < 20; i++) step(lv, 0);
    if (lv->focus != spot) return (Action){ACT_NONE, -100 - lv->focus};
    Action a = step(lv, 1u << BTN_UP);
    for (int i = 0; i < 240 && a.kind == ACT_NONE; i++) a = step(lv, 0);
    return a;
}

static int levels_played, games_picked, doors_used;

/* Every game and door in this level works; counts its games per console. */
static void play_level(Level *lv, const char *what, int *seen, int seen_console)
{
    levels_played++;
    long rects_before = stub_rects;
    /* run to the right end and back */
    for (int i = 0; i < 60 * 30 && lv->player.x < lv->width - 200; i++) step(lv, 1u << BTN_RIGHT);
    CHECK(lv->player.x >= lv->width - 400, "%s: ran to the end (x %.0f of %d)", what, lv->player.x, lv->width);
    for (int i = 0; i < 60 * 30 && lv->player.x > 300; i++) step(lv, 1u << BTN_LEFT);
    for (int i = 0; i < 30; i++) step(lv, 0);
    CHECK(stub_rects > rects_before, "%s: drew something", what);

    for (int i = 0; i < lv->spot_count; i++) {
        const Spot *s = &lv->spots[i];
        if (s->kind == SPOT_GAME) {
            if (seen && s->console == seen_console) seen[s->game]++;
            Action a = go_into(lv, i);
            CHECK(a.kind == ACT_PLAY && a.spot == i, "%s: picking game spot %d (%s) gave action %d spot %d",
                  what, i, lv->lib->consoles[s->console].games[s->game].name, a.kind, a.spot);
            games_picked++;
            lv->exit_t = -1; /* the level stays open in the test */
        } else if (s->kind == SPOT_DOOR) {
            Action a = go_into(lv, i);
            CHECK(a.kind == ACT_DOOR && a.spot == i, "%s: door %d (%s) gave action %d spot %d",
                  what, i, s->label, a.kind, a.spot);
            doors_used++;
            lv->exit_t = -1;
        }
    }
}

static void test_levels(const Library *lib)
{
    Level lv;
    level_build_hub(&lv, lib);
    CHECK(lv.spot_count > lib->count, "hub has a door per console and more");
    for (int c = 0; c < lib->count; c++)
        CHECK(level_find_door(&lv, c, NULL) >= 0, "hub door for %s", lib->consoles[c].id);
    play_level(&lv, "hub", NULL, -1);
    level_free(&lv);

    level_build_favorites(&lv, lib, -1);
    int fav_games = 0;
    for (int i = 0; i < lv.spot_count; i++) fav_games += lv.spots[i].kind == SPOT_GAME;
    CHECK(fav_games == lib->favorite_count, "favorites room has %d games, got %d", lib->favorite_count, fav_games);
    play_level(&lv, "favorites", NULL, -1);
    level_free(&lv);

    /* each console's own room: only its favorites, and they add up */
    int in_rooms = 0;
    for (int c = 0; c < lib->count; c++) {
        level_build_favorites(&lv, lib, c);
        for (int i = 0; i < lv.spot_count; i++) {
            if (lv.spots[i].kind != SPOT_GAME) continue;
            CHECK(lv.spots[i].console == c, "%s favorites has another console's game", lib->consoles[c].id);
            in_rooms++;
        }
        if (lib->consoles[c].count) play_level(&lv, "console favorites", NULL, -1);
        level_free(&lv);
        level_build_world(&lv, lib, c, NULL);
        CHECK(level_find_door(&lv, -1, NULL) >= 0, "%s world has a favorites chest", lib->consoles[c].id);
        level_free(&lv);
    }
    CHECK(in_rooms == lib->favorite_count, "console rooms hold %d favorites of %d", in_rooms, lib->favorite_count);

    for (int c = 0; c < lib->count; c++) {
        const Console *con = &lib->consoles[c];
        int *seen = calloc((size_t)con->count, sizeof *seen);
        char what[128];
        snprintf(what, sizeof what, "%s world", con->id);
        level_build_world(&lv, lib, c, NULL);
        /* the folders behind its doors */
        char *folders[64];
        int nf = 0;
        for (int i = 0; i < lv.spot_count && nf < 64; i++)
            if (lv.spots[i].kind == SPOT_DOOR && lv.spots[i].folder) folders[nf++] = strdup(lv.spots[i].folder);
        play_level(&lv, what, seen, c);
        level_free(&lv);
        for (int k = 0; k < nf; k++) {
            snprintf(what, sizeof what, "%s cave \"%s\"", con->id, folders[k]);
            level_build_world(&lv, lib, c, folders[k]);
            play_level(&lv, what, seen, c);
            level_free(&lv);
            free(folders[k]);
        }
        for (int g = 0; g < con->count; g++)
            CHECK(seen[g] == 1, "%s \"%s\" is in exactly one place, found %d", con->id, con->games[g].name, seen[g]);
        free(seen);
    }
}

/* The character in your colours: white and red are the drawings as made. */
/* The cassette player on the desk: a double jump from the ground reaches it, landing
 * on a button presses that one once, and walking along them presses nothing. */
static void test_player_buttons(const Library *lib)
{
    Level lv;
    level_build_hub(&lv, lib);
    Player *p = &lv.player;
    const int gap = DESK_PLAYER_HALF * 2 / DESK_PLAYER_BUTTONS;
    for (int b = 0; b < DESK_PLAYER_BUTTONS; b++) {
        p->x = (float)(DESK_PLAYER_X - DESK_PLAYER_HALF + gap * b + gap / 2);
        p->y = GROUND_Y;
        p->vx = p->vy = 0;
        p->on_ground = true;
        int presses = 0, which = -1;
        for (int i = 0; i < 90; i++) {
            Action a = step(&lv, i < 22 || (i > 23 && i < 50) ? 1u << BTN_A : 0); /* a double jump */
            if (a.kind == ACT_PLAYER) { presses++; which = a.spot; }
        }
        CHECK(presses == 1 && which == b, "button %d: pressed %d times, last %d", b, presses, which);
        CHECK(fabsf(p->y - DESK_PLAYER_TOP) < 1, "button %d: stands at %.0f", b, p->y);
    }
    p->x = (float)(DESK_PLAYER_X - DESK_PLAYER_HALF + 10);
    int walked = 0;
    for (int i = 0; i < 25; i++) walked += step(&lv, 1u << BTN_RIGHT).kind == ACT_PLAYER;
    CHECK(walked == 0, "walking pressed %d buttons", walked);
    p->x = DESK_PLAYER_X;
    p->y = 100;
    p->vx = p->vy = 0;
    p->on_ground = false;
    int fell = 0;
    for (int i = 0; i < 90; i++) fell += step(&lv, 0).kind == ACT_PLAYER;
    CHECK(fell == 0 && fabsf(p->y - DESK_PLAYER_TOP) < 1, "falling on it pressed %d buttons, y %.0f", fell, p->y);
    p->x = DESK_CHEST_X; /* and one gets you onto the chest */
    p->y = GROUND_Y;
    p->on_ground = true;
    for (int i = 0; i < 110; i++) step(&lv, i < 22 || (i > 23 && i < 50) ? 1u << BTN_A : 0);
    CHECK(fabsf(p->y - DESK_CHEST_TOP) < 1, "on the chest at %.0f", p->y);
    level_free(&lv);
}

/* The consoles in an order you chose: recents, favorites and the most played
 * game still belong to the same consoles. Unnamed ones follow, A to Z. */
static void test_order(Library *lib)
{
    char recent[MAX_RECENTS][32], fav[MAX_FAVORITES][32], most[32], first[32];
    for (int i = 0; i < lib->recent_count; i++) strcpy(recent[i], lib->consoles[lib->recents[i].console].id);
    for (int i = 0; i < lib->favorite_count; i++) strcpy(fav[i], lib->consoles[lib->favorites[i].console].id);
    strcpy(most, lib->consoles[lib->most_console].id);
    strcpy(first, lib->consoles[0].id);
    library_order(lib, "MD/NOT_THERE/GBA/GB");
    CHECK(!strcmp(lib->consoles[0].id, "MD") && !strcmp(lib->consoles[1].id, "GBA") && !strcmp(lib->consoles[2].id, "GB"),
          "order is %s %s %s", lib->consoles[0].id, lib->consoles[1].id, lib->consoles[2].id);
    for (int i = 4; i < lib->count; i++)
        CHECK(strcasecmp(lib->consoles[i - 1].name, lib->consoles[i].name) <= 0, "the rest is A to Z at %d", i);
    for (int i = 0; i < lib->recent_count; i++)
        CHECK(!strcmp(recent[i], lib->consoles[lib->recents[i].console].id), "recent %d moved console", i);
    for (int i = 0; i < lib->favorite_count; i++)
        CHECK(!strcmp(fav[i], lib->consoles[lib->favorites[i].console].id), "favorite %d moved console", i);
    CHECK(!strcmp(most, lib->consoles[lib->most_console].id), "the most played game moved console");
    library_order(lib, "");
    CHECK(!strcmp(first, lib->consoles[0].id), "back to A to Z");
}

/* A card with one console: every game, pipe and folder is on the desk. */
static void test_one_console(const Library *lib, const char *id)
{
    int c = library_find_console(lib, id);
    CHECK(c >= 0, "%s is on the fake card", id);
    if (c < 0) return;
    Library one = *lib;
    one.consoles = &lib->consoles[c];
    one.count = 1;
    one.games = one.consoles->count;
    one.most_console = -1;
    for (int i = 0; i < one.recent_count; i++) one.recents[i].console = one.recents[i].console == c ? 0 : -1;
    for (int i = 0; i < one.favorite_count; i++) one.favorites[i].console = one.favorites[i].console == c ? 0 : -1;
    int *seen = calloc((size_t)one.games, sizeof *seen);
    char what[128], *folders[64];
    int nf = 0;
    Level lv;
    level_build_hub(&lv, &one);
    CHECK(level_find_door(&lv, 0, NULL) < 0, "%s alone: no cartridge", id);
    for (int i = 0; i < lv.spot_count && nf < 64; i++)
        if (lv.spots[i].kind == SPOT_DOOR && lv.spots[i].folder) folders[nf++] = strdup(lv.spots[i].folder);
    snprintf(what, sizeof what, "%s alone", id);
    play_level(&lv, what, seen, 0);
    for (int i = 0; i < one.recent_count; i++) /* these are on the pile as well */
        if (one.recents[i].console == 0) seen[one.recents[i].game]--;
    level_free(&lv);
    for (int k = 0; k < nf; k++) {
        level_build_world(&lv, &one, 0, folders[k]);
        for (int i = 0; i < lv.spot_count; i++) CHECK(lv.spots[i].kind != SPOT_UP, "one way back from %s", folders[k]);
        play_level(&lv, folders[k], seen, 0);
        level_free(&lv);
        free(folders[k]);
    }
    for (int g = 0; g < one.games; g++) CHECK(seen[g] == 1, "%s alone: \"%s\" is in %d places", id, one.consoles->games[g].name, seen[g]);
    free(seen);
}

static void test_colours(void)
{
    character_set_look(LOOK_WHITE, LOOK_RED);
    for (int i = 0; i < SPRITE_COLOURS; i++)
        CHECK(character_color(i) == sprite_palette[i], "colour %d is %06X, drawn %06X", i,
              (unsigned)character_color(i), (unsigned)sprite_palette[i]);
    CHECK(!strcmp(LOOK_LIST[LOOK_WHITE].name, "White") && !strcmp(LOOK_LIST[LOOK_RED].name, "Red"),
          "the default colours are white and red");
    for (int i = 0; i < LOOK_COLOURS; i++)
        CHECK(look_colour(LOOK_LIST[i].name, -1) == i, "%s is found by name", LOOK_LIST[i].name);
    CHECK(look_colour("nonsense", 3) == 3, "an unknown colour name");
    character_set_look(look_colour("Blue", 0), look_colour("Green", 0));
    for (int i = 0; i < SPRITE_COLOURS; i++) {
        SpriteRole r = sprite_roles[i];
        if (r.role == ROLE_FIXED) CHECK(character_color(i) == sprite_palette[i], "colour %d changed", i);
        if (r.role == ROLE_CAP && !r.tint) CHECK(character_color(i) == 0x4CAF58, "green cap");
        if (r.role == ROLE_SHELL && !r.tint) CHECK(character_color(i) == 0x4C8CE0, "blue shell");
    }
    character_set_look(LOOK_WHITE, LOOK_RED);
}

/* Leaves build/icon-default.png and build/icon-blue-green.png to look at. */
static void test_icon(void)
{
    const char *path = "build/icon-default.png", *other = "build/icon-blue-green.png";
    static unsigned char a[32768], b[32768];
    remove(path);
    remove(other);
    character_set_look(LOOK_WHITE, LOOK_RED);
    CHECK(appicon_update(path), "icon written");
    character_set_look(look_colour("Blue", 0), look_colour("Green", 0));
    CHECK(appicon_update(other), "blue and green icon written");
    FILE *f = fopen(path, "rb"), *g = fopen(other, "rb");
    size_t n = f ? fread(a, 1, sizeof a, f) : 0, m = g ? fread(b, 1, sizeof b, g) : 0;
    if (f) fclose(f);
    if (g) fclose(g);
    CHECK(n > 0 && n == m, "both icons are the same size, got %zu and %zu", n, m);
    CHECK(memcmp(a, b, sizeof a) != 0, "the icon changes with the colours");
    /* already right: the file is left alone */
    struct stat before, after;
    CHECK(!stat(other, &before) && appicon_update(other) && !stat(other, &after) && before.st_ino == after.st_ino,
          "an icon that already matches isn't written again");
    CHECK(!appicon_update("build/no-such-folder/icon.png"), "a folder that isn't there is reported");
    character_set_look(LOOK_WHITE, LOOK_RED);
}

int main(void)
{
    Library lib;
    library_load(&lib, CARD);
    if (lib.count == 0) {
        printf("No consoles found in %s. Build the fake card first: make sdcard\n", CARD);
        return 1;
    }
    test_library(&lib);
    test_launch();
    test_colours();
    test_icon();
    test_search(&lib);
    test_player_buttons(&lib);
    test_order(&lib);
    test_one_console(&lib, "GB");
    test_one_console(&lib, "ARCADE");
    test_one_console(&lib, "PICO");
    test_levels(&lib);
    library_free(&lib);

    printf("%d levels played, %d games picked, %d doors used\n", levels_played, games_picked, doors_used);
    printf("%d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
