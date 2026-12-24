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
#include <sys/time.h>
#include <unistd.h>

#include "../src/sprites.h"
#include "../src/appicon.h"
#include "../src/character.h"
#include "../src/clock.h"
#include "../src/launch.h"
#include "../src/desk.h"
#include "../src/level.h"
#include "../src/library.h"
#include "../src/search.h"
#include "../src/tuning.h"
#include "../src/update.h"
#include "../src/wifi.h"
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

/* Switching rooms in Setup loads nothing by itself: the pictures come in the
 * background, and switching again halfway leaves no job behind. */
static void test_room_loading(void)
{
    int before = stub_jobs;
    for (int n = 0; n < 6; n++) {
        desk_set_room(desk_room == ROOM_RETRO ? ROOM_MODERN : ROOM_RETRO);
        CHECK(stub_jobs == before, "a switch left %d jobs", stub_jobs - before);
        desk_name();
        desk_load_tick(0.1f);
        CHECK(stub_jobs == before, "it started loading straight after a switch");
        for (int i = 0; i < 12; i++) desk_load_tick(0.1f);
        CHECK(stub_jobs > before, "nothing loads in the background");
    }
    for (int i = 0; i < 200; i++) desk_load_tick(0.1f);
    CHECK(stub_jobs == before, "%d jobs never ended", stub_jobs - before);
    desk_set_room(ROOM_MODERN);
    for (int i = 0; i < 6; i++) desk_load_tick(0.1f);
    desk_search_button(100, 100); /* the desk is drawn before they're all there */
    CHECK(stub_jobs <= before + 2, "too many jobs waiting");
    desk_set_room(ROOM_RETRO);
    CHECK(stub_jobs == before, "%d jobs left over", stub_jobs - before);
}

/* Both rooms: every ledge on the desk holds you, and each recent game's
 * place can be jumped to from the ground or the one before it. */
