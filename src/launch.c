#include "launch.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define CMD_TO_RUN SDCARD "/.tmp_update/cmd_to_run.sh"
#define SHOW_RECENTS SDCARD "/.tmp_update/config/.showRecents"
#define RECENTS SDCARD "/Roms/recentlist.json"
#define RECENTS_HIDDEN SDCARD "/Roms/recentlist-hidden.json"

void launch_command(const Console *c, const Game *g, char *out, size_t size)
{
    snprintf(out, size, "LD_PRELOAD=" SDCARD "/miyoo/app/../lib/libpadsp.so \"%s\" \"%s\"",
             c->launch, g->path);
}

static void json_escape(const char *s, char *out, size_t size)
{
    size_t n = 0;
    for (; *s && n + 2 < size; s++) {
        if (*s == '"' || *s == '\\') out[n++] = '\\';
        out[n++] = *s;
    }
    out[n] = 0;
}

/* Onion writes recents as "/mnt/SDCARD/Emu/GBA/../../Roms/GBA/x.gba";
 * writing the same keeps one entry per game when both add it. */
static void onion_path(const Console *c, const char *path, char *out, size_t size)
{
    if (!strncmp(path, SDCARD "/Roms/", strlen(SDCARD "/Roms/")))
        snprintf(out, size, SDCARD "/Emu/%s/../..%s", c->id, path + strlen(SDCARD));
    else snprintf(out, size, "%s", path);
}

void launch_recent_entry(const Console *c, const Game *g, char *out, size_t size)
{
    char label[512], rom[1024], img[1024], launch[1024], buf[1024];
    json_escape(g->name, label, sizeof label);
    onion_path(c, g->path, buf, sizeof buf);
    json_escape(buf, rom, sizeof rom);
    onion_path(c, g->img, buf, sizeof buf);
    json_escape(buf, img, sizeof img);
    json_escape(c->launch, launch, sizeof launch);
    struct stat st;
    if (stat(g->img, &st) == 0) {
        snprintf(out, size,
                 "{\"label\":\"%s\",\"rompath\":\"%s\",\"imgpath\":\"%s\",\"launch\":\"%s\",\"type\":5}",
                 label, rom, img, launch);
    } else {
        snprintf(out, size, "{\"label\":\"%s\",\"rompath\":\"%s\",\"launch\":\"%s\",\"type\":5}",
                 label, rom, launch);
    }
}

#ifdef __EMSCRIPTEN__

int launch_game(const Console *c, const Game *g)
{
    (void)c;
    (void)g;
    return 0; /* the browser only shows what would happen */
}

#else

/* Not tested on the device yet. */
int launch_game(const Console *c, const Game *g)
{
    char cmd[2048];
    launch_command(c, g, cmd, sizeof cmd);
    FILE *f = fopen(CMD_TO_RUN, "w");
    if (!f) return -1;
    fprintf(f, "%s\n", cmd);
    fclose(f);
    sync(); /* make sure it's on the card before FunyunOS exits */

    /* Put the new entry on top of the recents list Onion is using. */
    struct stat st;
    const char *list = stat(SHOW_RECENTS, &st) == 0 ? RECENTS : RECENTS_HIDDEN;
    char entry[4096];
    launch_recent_entry(c, g, entry, sizeof entry);
    char tmp[] = "/tmp/funyun-recents.json";
    FILE *out = fopen(tmp, "w");
    if (out) {
        fprintf(out, "%s\n", entry);
        FILE *in = fopen(list, "r");
        if (in) {
            char buf[4096];
            size_t n;
            while ((n = fread(buf, 1, sizeof buf, in)) > 0) fwrite(buf, 1, n, out);
            fclose(in);
        }
        fclose(out);
        rename(tmp, list); /* /tmp and the SD card differ: fall back to copying */
        if (stat(tmp, &st) == 0) {
            FILE *src = fopen(tmp, "r"), *dst = fopen(list, "w");
            if (src && dst) {
                char buf[4096];
                size_t n;
                while ((n = fread(buf, 1, sizeof buf, src)) > 0) fwrite(buf, 1, n, dst);
            }
            if (src) fclose(src);
            if (dst) fclose(dst);
            remove(tmp);
        }
    }
    return 0;
}

#endif
