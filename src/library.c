#define _DEFAULT_SOURCE /* d_type in directory listings */
#define _DARWIN_C_SOURCE
#include "library.h"
#include "launch.h"

#include <ctype.h>
#include <stdbool.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#include "../third-party/sqlite3/sqlite3.h"

#define PATH_MAX_LEN 1024

/* ---- small helpers ------------------------------------------------------ */

void sync(void); /* unistd.h would clash with dup() here */

static char *dup(const char *s)
{
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char *d = malloc(n);
    memcpy(d, s, n);
    return d;
}

static char *read_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = malloc((size_t)n + 1);
    size_t got = fread(buf, 1, (size_t)n, f);
    buf[got] = 0;
    fclose(f);
    return buf;
}

static int is_dir(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

/* Finds "key": "value" in a flat JSON object. Onion's config.json files are
 * one flat object, so a full JSON parser isn't needed. */
static int json_string(const char *json, const char *key, char *out, size_t size)
{
    char pattern[64];
    snprintf(pattern, sizeof pattern, "\"%s\"", key);
    const char *p = strstr(json, pattern);
    if (!p) return 0;
    p += strlen(pattern);
    while (*p && (isspace((unsigned char)*p) || *p == ':')) p++;
    if (*p != '"') return 0;
    p++;
    size_t i = 0;
    while (*p && *p != '"' && i + 1 < size) {
        if (*p == '\\' && p[1]) p++;
        out[i++] = *p++;
    }
    out[i] = 0;
    return 1;
}

/* Joins base and rel, then removes "." and ".." parts.
 * "/mnt/SDCARD/Emu/GBA" + "../../Roms/GBA" -> "/mnt/SDCARD/Roms/GBA" */
static void resolve(const char *base, const char *rel, char *out, size_t size)
{
    char joined[PATH_MAX_LEN];
    if (rel[0] == '/') snprintf(joined, sizeof joined, "%s", rel);
    else snprintf(joined, sizeof joined, "%s/%s", base, rel);

    bool joined_absolute = joined[0] == '/';
    char *parts[128];
    int n = 0;
    for (char *tok = strtok(joined, "/"); tok && n < 128; tok = strtok(NULL, "/")) {
        if (!strcmp(tok, ".")) continue;
        if (!strcmp(tok, "..")) { if (n > 0) n--; continue; }
        parts[n++] = tok;
    }
    bool absolute = joined_absolute;
    size_t len = 0;
    out[0] = 0;
    for (int i = 0; i < n; i++) {
        len += (size_t)snprintf(out + len, size - len, "%s%s", (i > 0 || absolute) ? "/" : "", parts[i]);
        if (len >= size) break;
    }
    if (n == 0) snprintf(out, size, absolute ? "/" : ".");
}

static int has_extension(const char *file, const char *extlist)
{
    const char *dot = strrchr(file, '.');
    if (!dot || dot == file) return 0;
    const char *ext = dot + 1;
    size_t elen = strlen(ext);
    const char *p = extlist;
    while (*p) {
        const char *bar = strchr(p, '|');
        size_t n = bar ? (size_t)(bar - p) : strlen(p);
        if (n == elen && !strncasecmp(p, ext, n)) return 1;
        if (!bar) break;
        p = bar + 1;
    }
    return 0;
}

/* "Crimson Knight II (USA) [!].gba" -> "Crimson Knight II" */
static void display_name(const char *file, char *out, size_t size)
{
    snprintf(out, size, "%s", file);
    char *dot = strrchr(out, '.');
    if (dot && dot != out) *dot = 0;
    /* Cut at the first " (" or " [" that isn't at the start. */
    for (char *p = out + 1; *p; p++) {
        if ((*p == '(' || *p == '[') && p[-1] == ' ') {
            p[-1] = 0;
            break;
        }
    }
    size_t n = strlen(out);
    while (n > 0 && out[n - 1] == ' ') out[--n] = 0;
}

static char sort_key(const char *name)
{
    char c = (char)toupper((unsigned char)name[0]);
    return (c >= 'A' && c <= 'Z') ? c : '#';
}

/* ---- miyoogamelist.xml (display names for short file names) ------------- */

typedef struct { char *file; char *name; } Alias;
typedef struct { Alias *items; int count, cap; } Aliases;

static void xml_unescape(char *s)
{
    static const struct { const char *from; char to; } table[] = {
        {"&amp;", '&'}, {"&lt;", '<'}, {"&gt;", '>'}, {"&quot;", '"'}, {"&apos;", '\''},
    };
    char *w = s;
    for (char *r = s; *r;) {
        int done = 0;
        for (size_t i = 0; i < sizeof table / sizeof table[0]; i++) {
            size_t n = strlen(table[i].from);
            if (!strncmp(r, table[i].from, n)) { *w++ = table[i].to; r += n; done = 1; break; }
        }
        if (!done) *w++ = *r++;
    }
    *w = 0;
}

static char *xml_tag(const char *start, const char *end, const char *tag)
{
    char open[32], close[32];
    snprintf(open, sizeof open, "<%s>", tag);
    snprintf(close, sizeof close, "</%s>", tag);
    const char *a = strstr(start, open);
    if (!a || a > end) return NULL;
    a += strlen(open);
    const char *b = strstr(a, close);
    if (!b || b > end) return NULL;
    char *s = malloc((size_t)(b - a) + 1);
    memcpy(s, a, (size_t)(b - a));
    s[b - a] = 0;
    xml_unescape(s);
    return s;
}

static void load_aliases(const char *rompath, Aliases *al)
{
    char path[PATH_MAX_LEN];
    snprintf(path, sizeof path, "%s/miyoogamelist.xml", rompath);
    char *xml = read_file(path);
    if (!xml) return;
    for (const char *g = strstr(xml, "<game>"); g; g = strstr(g + 1, "<game>")) {
        const char *end = strstr(g, "</game>");
        if (!end) break;
        char *file = xml_tag(g, end, "path");
        char *name = xml_tag(g, end, "name");
        if (file && name) {
            if (al->count == al->cap) {
                al->cap = al->cap ? al->cap * 2 : 64;
                al->items = realloc(al->items, (size_t)al->cap * sizeof *al->items);
            }
            char *f = file;
            if (!strncmp(f, "./", 2)) f += 2;
            al->items[al->count].file = dup(f);
            al->items[al->count].name = name;
            al->count++;
            free(file);
        } else {
            free(file);
            free(name);
        }
    }
    free(xml);
}

static const char *alias_for(const Aliases *al, const char *relpath)
{
    for (int i = 0; i < al->count; i++) {
        if (!strcmp(al->items[i].file, relpath)) return al->items[i].name;
    }
    return NULL;
}

static void free_aliases(Aliases *al)
{
    for (int i = 0; i < al->count; i++) {
        free(al->items[i].file);
        free(al->items[i].name);
    }
    free(al->items);
}

static void load_lists(Library *lib, const char *root);
static void load_play_time(Library *lib, const char *root);

/* ---- scanning ----------------------------------------------------------- */

typedef struct { Game *items; int count, cap; } GameList;

static void add_game(GameList *gl, Game g)
{
    if (gl->count == gl->cap) {
        gl->cap = gl->cap ? gl->cap * 2 : 128;
        gl->items = realloc(gl->items, (size_t)gl->cap * sizeof *gl->items);
    }
    gl->items[gl->count++] = g;
}

/* dir: folder being read. sub: its path below the ROM folder ("" at the top). */
static void scan_dir(const Console *c, const Aliases *al, const char *dir, const char *sub,
                     GameList *out)
{
    DIR *d = opendir(dir);
    if (!d) return;
    const char *img_folder = strrchr(c->imgpath, '/');
    img_folder = img_folder ? img_folder + 1 : c->imgpath;

    struct dirent *e;
    while ((e = readdir(d))) {
        const char *file = e->d_name;
        if (file[0] == '.') continue; /* hidden: ".", "..", ".discs", ".game_config" */
        char full[PATH_MAX_LEN];
        snprintf(full, sizeof full, "%s/%s", dir, file);

        /* the listing says what it is; asking the card per file is slow */
        bool dir_entry = e->d_type == DT_DIR || (e->d_type == DT_UNKNOWN && is_dir(full));
        if (dir_entry) {
            if (!*sub && (!strcmp(file, img_folder) || !strcmp(file, "Imgs"))) continue;
            char subpath[PATH_MAX_LEN];
            snprintf(subpath, sizeof subpath, "%s%s%s", sub, *sub ? "/" : "", file);
            scan_dir(c, al, full, subpath, out);
            continue;
        }
        if (!has_extension(file, c->extlist)) continue;

        char rel[PATH_MAX_LEN], name[512], img[PATH_MAX_LEN];
        snprintf(rel, sizeof rel, "%s%s%s", sub, *sub ? "/" : "", file);
        const char *alias = alias_for(al, rel);
        if (alias) snprintf(name, sizeof name, "%s", alias);
        else display_name(file, name, sizeof name);

        /* Box art is flat: <imgpath>/<file name without extension>.png */
        const char *dot = strrchr(file, '.');
        int stem = dot ? (int)(dot - file) : (int)strlen(file);
        snprintf(img, sizeof img, "%s/%.*s.png", c->imgpath, stem, file);

        Game g = {.name = dup(name), .path = dup(full), .img = dup(img), .folder = *sub ? dup(sub) : NULL, .sort_key = sort_key(name)};
        add_game(out, g);
    }
    closedir(d);
}

static int compare_games(const void *a, const void *b)
{
    const Game *x = a, *y = b;
    /* Names starting with a digit or symbol go first, under '#'. */
    if (x->sort_key != y->sort_key) {
        if (x->sort_key == '#') return -1;
        if (y->sort_key == '#') return 1;
    }
    int r = strcasecmp(x->name, y->name);
    return r ? r : strcmp(x->path, y->path);
}

/* Onion's labels are cut short to fit its menu. Signs have room for the
 * full name. Labels a user changed are left alone. */
static const char *full_name(const char *label)
{
    static const char *names[][2] = {
        {"ColecoVis", "ColecoVision"}, {"FairChanF", "Channel F"}, {"IntelliVis", "Intellivision"},
        {"SufamTrbo", "Sufami Turbo"}, {"Supervis.", "Supervision"}, {"WndrSwan", "WonderSwan"},
        {"ZXSpect", "ZX Spectrum"}, {"Amst CPC", "Amstrad CPC"}, {"NG Pocket", "Neo Geo Pocket"},
        {"Sega MS", "Master System"}, {"SuperGfx", "SuperGrafx"}, {"TG-16", "TurboGrafx-16"},
        {"TG-CD", "TurboGrafx-CD"}, {"GameWatch", "Game & Watch"}, {"Pokemini", "Pokemon Mini"},
        {"VirtualBoy", "Virtual Boy"}, {"BS-X", "Satellaview"}, {"NeoGeo", "Neo Geo"},
        {"NeoGeo CD", "Neo Geo CD"}, {"VideoPac", "Videopac"}, {"SGB", "Super Game Boy"},
        {"FDS", "Famicom Disk System"}, {"PSX", "PlayStation"}, {"NDS", "Nintendo DS"},
        {"GB", "Game Boy"}, {"GBC", "Game Boy Color"}, {"GBA", "Game Boy Advance"},
    };
    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++)
        if (!strcmp(label, names[i][0])) return names[i][1];
    return label;
}