static void test_rooms(const Library *lib)
{
    for (int room = 0; room < ROOMS; room++) {
        desk_set_room((Room)room);
        test_player_buttons(lib);
        Level lv;
        level_build_hub(&lv, lib);
        Player *p = &lv.player;
        const DeskStand *stand = desk_stands();
        DeskPlatform extra[DESK_EXTRAS_MAX];
        int extras = desk_extras(extra, DESK_EXTRAS_MAX);
        for (int i = 0; i < DESK_STANDS + extras; i++) {
            float x = i < DESK_STANDS ? stand[i].x : (extra[i - DESK_STANDS].x0 + extra[i - DESK_STANDS].x1) / 2;
            float y = i < DESK_STANDS ? stand[i].y : extra[i - DESK_STANDS].y;
            p->x = x;
            p->y = y - 6;
            p->vx = p->vy = 0;
            p->on_ground = false;
            for (int k = 0; k < 30; k++) step(&lv, 0);
            CHECK(fabsf(p->y - y) < 1, "room %s, ledge %d: stands at %.0f, not %.0f", ROOM_NAMES[room], i, p->y, y);
        }
        for (int i = 0; i < DESK_STANDS; i++) {
            float from = i ? stand[i - 1].y : GROUND_Y;
            p->x = stand[i].x;
            p->y = GROUND_Y;
            p->vx = p->vy = 0;
            p->on_ground = true;
            for (int k = 0; k < 110; k++) step(&lv, k < 22 || (k > 23 && k < 50) ? 1u << BTN_A : 0);
            CHECK(fabsf(p->y - stand[i].y) < 1, "room %s, place %d: a double jump ends at %.0f", ROOM_NAMES[room], i, p->y);
            if (room == ROOM_MODERN && i == DESK_TIMER_STAND) { /* landing there started the timer */
                CHECK(desk_timer_seconds() == 60, "the timer shows %d after a jump", desk_timer_seconds());
                desk_timer_tick(20.5f);
                CHECK(desk_timer_seconds() == 40, "the timer shows %d after 20.5 s", desk_timer_seconds());
                desk_timer_tick(50);
                desk_timer_tick(1);
                CHECK(desk_timer_seconds() == 0, "the timer stops at %d", desk_timer_seconds());
            } else {
                CHECK(desk_timer_seconds() == (room == ROOM_MODERN && i > DESK_TIMER_STAND ? 0 : 60), "place %d in %s moved the timer", i, ROOM_NAMES[room]);
            }
            CHECK(from - stand[i].y <= 100, "room %s, place %d is %.0f above the one before", ROOM_NAMES[room], i, from - stand[i].y);
        }
        /* The end of the desk: running stops him there, holding on or jumping takes
         * him over, and he drops back in at the start. */
        for (int jump = 0; jump < 2; jump++) {
            /* as after switching rooms in Setup: put back where he stood */
            player_place(p, (float)lv.edge - 200, GROUND_Y, lv.width);
            p->vx = p->vy = 0;
            p->on_ground = true;
            p->fell = false;
            int stopped = 0, frames = 0;
            for (; frames < 600 && !p->fell; frames++) {
                step(&lv, 1u << BTN_RIGHT | (jump && p->x > p->edge - 60 ? 1u << BTN_A : 0));
                if (p->on_ground && p->x == p->edge) stopped++;
            }
            CHECK(p->fell, "room %s: can't fall off the desk (%s)", ROOM_NAMES[room], jump ? "jumping" : "running");
            CHECK(jump || stopped > 10, "room %s: stopped at the edge for only %d frames", ROOM_NAMES[room], stopped);
            for (int k = 0; k < 180; k++) step(&lv, 0);
            CHECK(p->on_ground && fabsf(p->x - p->home_x) < 40, "room %s: back at %.0f, not %.0f", ROOM_NAMES[room], p->x, p->home_x);
        }
        level_free(&lv);
    }
    desk_set_room(ROOM_RETRO);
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

/* ---- the update check, with a stand-in for curl ---------------------------- */

#define UP "build/update-test"
#define SUM "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"

/* GitHub's answer about one release with one file. */
static char *release_json(const char *tag, const char *file, const char *digest, const char *size, const char *extra)
{
    static char s[4000];
    snprintf(s, sizeof s,
             "{\"url\":\"https://x\",\"author\":{\"login\":\"a\",\"ids\":[1,2,{\"n\":null}]},\"tag_name\":\"%s\",\"draft\":false,"
             "\"prerelease\":false,\"assets\":[{\"name\":\"other.txt\",\"size\":5},{\"name\":\"%s\",\"uploader\":{\"name\":\"no\"},"
             "\"size\":%s,\"digest\":\"%s\",\"browser_download_url\":\"https://github.com/a/b.zip\"},"
             "{\"name\":\"%s.sig\",\"size\":71,\"browser_download_url\":\"https://github.com/a/b.sig\"}],"
             "\"body\":\"Hi \\ud83d\\ude00there.\\r\\n\\r\\n## New\\r\\n\\r\\n* **One** `two` [three](https://x.y)\\r\\n- It\\u2019s caf\xc3\xa9 \xe2\x80\x94 ok\\r\\n\"%s}",
             tag, file, size, digest, file, extra);
    return s;
}

static void put_file(const char *path, const char *text)
{
    FILE *f = fopen(path, "w");
    if (f) { fputs(text, f); fclose(f); }
}

static bool file_is(const char *path, const char *text)
{
    char s[200] = "";
    FILE *f = fopen(path, "r");
    if (!f) return false;
    s[fread(s, 1, sizeof s - 1, f)] = 0;
    fclose(f);
    return !strcmp(s, text);
}

/* Did the last curl get this address? */
static bool asked(const char *end)
{
    char args[1000] = "";
    FILE *f = fopen(UP "/args", "r");
    if (!f) return false;
    args[fread(args, 1, sizeof args - 1, f)] = 0;
    fclose(f);
    return strstr(args, end) != NULL;
}

/* Runs one check to its end with a curl that exits with `result`, says `err`
 * and answers `http` with `body`. */
static UpdateState try_check(int result, const char *http, const char *err, const char *body)
{
    char s[600];
    put_file(UP "/body", body);
    snprintf(s, sizeof s, "#!/bin/sh\necho \"$*\" > %s/args\necho \"${LD_PRELOAD-none}\" > %s/preload\n"
             "while [ $# -gt 0 ]; do [ \"$1\" = -o ] && cp %s/body \"$2\"; shift; done\n"
             "printf '%s'\necho '%s' >&2\nexit %d\n", UP, UP, UP, http, err, result);
    put_file(UP "/curl", s);
    chmod(UP "/curl", 0755);
    update_check(3);
    for (int i = 0; i < 3000 && update_state() == UPDATE_CHECKING; i++) {
        usleep(10000);
        update_tick(0.01f, 3);
    }
    return update_state();
}

static void test_update(void)
{
    static const struct { const char *a, *b; int sign; } PAIRS[] = {
        {"0.10.0", "0.9.0", 1}, {"0.9.0", "0.10.0", -1}, {"v0.5.0", "0.5.0", 0}, {"1.0.0", "0.99.99", 1},
        {"0.3.1", "0.3.0", 1}, {"0.3.2", "0.3.10", -1},
    };
    for (size_t i = 0; i < sizeof PAIRS / sizeof *PAIRS; i++) {
        int d = update_compare(PAIRS[i].a, PAIRS[i].b);
        CHECK((d > 0) - (d < 0) == PAIRS[i].sign, "version %s against %s", PAIRS[i].a, PAIRS[i].b);
    }
    static const char *const BAD[] = {"", "v", "1", "1.2", "1.2.3.4", "1.2.3-beta", "1..3", "-1.2.3", " 1.2.3", "1.2.99999", "1.2.3;ls"};
    int v[3];
    for (size_t i = 0; i < sizeof BAD / sizeof *BAD; i++) CHECK(!update_parse_version(BAD[i], v), "\"%s\" isn't a version", BAD[i]);
    CHECK(update_parse_version(FUNYUN_VERSION, v), "VERSION holds a version");

    static UpdateRelease r;
    UpdateError why;
    const char *digest = "sha256:" SUM;
    CHECK(update_read_release(release_json("v99.1.0", "FunyunOS-99.1.0.zip", digest, "7000", ""), &r, &why), "a release is read");
    CHECK(!strcmp(r.version, "99.1.0") && r.size == 7000 && !strcmp(r.sha256, SUM) && !strcmp(r.url, "https://github.com/a/b.zip"),
          "version, size, sum and address");
    CHECK(!strcmp(r.notes, "Hi there.\n\nNew\n- One two three\n- It's caf - ok"), "notes are plain text, got \"%s\"", r.notes);
    CHECK(!update_read_release(release_json("v99.1.0", "Other.zip", digest, "7000", ""), &r, &why) && why == UPDATE_NOT_READY, "no zip yet");
    CHECK(!update_read_release(release_json("v99.1.0", "FunyunOS-99.1.0.zip", "sha256:12", "7000", ""), &r, &why) && why == UPDATE_NOT_READY, "short sum");
    char *nosig = strdup(release_json("v99.1.0", "FunyunOS-99.1.0.zip", digest, "7000", ""));
    memcpy(strstr(nosig, ".zip.sig"), ".zip.sum", 8);
    CHECK(!update_read_release(nosig, &r, &why) && why == UPDATE_NOT_READY, "no signature yet");
    free(nosig);
    CHECK(!update_read_release(release_json("v99.1.0", "FunyunOS-99.1.0.zip", digest, "0", ""), &r, &why), "empty zip");
    CHECK(!update_read_release(release_json("v99.1.0", "FunyunOS-99.1.0.zip", digest, "7000", ",\"prerelease\":true"), &r, &why), "a prerelease is ignored");
    CHECK(!update_read_release(release_json("v99.1.0", "FunyunOS-99.1.0.zip", digest, "7000", ",\"draft\":true"), &r, &why), "a draft is ignored");
    CHECK(!update_read_release(release_json("nightly", "FunyunOS-99.1.0.zip", digest, "7000", ""), &r, &why) && why == UPDATE_BAD_ANSWER, "a tag that isn't a version");
    /* cut off anywhere, it's refused and nothing is read past its end */
    char *whole = strdup(release_json("v99.1.0", "FunyunOS-99.1.0.zip", digest, "7000", ""));
    size_t len = strlen(whole);
    int taken = 0;
    for (size_t n = 0; n < len; n++) {
        char *cut = malloc(n + 1);
        memcpy(cut, whole, n);
        cut[n] = 0;
        taken += update_read_release(cut, &r, &why);
        free(cut);
    }
    CHECK(taken == 0, "%d cut off answers were taken", taken);

    mkdir("build", 0755);
    mkdir(UP, 0755);
    remove(UP "/update.txt");
    remove(UP "/testing.txt");
    remove(UP "/funyunos_checked");
    remove(UP "/curl");
    put_file(UP "/cacert.pem", "x");
    time_t now = time(NULL);
    update_test_setup(UP, UP, UP "/curl", now);
    update_start();
    CHECK(!update_available(), "nothing known at first");
    update_check(0);
    CHECK(update_state() == UPDATE_FAILED && update_error() == UPDATE_NO_WIFI, "no Wi-Fi");
    update_check(-1);
    CHECK(update_state() == UPDATE_FAILED && update_error() == UPDATE_NO_RADIO, "a Miyoo without Wi-Fi");
    for (int i = 0; i < 6000; i++) update_tick(0.1f, 0);
    CHECK(access(UP "/args", F_OK) || !remove(UP "/args"), "clean start");
    CHECK(update_error() == UPDATE_NO_RADIO, "with no Wi-Fi it never checks by itself");

    static const struct { int curl; const char *http, *err; UpdateError want; const char *what; } FAILS[] = {
        {6, "000", "Could not resolve host", UPDATE_NO_NETWORK, "no network"},
        {28, "000", "timed out", UPDATE_NO_NETWORK, "too slow"},
        {60, "000", "SSL certificate problem: certificate is not yet valid", UPDATE_BAD_DATE, "clock behind"},
        {60, "000", "SSL certificate problem: certificate has expired", UPDATE_BAD_DATE, "clock ahead"},
        {60, "000", "SSL certificate problem: self-signed certificate", UPDATE_UNSAFE, "bad certificate"},
        {77, "000", "error setting certificate file", UPDATE_BROKEN, "damaged certificate list"},
        {0, "403", "", UPDATE_BUSY, "GitHub's limit"},
        {0, "404", "", UPDATE_BAD_ANSWER, "no release"},
        {0, "200", "", UPDATE_BAD_ANSWER, "an answer that isn't a release"},
    };
    for (size_t i = 0; i < sizeof FAILS / sizeof *FAILS; i++) {
        UpdateState st = try_check(FAILS[i].curl, FAILS[i].http, FAILS[i].err, "<html>");
        CHECK(st == UPDATE_FAILED && update_error() == FAILS[i].want, "%s: state %d error %d", FAILS[i].what, st, update_error());
    }
    CHECK(access(UP "/update.txt", F_OK) && access(UP "/funyunos_checked", F_OK), "a failed check writes nothing down");
    update_test_setup(UP, UP, UP "/curl", 1737763200); /* Jan 25 2025, before this was built */
    CHECK(try_check(60, "000", "SSL certificate problem", "") == UPDATE_FAILED && update_error() == UPDATE_BAD_DATE, "an old date is blamed");
    remove(UP "/cacert.pem");
    CHECK(try_check(0, "200", "", whole) == UPDATE_FAILED && update_error() == UPDATE_BROKEN, "never asks without the certificate list");
    put_file(UP "/cacert.pem", "x");

    setenv("LD_PRELOAD", "", 1);
    update_test_setup(UP, UP, UP "/curl", now);
    CHECK(try_check(0, "200", "", whole) == UPDATE_NEWER, "a newer version");
    CHECK(update_available() && !strcmp(update_available(), "99.1.0"), "and it's announced");
    CHECK(file_is(UP "/update.txt", "99.1.0\n"), "and written down");
    CHECK(file_is(UP "/preload", "none\n"), "curl doesn't get the sound helper");
    unsetenv("LD_PRELOAD");
    char args[1000] = "";
    FILE *f = fopen(UP "/args", "r");
    if (f) { args[fread(args, 1, sizeof args - 1, f)] = 0; fclose(f); }
    CHECK(strstr(args, "--cacert " UP "/cacert.pem") && !strstr(args, "-k ") && !strstr(args, "insecure"), "certificates are checked: %s", args);
    CHECK(access(UP "/funyunos_update.json", F_OK), "nothing left behind");

    /* the next start knows without asking, and doesn't ask again until the Miyoo restarts */
    update_test_setup(UP, UP, UP "/curl", now);
    remove(UP "/args");
    update_start();
    CHECK(update_available() && !strcmp(update_available(), "99.1.0"), "remembered at the next start");
    for (int i = 0; i < 1000; i++) update_tick(0.1f, 3);
    CHECK(update_state() == UPDATE_IDLE && access(UP "/args", F_OK), "one check each time it's turned on");
    remove(UP "/funyunos_checked");
    update_start();
    for (int i = 0; i < 49; i++) update_tick(0.1f, 3);
    CHECK(update_state() == UPDATE_IDLE, "it waits before the first check");
    for (int i = 0; i < 3000 && update_state() != UPDATE_NEWER; i++) { update_tick(0.1f, 3); usleep(10000); }
    CHECK(update_state() == UPDATE_NEWER, "then checks by itself");

    /* downloading, with a stand-in for update.sh too */
    static const struct { int curl, script; UpdateState state; UpdateError error; const char *what; } GETS[] = {
        {0, 0, UPDATE_READY, 0, "a good download"},
        {23, 0, UPDATE_FAILED, UPDATE_CARD_FULL, "card full while downloading"},
        {56, 0, UPDATE_FAILED, UPDATE_NO_NETWORK, "Wi-Fi lost while downloading"},
        {63, 0, UPDATE_FAILED, UPDATE_DAMAGED, "a bigger file than GitHub said"},
        {0, 20, UPDATE_FAILED, UPDATE_DAMAGED, "wrong size"},
        {0, 21, UPDATE_FAILED, UPDATE_DAMAGED, "wrong SHA-256"},
        {0, 22, UPDATE_FAILED, UPDATE_UNSIGNED, "not signed"},
        {0, 23, UPDATE_FAILED, UPDATE_CARD_FULL, "card full while unpacking"},
        {0, 24, UPDATE_FAILED, UPDATE_DAMAGED, "wrong files in it"},
        {0, 127, UPDATE_FAILED, UPDATE_BROKEN, "update.sh missing"},
    };
    for (size_t i = 0; i < sizeof GETS / sizeof *GETS; i++) {
        update_test_setup(UP, UP, UP "/curl", now);
        CHECK(try_check(0, "200", "", whole) == UPDATE_NEWER, "found before downloading");
        CHECK(access(UP "/.update/FunyunOS.zip", F_OK), "nothing downloads before you say yes");
        char s[300];
        snprintf(s, sizeof s, "echo \"$*\" > %s/said\nexit %d\n", UP, GETS[i].script);
        put_file(UP "/update.sh", s);
        snprintf(s, sizeof s, "#!/bin/sh\nwhile [ $# -gt 0 ]; do [ \"$1\" = -o ] && echo zip > \"$2\"; shift; done\nprintf 200\nexit %d\n", GETS[i].curl);
        remove(UP "/curl");
        put_file(UP "/curl", s);
        chmod(UP "/curl", 0755);
        update_download(3);
        for (int k = 0; k < 3000 && (update_state() == UPDATE_DOWNLOADING || update_state() == UPDATE_PREPARING); k++) { usleep(10000); update_tick(0.01f, 3); }
        CHECK(update_state() == GETS[i].state && (GETS[i].state == UPDATE_READY || update_error() == GETS[i].error),
              "%s: state %d error %d", GETS[i].what, update_state(), update_error());
        CHECK((GETS[i].state == UPDATE_READY) != !!access(UP "/.update/FunyunOS.zip", F_OK), "%s: the zip is only kept when it's good", GETS[i].what);
        if (!i) CHECK(file_is(UP "/said", "prepare 99.1.0 7000 " SUM "\n"), "update.sh is told what to expect");
        remove(UP "/.update/FunyunOS.zip");
    }
    /* cancelled in the middle, and leaving FunyunOS in the middle: curl ends at once */
    for (int leave = 0; leave < 2; leave++) {
        update_test_setup(UP, UP, UP "/curl", now);
        CHECK(try_check(0, "200", "", whole) == UPDATE_NEWER, "found before cancelling");
        remove(UP "/curl");
        put_file(UP "/curl", "#!/bin/sh\nwhile [ $# -gt 0 ]; do [ \"$1\" = -o ] && o=$2; shift; done\ncase $o in *.sig) printf 200; exit 0;; esac\necho part > \"$o\"\nsleep 60\n");
        chmod(UP "/curl", 0755);
        time_t began = time(NULL);
        update_download(3);
        for (int k = 0; k < 3000 && update_got() != 5; k++) { usleep(10000); update_tick(0.01f, 3); }
        CHECK(update_got() == 5 && update_state() == UPDATE_DOWNLOADING, "progress shows, got %ld", update_got());
        if (leave) update_stop(); else update_cancel();
        for (int k = 0; k < 3000 && update_state() == UPDATE_DOWNLOADING; k++) { usleep(10000); update_tick(0.01f, 3); }
        CHECK(leave || update_state() == UPDATE_NEWER, "back to the notes after cancelling, state %d", update_state());
        CHECK(time(NULL) - began < 45 && access(UP "/.update/FunyunOS.zip", F_OK), "nothing left of it");
    }
    /* after an update opens for the first time */
    put_file(UP "/.update/state", "trying 99.1.0 1\n");
    update_test_setup(UP, UP, UP "/curl", now);
    update_start();
    for (int i = 0; i < 39; i++) update_tick(0.1f, 0);
    CHECK(file_is(UP "/.update/state", "trying 99.1.0 1\n") && !update_just_installed(), "too early to say it works");
    for (int i = 0; i < 3; i++) update_tick(0.1f, 0);
    CHECK(file_is(UP "/.update/state", "done 99.1.0\n") && update_just_installed() && !update_just_installed(), "it works, said once");
    put_file(UP "/.update/state", "failed 99.1.0\n");
    update_start();
    CHECK(update_failed_version() && !strcmp(update_failed_version(), "99.1.0"), "one that didn't open is remembered");
    remove(UP "/.update/state");
    update_test_setup(UP, UP, UP "/curl", now);

    CHECK(try_check(0, "200", "", release_json("v" FUNYUN_VERSION, "FunyunOS-" FUNYUN_VERSION ".zip", digest, "7000", "")) == UPDATE_CURRENT, "same version");
    CHECK(!update_available(), "nothing to announce");
    CHECK(try_check(0, "200", "", release_json("v0.0.1", "old.zip", digest, "7000", "")) == UPDATE_CURRENT, "an older one, zip or not");
    put_file(UP "/update.txt", "$(reboot)\n");
    update_test_setup(UP, UP, UP "/curl", now);
    update_start();
    CHECK(!update_available(), "a damaged update.txt is ignored");

    /* with a testing.txt it asks the test repo, and doesn't mix the two up */
    char *next = release_json("v99.1.0", "FunyunOS-99.1.0.zip", digest, "7000", "");
    put_file(UP "/update.txt", "99.1.0\n");
    put_file(UP "/testing.txt", "");
    update_test_setup(UP, UP, UP "/curl", now);
    update_start();
    CHECK(update_testing() && !update_available(), "a public version isn't announced as a test version");
    CHECK(try_check(0, "200", "", next) == UPDATE_NEWER && file_is(UP "/update.txt", "99.1.0 test\n"), "a test version is written down as one");
    CHECK(asked("/repos/MG-Makes/FunyunOS-update-test/releases/latest"), "the test repo is asked");
    update_test_setup(UP, UP, UP "/curl", now);
    update_start();
    CHECK(update_available() && !strcmp(update_available(), "99.1.0"), "a test version is remembered");
    remove(UP "/testing.txt");
    update_test_setup(UP, UP, UP "/curl", now);
    update_start();
    CHECK(!update_testing() && !update_available(), "a test version isn't announced without testing.txt");
    CHECK(try_check(0, "200", "", next) == UPDATE_NEWER && file_is(UP "/update.txt", "99.1.0\n"), "back to public versions");
    CHECK(asked("/repos/MG-Makes/FunyunOS/releases/latest"), "the public repo is asked");
    free(whole);
}

/* ---- the Wi-Fi switch, with a pretend system.json and network script */
#define WF "build/wifi-test"
static bool wifi_finish(void)
{
    for (int i = 0; i < 3000 && access(WF "/ran", F_OK); i++) usleep(10000);
    for (int i = 0; i < 3000 && wifi_state() == WIFI_STOPPING; i++) { usleep(10000); wifi_tick(0.001f, 0); }
    return !access(WF "/ran", F_OK) && !remove(WF "/ran");
}

/* Ticks until the script it started has ended. */
static void clock_wait(int strength)
{
    for (int i = 0; i < 40; i++) { usleep(10000); clock_tick(5, strength); }
}

static void test_clock(void)
{
#define CL "build/clock_test"
    static const char *const DIRS[] = {"build", CL, CL "/App", CL "/App/FunyunOS", CL "/.tmp_update", CL "/.tmp_update/config"};
    for (size_t i = 0; i < sizeof DIRS / sizeof *DIRS; i++) mkdir(DIRS[i], 0755);
    static const char *const OLD[] = {CL "/ran", CL "/ntp_synced", CL "/funyunos_clock_saved", CL "/funyunos_clock_tries", CL "/chip", CL "/.tmp_update/config/.ntpState", CL "/.tmp_update/config/.tz", CL "/.tmp_update/config/.hotspotState"};
    for (size_t i = 0; i < sizeof OLD / sizeof *OLD; i++) remove(OLD[i]);
    put_file(CL "/App/FunyunOS/clock.sh", "echo $1 >> " CL "/ran\n[ ! -f " CL "/busy ] || exit 75\n");
    remove(CL "/busy");
    char *old = getenv("TZ") ? strdup(getenv("TZ")) : NULL;
    unsetenv("TZ");
    clock_test_setup(CL, CL, CL "/chip");

    time_t noon = 1766491200; /* 12:00 UTC */
    clock_start();
    CHECK(!getenv("TZ"), "no time zone saved: left alone");
    put_file(CL "/.tmp_update/config/.tz", "UTC+05:00\n");
    clock_start();
    CHECK(localtime(&noon)->tm_hour == 7, "Onion's time zone: %d o'clock", localtime(&noon)->tm_hour);
    put_file(CL "/.tmp_update/config/.tz", "UTC-02:00\n");
    clock_tick(5, 0);
    CHECK(localtime(&noon)->tm_hour == 14, "a new time zone while running: %d o'clock", localtime(&noon)->tm_hour);
    put_file(CL "/.tmp_update/config/.tz", "$(rm)\n");
    clock_tick(5, 0);
    CHECK(localtime(&noon)->tm_hour == 14, "an odd time zone is ignored");

    clock_wait(3);
    CHECK(access(CL "/ran", F_OK), "nothing runs when the clock is set by hand");
    put_file(CL "/.tmp_update/config/.ntpState", "");
    clock_wait(3);
    CHECK(access(CL "/ran", F_OK), "or without a clock chip");
    put_file(CL "/chip", "");
    clock_test_setup(CL, CL, CL "/chip");
    clock_wait(0);
    CHECK(access(CL "/ran", F_OK), "or without Wi-Fi");
    put_file(CL "/.tmp_update/config/.hotspotState", "");
    clock_wait(3);
    CHECK(access(CL "/ran", F_OK), "or with the hotspot on");
    remove(CL "/.tmp_update/config/.hotspotState");

    put_file(CL "/busy", "");
    clock_wait(3);
    CHECK(!access(CL "/ran", F_OK) && access(CL "/funyunos_clock_tries", F_OK), "Onion being busy isn't a try");
    clock_wait(0);
    remove(CL "/busy");
    remove(CL "/ran");
    for (int i = 0; i < 5; i++) clock_wait(3);
    CHECK(file_is(CL "/ran", "sync\nsync\nsync\n"), "three tries");
    clock_test_setup(CL, CL, CL "/chip");
    clock_wait(3);
    CHECK(file_is(CL "/ran", "sync\nsync\nsync\n"), "and no more after opening again");

    remove(CL "/ran");
    put_file(CL "/ntp_synced", "");
    clock_wait(0);
    clock_wait(0);
    CHECK(file_is(CL "/ran", "save\n"), "a sync is saved to the chip once");
    struct timeval later[2] = {{time(NULL) + 60, 0}, {time(NULL) + 60, 0}};
    utimes(CL "/ntp_synced", later);
    clock_wait(0);
    CHECK(file_is(CL "/ran", "save\nsave\n"), "and again after the next sync");
    if (old) setenv("TZ", old, 1); else unsetenv("TZ");
    tzset();
    free(old);
}

static void test_wifi(void)
{
    static const char *const DIRS[] = {"build", WF, WF "/.tmp_update", WF "/.tmp_update/script", WF "/.tmp_update/script/network", WF "/.tmp_update/config"};
    for (size_t i = 0; i < sizeof DIRS / sizeof *DIRS; i++) mkdir(DIRS[i], 0755);
    static const char *const OLD[] = {WF "/ran", WF "/system.json", WF "/settings_changed", WF "/dont_restart_wifi", WF "/.tmp_update/config/.hotspotState"};
    for (size_t i = 0; i < sizeof OLD / sizeof *OLD; i++) remove(OLD[i]);
#define NET WF "/.tmp_update/script/network/update_networking.sh"
    put_file(NET, "echo \"$1 ${LD_PRELOAD-none}\" > " WF "/part\nmv " WF "/part " WF "/ran\n");
    wifi_test_setup(WF, WF);

    wifi_tick(0.1f, 0);
    wifi_look();
    CHECK(wifi_state() == WIFI_OFF && !wifi_switch(), "nothing happens without a system.json");
    static const char *const BAD[] = {"{}", "{\"wifi\"", "{\"wifi\":", "{\"wifi\": 1", "{\"wifi\": 12}", "{\"wifi\": \"1\"}", "{\"wifi2\": 1}"};
    for (size_t i = 0; i < sizeof BAD / sizeof *BAD; i++) {
        put_file(WF "/system.json", BAD[i]);
        wifi_look();
        CHECK(wifi_state() == WIFI_OFF && !wifi_switch() && file_is(WF "/system.json", BAD[i]), "left alone: %s", BAD[i]);
    }
    CHECK(access(WF "/ran", F_OK) && access(WF "/settings_changed", F_OK), "and Onion's script isn't run");

    put_file(WF "/system.json", "{\n\t\"vol\":\t7,\n\t\"wifi\":\t0\n}");
    setenv("LD_PRELOAD", "", 1);
    wifi_look();
    CHECK(wifi_state() == WIFI_OFF && wifi_switch(), "turning on");
    CHECK(wifi_state() == WIFI_STARTING && !wifi_switch(), "no second press while it's busy");
    CHECK(file_is(WF "/system.json", "{\n\t\"vol\":\t7,\n\t\"wifi\":\t1\n}"), "only the one digit changes");
    CHECK(!access(WF "/settings_changed", F_OK), "Onion's keymon is told");
    for (int i = 0; i < 3000 && access(WF "/ran", F_OK); i++) usleep(10000);
    CHECK(file_is(WF "/ran", "check none\n"), "Onion's script runs, without the sound helper");
    remove(WF "/ran");
    unsetenv("LD_PRELOAD");
    for (int i = 0; i < 3000 && wifi_state() != WIFI_CONNECTED; i++) { usleep(10000); wifi_tick(0.001f, 2); }
    CHECK(wifi_state() == WIFI_CONNECTED, "connected");
    wifi_tick(0.1f, 0);
    CHECK(wifi_state() == WIFI_STARTING, "still connecting");
    wifi_tick(30, 0);
    CHECK(wifi_state() == WIFI_ALONE, "no network");

    put_file(WF "/dont_restart_wifi", "");
    CHECK(wifi_switch() && wifi_state() == WIFI_STOPPING, "turning off");
    CHECK(wifi_finish() && wifi_state() == WIFI_OFF, "off");
    CHECK(file_is(WF "/system.json", "{\n\t\"vol\":\t7,\n\t\"wifi\":\t0\n}"), "and written down");
    CHECK(access(WF "/dont_restart_wifi", F_OK), "WPS's leftover is gone");

    put_file(WF "/.tmp_update/config/.hotspotState", "");
    wifi_look();
    CHECK(wifi_state() == WIFI_HOTSPOT && !wifi_switch(), "the hotspot is left alone");
    remove(WF "/.tmp_update/config/.hotspotState");
    wifi_look();
    remove(NET);
    CHECK(!wifi_switch() && file_is(WF "/system.json", "{\n\t\"vol\":\t7,\n\t\"wifi\":\t0\n}"), "without Onion's script the setting stays");
    wifi_tick(0.1f, -1);
    CHECK(wifi_state() == WIFI_NONE && !wifi_switch(), "a Miyoo without Wi-Fi");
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
    test_update();
    test_clock();
    test_wifi();
    test_search(&lib);
    test_rooms(&lib);
    test_room_loading();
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
