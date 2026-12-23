#include "clock.h"

#ifdef __EMSCRIPTEN__
void clock_start(void) {}
void clock_tick(float dt, int strength) { (void)dt; (void)strength; }
#else
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "library.h"
#include "program.h"

#define LOOK_EVERY 5.0f
#define FIRST_TRY 15.0f /* seconds connected, so Onion's own try can finish */
#define NEXT_TRY 30.0f
#define TRIES 3         /* each time the Miyoo is turned on */
#define ONION_BUSY 75   /* clock.sh: Onion is already at it */

static char sd_dir[PATH_MAX - 100] = SDCARD, tmp_dir[PATH_MAX - 100] = "/tmp", chip_path[PATH_MAX] = "/dev/rtc0";
static float look_in, try_in = FIRST_TRY;
static pid_t script;
static bool saving;        /* what the script is doing: saving, or syncing */
static long saving_for;    /* the sync it's saving */

static bool exists(const char *dir, const char *name)
{
    char path[PATH_MAX];
    snprintf(path, sizeof path, "%s/%s", dir, name);
    return access(path, F_OK) == 0;
}

/* A number kept in /tmp, so it lasts until the Miyoo is turned off. */
static long note_read(const char *name)
{
    char path[PATH_MAX];
    long n = 0;
    snprintf(path, sizeof path, "%s/%s", tmp_dir, name);
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    if (fscanf(f, "%ld", &n) != 1) n = 0;
    fclose(f);
    return n;
}

static void note_write(const char *name, long n)
{
    char path[PATH_MAX];
    snprintf(path, sizeof path, "%s/%s", tmp_dir, name);
    FILE *f = fopen(path, "w");
    if (!f) return;
    fprintf(f, "%ld\n", n);
    fclose(f);
}

/* When Onion last set the time over the internet, or 0. */
static long synced_at(void)
{
    char path[PATH_MAX];
    struct stat st;
    snprintf(path, sizeof path, "%s/ntp_synced", tmp_dir);
    return stat(path, &st) ? 0 : (long)st.st_mtime;
}

static void read_zone(void)
{
    char path[PATH_MAX], zone[64] = "";
    snprintf(path, sizeof path, "%s/.tmp_update/config/.tz", sd_dir);
    FILE *f = fopen(path, "r");
    if (!f) return;
    if (!fgets(zone, sizeof zone, f)) zone[0] = 0;
    fclose(f);
    zone[strcspn(zone, "\r\n")] = 0;
    if (!zone[0] || strspn(zone, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+-:/_<>.,") != strlen(zone)) return;
    const char *now = getenv("TZ");
    if (now && !strcmp(now, zone)) return;
    setenv("TZ", zone, 1);
    tzset();
    printf("Clock: the time zone is %s\n", zone);
    fflush(stdout);
}

static bool run(const char *what)
{
    char path[PATH_MAX], word[8];
    snprintf(path, sizeof path, "%s/App/FunyunOS/clock.sh", sd_dir);
    snprintf(word, sizeof word, "%s", what);
    if (access(path, R_OK)) return false;
    char *args[] = {"sh", path, word, NULL};
    script = program_start("/bin/sh", args, "/dev/null", "/dev/null");
    return script > 0;
}

static void script_ended(int status)
{
    int code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
    if (saving) {
        note_write("funyunos_clock_saved", saving_for); /* also when it failed: not over and over */
        printf("Clock: %s\n", code == 0 ? "saved the synced time to the clock chip" : "couldn't save to the clock chip");
    } else if (code == ONION_BUSY) {
        try_in = 10;
        return;
    } else {
        note_write("funyunos_clock_tries", note_read("funyunos_clock_tries") + 1);
        printf("Clock: asked Onion to set the time again\n");
    }
    fflush(stdout);
}

void clock_start(void) { read_zone(); }

void clock_tick(float dt, int strength)
{
    if (strength > 0 && try_in > 0) try_in -= dt;
    if ((look_in -= dt) > 0) return;
    look_in = LOOK_EVERY;
    read_zone();
    int status = 0;
    if (script > 0) {
        if (!waitpid(script, &status, WNOHANG)) return;
        script = 0;
        script_ended(status);
    }
    if (!exists(sd_dir, ".tmp_update/config/.ntpState") || access(chip_path, F_OK)) return;
    long at = synced_at();
    if (at) {
        if (at == note_read("funyunos_clock_saved") || time(NULL) < 1704067200) return; /* 2024 */
        saving = true;
        saving_for = at;
        run("save");
    } else if (strength > 0 && try_in <= 0 && note_read("funyunos_clock_tries") < TRIES &&
               !exists(sd_dir, ".tmp_update/config/.hotspotState")) {
        saving = false;
        try_in = NEXT_TRY;
        run("sync");
    }
}

void clock_test_setup(const char *sd, const char *tmp, const char *chip)
{
    snprintf(sd_dir, sizeof sd_dir, "%s", sd);
    snprintf(tmp_dir, sizeof tmp_dir, "%s", tmp);
    snprintf(chip_path, sizeof chip_path, "%s", chip);
    look_in = 0;
    try_in = FIRST_TRY;
    script = 0;
}
#endif