static int load_console(const char *root, const char *id, Console *c)
{
    char emu[PATH_MAX_LEN], cfg[PATH_MAX_LEN];
    snprintf(emu, sizeof emu, "%s/Emu/%s", root, id);
    snprintf(cfg, sizeof cfg, "%s/config.json", emu);
    char *json = read_file(cfg);
    if (!json) return 0;

    char label[64] = "", launch[256] = "", rompath[256] = "", imgpath[256] = "", ext[512] = "";
    json_string(json, "label", label, sizeof label);
    json_string(json, "launch", launch, sizeof launch);
    json_string(json, "rompath", rompath, sizeof rompath);
    json_string(json, "imgpath", imgpath, sizeof imgpath);
    json_string(json, "extlist", ext, sizeof ext);
    free(json);
    if (!*launch || !*rompath || !*ext) return 0;
    if (!*imgpath) snprintf(imgpath, sizeof imgpath, "%s/Imgs", rompath);

    memset(c, 0, sizeof *c);
    snprintf(c->id, sizeof c->id, "%s", id);
    snprintf(c->label, sizeof c->label, "%s", *label ? label : id);
    snprintf(c->name, sizeof c->name, "%s", full_name(c->label));
    char buf[PATH_MAX_LEN];
    resolve(emu, launch, buf, sizeof buf); c->launch = dup(buf);
    resolve(emu, rompath, buf, sizeof buf); c->rompath = dup(buf);
    resolve(emu, imgpath, buf, sizeof buf); c->imgpath = dup(buf);
    c->extlist = dup(ext);

    /* Only real consoles: Onion's Search lives in Emu/ too, but its
     * "games" are in App/Search. */
    char roms[PATH_MAX_LEN];
    snprintf(roms, sizeof roms, "%s/Roms/", root);
    if (strncmp(c->rompath, roms, strlen(roms))) {
        free(c->launch);
        free(c->rompath);
        free(c->imgpath);
        free(c->extlist);
        return 0;
    }

    Aliases al = {0};
    load_aliases(c->rompath, &al);
    GameList gl = {0};
    scan_dir(c, &al, c->rompath, "", &gl);
    free_aliases(&al);

    qsort(gl.items, (size_t)gl.count, sizeof *gl.items, compare_games);
    c->games = gl.items;
    c->count = gl.count;
    return 1;
}

