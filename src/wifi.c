#include "wifi.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "library.h"

#define CONNECT_TIME 25.0f /* seconds before it says it isn't connected */

static bool on, hotspot;
static int strength = -1;
static float connecting; /* seconds left */

static bool set(bool to);
static bool busy(void);

#ifdef __EMSCRIPTEN__
static float pretend;
void wifi_look(void) { if (!busy()) on = strength > 0; }
static bool set(bool to) { (void)to; pretend = 2; return true; }
static bool busy(void) { return pretend > 0; }
static void work(float dt) { if (pretend > 0) pretend -= dt; }
#else
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

#include "program.h"

#define SETTINGS_MAX 4096

static char sd_dir[PATH_MAX - 100] = SDCARD, tmp_dir[PATH_MAX - 100] = "/tmp";
static pid_t script;

/* Where the digit after "wifi": is in system.json, or -1. */
static long find_digit(FILE *f, char *digit)
{
    char s[SETTINGS_MAX];
    size_t n = fread(s, 1, sizeof s - 1, f);
    s[n] = 0;
    char *at = strstr(s, "\"wifi\"");
    if (!at) return -1;
    at += 6;
    at += strspn(at, " \t\r\n");
    if (*at++ != ':') return -1;
    at += strspn(at, " \t\r\n");
    if ((*at != '0' && *at != '1') || !strchr(" \t\r\n,}", at[1]) || !at[1]) return -1;
    *digit = *at;
    return (long)(at - s);
}

static FILE *open_settings(const char *how)
{
    char path[PATH_MAX];
    snprintf(path, sizeof path, "%s/system.json", sd_dir);
    return fopen(path, how);
}

void wifi_look(void)
{
    if (busy()) return;
    char digit = '0', path[PATH_MAX];
    FILE *f = open_settings("rb");
    if (f) {
        if (find_digit(f, &digit) < 0) digit = '0';
        fclose(f);
    }
    on = digit == '1';
    snprintf(path, sizeof path, "%s/.tmp_update/config/.hotspotState", sd_dir);
    hotspot = access(path, F_OK) == 0;
}

static bool set(bool to)
{
    char net[PATH_MAX], path[PATH_MAX], digit;
    snprintf(net, sizeof net, "%s/.tmp_update/script/network/update_networking.sh", sd_dir);
    if (access(net, R_OK)) return false;
    /* Only the one digit is written, so losing power can't damage the rest. */
    FILE *f = open_settings("r+b");
    if (!f) return false;
    long at = find_digit(f, &digit);
    bool good = at >= 0 && fseek(f, at, SEEK_SET) == 0 && fputc(to ? '1' : '0', f) != EOF && fflush(f) == 0;
    if (good) fsync(fileno(f));
    good = fclose(f) == 0 && good;
    if (!good) return false;
    /* Onion's keymon keeps the settings in memory and saves them all when you
     * change the volume: this has it read them again. */
    snprintf(path, sizeof path, "%s/settings_changed", tmp_dir);
    f = fopen(path, "w");
    if (f) fclose(f);
    /* left by Onion's WPS setup, and would keep Wi-Fi from turning off */
    snprintf(path, sizeof path, "%s/dont_restart_wifi", tmp_dir);
    if (!to) remove(path);
    char *args[] = {"sh", net, "check", NULL};
    script = program_start("/bin/sh", args, "/dev/null", "/dev/null");
    printf("Wi-Fi: turning %s%s\n", to ? "on" : "off", script ? "" : " didn't work");
    fflush(stdout);
    return script > 0;
}

static bool busy(void) { return script > 0; }

static void work(float dt)
{
    (void)dt;
    /* it isn't stopped when we close: it has to finish what it started */
    if (script > 0 && waitpid(script, NULL, WNOHANG)) script = 0;
}

void wifi_test_setup(const char *sd, const char *tmp)
{
    snprintf(sd_dir, sizeof sd_dir, "%s", sd);
    snprintf(tmp_dir, sizeof tmp_dir, "%s", tmp);
    script = 0;
    connecting = 0;
}
#endif

void wifi_tick(float dt, int now)
{
    strength = now;
    work(dt);
    if (connecting > 0) connecting -= dt;
}

WifiState wifi_state(void)
{
    if (strength < 0 && !on) return WIFI_NONE;
    if (hotspot) return WIFI_HOTSPOT;
    if (!on) return busy() ? WIFI_STOPPING : WIFI_OFF;
    if (busy()) return WIFI_STARTING;
    if (strength > 0) return WIFI_CONNECTED;
    return connecting > 0 ? WIFI_STARTING : WIFI_ALONE;
}

bool wifi_switch(void)
{
    if (busy() || hotspot || wifi_state() == WIFI_NONE) return false;
    if (!set(!on)) {
        wifi_look();
        return false;
    }
    on = !on;
    connecting = on ? CONNECT_TIME : 0;
    return true;
}