static void free_console(Console *c)
{
    for (int i = 0; i < c->count; i++) {
        free(c->games[i].name);
        free(c->games[i].path);
        free(c->games[i].img);
        free(c->games[i].folder);
    }
    free(c->games);
    free(c->launch);
    free(c->rompath);
    free(c->imgpath);
    free(c->extlist);
}

static int compare_consoles(const void *a, const void *b)
{
    return strcasecmp(((const Console *)a)->name, ((const Console *)b)->name);
}

void library_load(Library *lib, const char *root)
{
    memset(lib, 0, sizeof *lib);
    char emu_root[PATH_MAX_LEN];
    snprintf(emu_root, sizeof emu_root, "%s/Emu", root);
    DIR *d = opendir(emu_root);
    if (!d) return;
    int cap = 0;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (e->d_name[0] == '.') continue;
        Console c;
        if (!load_console(root, e->d_name, &c)) continue;
        if (c.count == 0) { free_console(&c); continue; }
        if (lib->count == cap) {
            cap = cap ? cap * 2 : 16;
            lib->consoles = realloc(lib->consoles, (size_t)cap * sizeof *lib->consoles);
        }
        lib->consoles[lib->count++] = c;
    }
    closedir(d);
    qsort(lib->consoles, (size_t)lib->count, sizeof *lib->consoles, compare_consoles);
    load_lists(lib, root);
    load_play_time(lib, root);
}

/* ---- recents ------------------------------------------------------------ */

static void free_recent(Recent *r)
{
    free(r->label);
    free(r->rompath);
    free(r->imgpath);
    free(r->launch);
    memset(r, 0, sizeof *r);
}

static void find_game(const Library *lib, const char *rompath, int *console, int *game)
{
    *console = *game = -1;
    for (int c = 0; c < lib->count; c++) {
        const Console *con = &lib->consoles[c];
        size_t n = strlen(con->rompath);
        if (strncmp(rompath, con->rompath, n) || rompath[n] != '/') continue;
        for (int g = 0; g < con->count; g++) {
            if (!strcmp(con->games[g].path, rompath)) { *console = c; *game = g; return; }
        }
    }
}

/* A list entry's rompath as the library spells it. */
static void fix_rompath(const char *root, char *rom, size_t size)
{
    /* "launch.sh:rom" when the game has its own launch script (Onion's
     * runtime.sh splits it the same way) */
    char *colon = strchr(rom, ':');
    if (colon) memmove(rom, colon + 1, strlen(colon + 1) + 1);
    /* Onion writes "/mnt/SDCARD/Emu/GBA/../../Roms/GBA/x.gba": take out
     * the ".." so it matches the library's paths */
    char fixed[PATH_MAX_LEN];
    if (!strncmp(rom, SDCARD "/", strlen(SDCARD) + 1)) {
        snprintf(fixed, sizeof fixed, "%s%s", root, rom + strlen(SDCARD));
        resolve(".", fixed, rom, size);
    }
}

/* Onion writes one JSON object per line, newest first. Onion's own paths
 * start with /mnt/SDCARD; they're rewritten to start with root, so the
 * fake card and a card read on a computer work too. Every entry found in
 * the library gets mark set on its game. */
static int load_list(Library *lib, const char *root, const char *file, const char *alt,
                     Recent *out, int max, bool mark)
{
    char path[PATH_MAX_LEN];
    snprintf(path, sizeof path, "%s/Roms/%s", root, file);
    char *text = read_file(path);
    if (!text && alt) {
        snprintf(path, sizeof path, "%s/Roms/%s", root, alt);
        text = read_file(path);
    }
    if (!text) return 0;
    int count = 0;
    /* one line at a time (not strtok: resolve() below uses it) */
    for (char *line = text, *end; line && *line; line = end ? end + 1 : NULL) {
        end = strchr(line, '\n');
        if (end) *end = 0;
        char label[512], rom[PATH_MAX_LEN], img[PATH_MAX_LEN], launch[PATH_MAX_LEN];
        if (!json_string(line, "label", label, sizeof label)) continue;
        if (!json_string(line, "rompath", rom, sizeof rom)) continue;
        if (!json_string(line, "launch", launch, sizeof launch)) continue;
        bool has_img = json_string(line, "imgpath", img, sizeof img);
        fix_rompath(root, rom, sizeof rom);
        char fixed[PATH_MAX_LEN];
        if (has_img && !strncmp(img, SDCARD "/", strlen(SDCARD) + 1)) {
            snprintf(fixed, sizeof fixed, "%s%s", root, img + strlen(SDCARD));
            resolve(".", fixed, img, sizeof img);
        }
        int con, game;
        find_game(lib, rom, &con, &game);
        if (mark && con >= 0) lib->consoles[con].games[game].favorite = 1;
        if (count == max) continue;
        /* Skip repeats: Onion keeps one line per launch. */
        bool seen = false;
        for (int i = 0; i < count; i++) {
            if (!strcmp(out[i].rompath, rom)) seen = true;
        }
        if (seen) continue;
        Recent *r = &out[count++];
        r->label = dup(label);
        r->rompath = dup(rom);
        r->imgpath = has_img ? dup(img) : NULL;
        r->launch = dup(launch);
        r->console = con;
        r->game = game;
    }
    free(text);
    return count;
}

static void load_lists(Library *lib, const char *root)
{
    lib->recent_count = load_list(lib, root, "recentlist.json", "recentlist-hidden.json",
                                  lib->recents, MAX_RECENTS, false);
    lib->favorite_count = load_list(lib, root, "favourite.json", NULL,
                                    lib->favorites, MAX_FAVORITES, true);
}

/* Adds the game to Roms/favourite.json or takes it out. Every other line is
 * copied as it is, and the new file replaces the old one only once it is
 * completely written. Returns 1 if it's now a favorite, 0 if not, -1 if
 * nothing could be changed. */
int library_toggle_favorite(Library *lib, const char *root, int console, int game)
{
    Console *con = &lib->consoles[console];
    Game *g = &con->games[game];
    bool add = !g->favorite;
    char path[PATH_MAX_LEN], tmp[PATH_MAX_LEN + 8];
    snprintf(path, sizeof path, "%s/Roms/favourite.json", root);
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    struct stat st;
    char *text = read_file(path);
    if (!text && stat(path, &st) == 0 && st.st_size > 0) return -1; /* there but unreadable */
    FILE *f = fopen(tmp, "wb");
    if (!f) { free(text); return -1; }
    bool newline = true; /* whether what's written so far ends a line */
    for (char *line = text, *next; line && *line; line = next) {
        char *end = strchr(line, '\n');
        next = end ? end + 1 : line + strlen(line);
        size_t len = (size_t)(next - line);
        if (!add) {
            char rom[PATH_MAX_LEN], held = line[len];
            line[len] = 0;
            bool same = false;
            if (json_string(line, "rompath", rom, sizeof rom)) {
                fix_rompath(root, rom, sizeof rom);
                same = !strcmp(rom, g->path);
            }
            line[len] = held;
            if (same) continue;
        }
        fwrite(line, 1, len, f);
        newline = line[len - 1] == '\n';
    }
    if (add) {
        char entry[4096];
        launch_recent_entry(con, g, entry, sizeof entry); /* the same format */
        fprintf(f, "%s%s\n", newline ? "" : "\n", entry);
    }
    free(text);
    bool ok = !ferror(f);
    if (fclose(f) != 0) ok = false;
    if (!ok || rename(tmp, path) != 0) { remove(tmp); return -1; }
    sync();

    for (int i = 0; i < lib->favorite_count; i++) free_recent(&lib->favorites[i]);
    g->favorite = 0;
    lib->favorite_count = load_list(lib, root, "favourite.json", NULL,
                                    lib->favorites, MAX_FAVORITES, true);
    return g->favorite;
}

/* ---- play time ---------------------------------------------------------- */

/* Onion records every play session in an SQLite database: a row per game
 * (file_path is relative to Roms/, or an old absolute /mnt/SDCARD path)
 * and a row per session with its length in seconds. Read-only. */
static void load_play_time(Library *lib, const char *root)
{
    for (int c = 0; c < lib->count; c++) {
        lib->consoles[c].most_played = -1;
        lib->games += lib->consoles[c].count;
    }
    lib->most_console = lib->most_game = -1;

    char uri[PATH_MAX_LEN];
    snprintf(uri, sizeof uri,
             "file:%s/Saves/CurrentProfile/play_activity/play_activity_db.sqlite?immutable=1", root);
    sqlite3 *db = NULL;
    if (sqlite3_open_v2(uri, &db, SQLITE_OPEN_READONLY | SQLITE_OPEN_URI, NULL) != SQLITE_OK) {
        sqlite3_close(db);
        return;
    }
    sqlite3_stmt *st = NULL;
    const char *sql = "SELECT rom.file_path, SUM(play_activity.play_time), COUNT(play_activity.play_time), "
                      "MAX(play_activity.created_at) FROM rom "
                      "JOIN play_activity ON play_activity.rom_id = rom.id GROUP BY rom.id;";
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK) {
        sqlite3_close(db);
        return;
    }
    lib->has_play_data = 1;
    while (sqlite3_step(st) == SQLITE_ROW) {
        const char *rel = (const char *)sqlite3_column_text(st, 0);
        int secs = sqlite3_column_int(st, 1);
        if (!rel || secs <= 0) continue;
        char rom[PATH_MAX_LEN];
        if (!strncmp(rel, SDCARD "/", strlen(SDCARD) + 1)) snprintf(rom, sizeof rom, "%s%s", root, rel + strlen(SDCARD));
        else snprintf(rom, sizeof rom, "%s/Roms/%s", root, rel);
        int con, game;
        find_game(lib, rom, &con, &game);
        if (con >= 0) {
            Game *g = &lib->consoles[con].games[game];
            g->play_time += secs;
            g->sessions += sqlite3_column_int(st, 2);
            long last = (long)sqlite3_column_int64(st, 3);
            if (last > g->last_played) g->last_played = last;
        }
    }
    sqlite3_finalize(st);
    sqlite3_close(db);

    int best = 0;
    for (int c = 0; c < lib->count; c++) {
        Console *con = &lib->consoles[c];
        int con_best = 0;
        for (int g = 0; g < con->count; g++) {
            int t = con->games[g].play_time;
            if (t <= 0) continue;
            con->played++;
            con->play_time += t;
            if (t > con_best) { con_best = t; con->most_played = g; }
            if (t > best) { best = t; lib->most_console = c; lib->most_game = g; }
        }
        /* rank by play time within the console (few games are played, so a
         * simple count is quick enough) */
        for (int g = 0; g < con->count; g++) {
            int t = con->games[g].play_time;
            if (t <= 0) continue;
            int r = 1;
            for (int h = 0; h < con->count; h++)
                if (con->games[h].play_time > t) r++;
            con->games[g].rank = r;
        }
        lib->played += con->played;
        lib->play_time += con->play_time;
    }
}

void library_add_recent(Library *lib, int console, int game)
{
    const Console *c = &lib->consoles[console];
    const Game *g = &c->games[game];
    int at = lib->recent_count < MAX_RECENTS ? lib->recent_count : MAX_RECENTS - 1;
    for (int i = 0; i < lib->recent_count; i++) {
        if (lib->recents[i].console == console && lib->recents[i].game == game) { at = i; break; }
    }
    if (at == lib->recent_count) lib->recent_count++;
    else free_recent(&lib->recents[at]);
    memmove(&lib->recents[1], &lib->recents[0], sizeof(Recent) * (size_t)at);
    Recent *r = &lib->recents[0];
    r->label = dup(g->name);
    r->rompath = dup(g->path);
    r->imgpath = dup(g->img);
    r->launch = dup(c->launch);
    r->console = console;
    r->game = game;
}

int library_find_console(const Library *lib, const char *id)
{
    for (int i = 0; i < lib->count; i++) {
        if (!strcmp(lib->consoles[i].id, id)) return i;
    }
    return -1;
}

/* A console's place in the order, or a big number if it isn't named. */
static int place_in(const char *order, const char *id)
{
    size_t len = strlen(id);
    int place = 0;
    for (const char *p = order; *p; place++) {
        size_t n = strcspn(p, "/");
        if (n == len && !strncmp(p, id, n)) return place;
        p += n;
        if (*p) p++;
    }
    return 1 << 20;
}

void library_order(Library *lib, const char *order)
{
    int n = lib->count;
    if (n < 2) return;
    Console *now = malloc((size_t)n * sizeof *now);
    int *place = malloc((size_t)n * sizeof *place), *to = malloc((size_t)n * sizeof *to);
    for (int i = 0; i < n; i++) place[i] = place_in(order, lib->consoles[i].id);
    for (int i = 0; i < n; i++) {
        int at = 0; /* how many come before this one */
        for (int k = 0; k < n; k++) {
            if (k == i) continue;
            int d = place[k] - place[i];
            if (d == 0) d = compare_consoles(&lib->consoles[k], &lib->consoles[i]);
            if (d < 0 || (d == 0 && k < i)) at++;
        }
        to[i] = at;
        now[at] = lib->consoles[i];
    }
    memcpy(lib->consoles, now, (size_t)n * sizeof *now);
    for (int i = 0; i < lib->recent_count; i++)
        if (lib->recents[i].console >= 0) lib->recents[i].console = to[lib->recents[i].console];
    for (int i = 0; i < lib->favorite_count; i++)
        if (lib->favorites[i].console >= 0) lib->favorites[i].console = to[lib->favorites[i].console];
    if (lib->most_console >= 0) lib->most_console = to[lib->most_console];
    free(now);
    free(place);
    free(to);
}

void library_free(Library *lib)
{
    for (int i = 0; i < lib->count; i++) free_console(&lib->consoles[i]);
    for (int i = 0; i < lib->recent_count; i++) free_recent(&lib->recents[i]);
    for (int i = 0; i < lib->favorite_count; i++) free_recent(&lib->favorites[i]);
    free(lib->consoles);
    memset(lib, 0, sizeof *lib);
}
