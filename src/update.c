#define _GNU_SOURCE /* POSIX_SPAWN_USEVFORK */
#include "update.h"

#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "library.h"

#ifndef __EMSCRIPTEN__
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <spawn.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/wait.h>
#include <unistd.h>
extern char **environ;
#endif

#define RELEASE_URL "https://api.github.com/repos/MG-Makes/FunyunOS/releases/latest"
/* with a file called testing.txt in the app folder: where releases are tried first */
#define TEST_URL "https://api.github.com/repos/MG-Makes/FunyunOS-update-test/releases/latest"
#define FIRST_CHECK 5.0f   /* seconds after opening, so it doesn't slow the start */
#define TRY_AGAIN 30.0f    /* Wi-Fi can say it's connected before it works */
#define TRIES 3
#define WORKS_AFTER 4.0f    /* seconds a new version must run to count as working */
#define ANSWER_MAX (256 * 1024)
#define TEST_MARK " test"   /* after the version in update.txt, when it came from TEST_URL */

static UpdateState state;
static bool testing;       /* there is a testing.txt */
static UpdateError error;
static UpdateRelease release;
static char known[16];     /* the newest version we've heard of, "" for none */
static float next_check;   /* seconds until checking by itself */
static int tries_left;
static bool cancelled;
static char failed_version[16];
static char trying[16];    /* this version was just installed and hasn't said it works */
static float ran;          /* seconds since opening */
static bool just_installed;

/* ---- versions -------------------------------------------------------------- */

bool update_parse_version(const char *s, int out[3])
{
    if (*s == 'v' || *s == 'V') s++;
    for (int i = 0; i < 3; i++) {
        if (!isdigit((unsigned char)*s)) return false;
        int n = 0, digits = 0;
        while (isdigit((unsigned char)*s)) {
            if (++digits > 4) return false;
            n = n * 10 + (*s++ - '0');
        }
        out[i] = n;
        if (i < 2 && *s++ != '.') return false;
    }
    return *s == 0;
}

int update_compare(const char *a, const char *b)
{
    int x[3] = {0}, y[3] = {0};
    if (!update_parse_version(a, x) || !update_parse_version(b, y)) return 0;
    for (int i = 0; i < 3; i++)
        if (x[i] != y[i]) return x[i] - y[i];
    return 0;
}

/* ---- GitHub's answer ------------------------------------------------------- */

/* A small JSON reader. Each function moves *p past what it read and returns
 * false when the text isn't what it should be. */
static void skip_space(const char **p)
{
    while (**p == ' ' || **p == '\t' || **p == '\n' || **p == '\r') (*p)++;
}

static bool take(const char **p, char c)
{
    skip_space(p);
    if (**p != c) return false;
    (*p)++;
    return true;
}

static int hex4(const char *s)
{
    int v = 0;
    for (int i = 0; i < 4; i++) {
        int c = tolower((unsigned char)s[i]);
        if (!isxdigit(c)) return -1;
        v = v * 16 + (isdigit(c) ? c - '0' : c - 'a' + 10);
    }
    return v;
}

/* A string, cut to fit. Letters our font doesn't have are left out, except the
 * curly quotes, dashes and dots, which have a plain twin. out may be NULL. */
static bool read_string(const char **p, char *out, size_t size)
{
    if (!take(p, '"')) return false;
    size_t n = 0;
    const char *s = *p;
    while (*s != '"') {
        unsigned c = (unsigned char)*s++;
        if (c < 32) return false; /* also the end of the text */
        if (c == '\\') {
            c = (unsigned char)*s++;
            if (c == 'n') c = '\n';
            else if (c == 't') c = ' ';
            else if (c == 'r' || c == 'b' || c == 'f') c = 0;
            else if (c == 'u') {
                int v = hex4(s);
                if (v < 0) return false;
                c = v < 32 && v != '\n' ? 0 : (unsigned)v;
                s += 4;
            } else if (c != '"' && c != '\\' && c != '/') return false;
        } else if (c >= 0x80) { /* UTF-8 */
            int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
            c &= 0x3Fu >> more;
            for (; more > 0 && ((unsigned char)*s & 0xC0) == 0x80; more--) c = c << 6 | ((unsigned char)*s++ & 0x3Fu);
        }
        const char *plain = NULL;
        char one[2] = {0, 0};
        if (c == 0x2018 || c == 0x2019) plain = "'";
        else if (c == 0x201C || c == 0x201D) plain = "\"";
        else if (c == 0x2013 || c == 0x2014 || c == 0x2022) plain = "-";
        else if (c == 0x2026) plain = "...";
        else if (c == 0xA0) plain = " ";
        else if (c == '\n' || (c >= 32 && c < 127)) { one[0] = (char)c; plain = one; }
        for (; out && plain && *plain && n + 1 < size; plain++) out[n++] = *plain;
    }
    if (out && size) out[n] = 0;
    *p = s + 1;
    return true;
}

static bool skip_value(const char **p, int depth)
{
    skip_space(p);
    if (**p == '"') return read_string(p, NULL, 0);
    if (**p == '{' || **p == '[') {
        char end = **p == '{' ? '}' : ']';
        if (depth > 20) return false;
        (*p)++;
        if (take(p, end)) return true;
        do {
            if (end == '}' && (!read_string(p, NULL, 0) || !take(p, ':'))) return false;
            if (!skip_value(p, depth + 1)) return false;
        } while (take(p, ','));
        return take(p, end);
    }
    const char *start = *p;
    while (isalnum((unsigned char)**p) || **p == '-' || **p == '+' || **p == '.') (*p)++;
    return *p > start;
}

static bool read_yes(const char **p, bool *yes)
{
    skip_space(p);
    *yes = **p == 't';
    return skip_value(p, 0);
}

typedef struct { char name[64], url[300], digest[80]; long size; } Asset;

static bool read_asset(const char **p, Asset *a)
{
    memset(a, 0, sizeof *a);
    if (!take(p, '{')) return false;
    if (take(p, '}')) return true;
    do {
        char key[32];
        if (!read_string(p, key, sizeof key) || !take(p, ':')) return false;
        skip_space(p);
        bool text = **p == '"', ok;
        if (text && !strcmp(key, "name")) ok = read_string(p, a->name, sizeof a->name);
        else if (text && !strcmp(key, "browser_download_url")) ok = read_string(p, a->url, sizeof a->url);
        else if (text && !strcmp(key, "digest")) ok = read_string(p, a->digest, sizeof a->digest);
        else {
            if (!strcmp(key, "size")) a->size = strtol(*p, NULL, 10);
            ok = skip_value(p, 0);
        }
        if (!ok) return false;
    } while (take(p, ','));
    return take(p, '}');
}

/* Release notes are written in Markdown: takes out its marks, in place. Empty
 * lines go too, except above a heading. */
static void plain_notes(char *s)
{
    char *first = s, *out = s;
    bool start = true;
    while (*s) {
        if (start) {
            while (*s == ' ' || *s == '\n') s++;
            if (*s == '#' && out > first) *out++ = '\n';
            while (*s == '#' || *s == '>') s++;
            while (*s == ' ') s++;
            if ((*s == '*' || *s == '+') && s[1] == ' ') *s = '-';
            start = false;
            continue;
        }
        if (*s == '`') { s++; continue; }
        if (*s == '*' && s[1] == '*') { s += 2; continue; }
        if (*s == '!' && s[1] == '[') { s++; continue; }
        if (*s == '[') { /* [words](address): keep the words */
            char *end = strchr(s, ']'), *close = end && end[1] == '(' ? strchr(end, ')') : NULL;
            if (close && !memchr(s, '\n', (size_t)(close - s))) {
                size_t n = (size_t)(end - s - 1);
                memmove(out, s + 1, n);
                out += n;
                s = close + 1;
                continue;
            }
        }
        start = *s == '\n';
        *out++ = *s++;
    }
    while (out > first && (out[-1] == '\n' || out[-1] == ' ')) out--;
    *out = 0;
}

bool update_read_release(const char *json, UpdateRelease *out, UpdateError *why)
{
    char tag[32] = "";
    bool draft = false, pre = false, more;
    static Asset assets[16];
    int count = 0;
    memset(out, 0, sizeof *out);
    *why = UPDATE_BAD_ANSWER;
    const char *p = json;
    if (!take(&p, '{')) return false;
    do {
        char key[32];
        if (!read_string(&p, key, sizeof key) || !take(&p, ':')) return false;
        skip_space(&p);
        bool ok;
        if (!strcmp(key, "tag_name") && *p == '"') ok = read_string(&p, tag, sizeof tag);
        else if (!strcmp(key, "body") && *p == '"') ok = read_string(&p, out->notes, sizeof out->notes);
        else if (!strcmp(key, "draft")) ok = read_yes(&p, &draft);
        else if (!strcmp(key, "prerelease")) ok = read_yes(&p, &pre);
        else if (!strcmp(key, "assets") && *p == '[') {
            p++;
            ok = true;
            if (!take(&p, ']')) {
                do {
                    Asset a;
                    if (!read_asset(&p, &a)) return false;
                    if (count < 16) assets[count++] = a;
                } while (take(&p, ','));
                ok = take(&p, ']');
            }
        } else ok = skip_value(&p, 0);
        if (!ok) return false;
        more = take(&p, ',');
    } while (more);
    int v[3];
    if (!take(&p, '}') || draft || pre || !update_parse_version(tag, v)) return false;
    snprintf(out->version, sizeof out->version, "%d.%d.%d", v[0], v[1], v[2]);
    plain_notes(out->notes);

    char want[64], want_sig[64];
    snprintf(want, sizeof want, "FunyunOS-%s.zip", out->version);
    snprintf(want_sig, sizeof want_sig, "%s.sig", want);
    *why = UPDATE_NOT_READY;
    for (int i = 0; i < count; i++)
        if (!strcmp(assets[i].name, want_sig) && !strncmp(assets[i].url, "https://github.com/", 19))
            snprintf(out->sig_url, sizeof out->sig_url, "%s", assets[i].url);
    if (!out->sig_url[0]) return false;
    for (int i = 0; i < count; i++) {
        const Asset *a = &assets[i];
        if (strcmp(a->name, want)) continue;
        if (strncmp(a->url, "https://github.com/", 19) || strncmp(a->digest, "sha256:", 7)) return false;
        const char *sum = a->digest + 7;
        if (strlen(sum) != 64 || strspn(sum, "0123456789abcdef") != 64) return false;
        if (a->size <= 0 || a->size > 200L * 1024 * 1024) return false;
        snprintf(out->url, sizeof out->url, "%s", a->url);
        snprintf(out->sha256, sizeof out->sha256, "%s", sum);
        out->size = a->size;
        return true;
    }
    return false;
}

/* ---- asking ---------------------------------------------------------------- */

typedef struct { bool ok; UpdateError error; UpdateRelease release; int curl, http; } Answer;
static Answer answer; /* the background thread's, until it says it's done */

#ifdef __EMSCRIPTEN__
static float fake_wait;
static char fake[8] = "none";
static bool fake_download;
static long got_bytes;

void update_test_answer(const char *a) { snprintf(fake, sizeof fake, "%s", a); }
void update_test_testing(bool on) { testing = on; }

void update_start(void)
{
    next_check = 2;
    tries_left = 1;
}

static bool ask(void)
{
    fake_wait = 1.5f;
    fake_download = false;
    return true;
}

static bool fetch(void)
{
    fake_wait = 6;
    fake_download = true;
    got_bytes = 0;
    return true;
}

static bool answered(float dt)
{
    fake_wait -= dt;
    if (fake_download) {
        got_bytes = fake_wait > 2 ? (long)((6 - fake_wait) / 4 * release.size) : release.size;
        state = fake_wait > 2 ? UPDATE_DOWNLOADING : UPDATE_PREPARING;
        memset(&answer, 0, sizeof answer);
        answer.ok = !fake[0] || !isdigit((unsigned char)fake[strlen(fake) - 1]);
        answer.error = (UpdateError)(atoi(fake + 3) % UPDATE_ERRORS);
        return fake_wait <= (answer.ok ? 0 : 2) || cancelled;
    }
    if (fake_wait > 0) return false;
    int v[3];
    memset(&answer, 0, sizeof answer);
    update_parse_version(FUNYUN_VERSION, v);
    answer.ok = !isdigit((unsigned char)fake[0]);
    if (!answer.ok) answer.error = (UpdateError)(atoi(fake) % UPDATE_ERRORS);
    snprintf(answer.release.version, sizeof answer.release.version, "%d.%d.%d", v[0], v[1] + !strncmp(fake, "new", 3), v[2]);
    answer.release.size = 7195926;
    snprintf(answer.release.notes, sizeof answer.release.notes, "%s",
             "This is a pretend version, to try out this screen in the browser.\n"
             "- The computer on the desk tells you when there's a new version.\n"
             "- Setup has an Updates row. It shows what's new, like this.\n"
             "- The Wi-Fi symbol in the corner shows how strong the signal is.\n"
             "- Your name on the backpack is drawn in block letters.\n"
             "- The phone has a new curly cord.\n"
             "- When you jump, the room behind the desk moves too.\n"
             "- This last line is here so there's something to scroll down to.");
    return true;
}

static void confirm(void) {}
static void end_program(void) {}
void update_stop(void) {}
#else
static char app_dir[PATH_MAX] = SDCARD "/App/FunyunOS";
static char tmp_dir[PATH_MAX] = "/tmp";
static char curl_path[PATH_MAX] = SDCARD "/.tmp_update/bin/curl";
static time_t test_now;

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pid_t running_pid;        /* these under the lock */
static bool finished, stopping, preparing;
static long got_bytes;

static void in_dir(char *out, size_t size, const char *dir, const char *name) { snprintf(out, size, "%s/%s", dir, name); }

/* The clock is wrong for certain when it's before this was built. */
static bool before_build(void)
{
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    char month[4] = "";
    struct tm tm;
    memset(&tm, 0, sizeof tm);
    if (sscanf(__DATE__, "%3s %d %d", month, &tm.tm_mday, &tm.tm_year) != 3) return false;
    const char *at = strstr(months, month);
    tm.tm_mon = at ? (int)(at - months) / 3 : 0;
    tm.tm_year -= 1900;
    return (test_now ? test_now : time(NULL)) < mktime(&tm) - 2 * 86400;
}

/* Runs a program without a shell and waits for it. Its words go to the files
 * out and err. watch: a file that's growing, to keep got_bytes up to date.
 * Returns what it returned, or -1 if it couldn't start or was stopped. */
static int run(const char *path, char *const args[], const char *out, const char *err, const char *watch)
{
    /* Onion's sound helper is loaded into us; others must not get it. */
    int n = 0;
    while (environ[n]) n++;
    char **env = calloc((size_t)n + 1, sizeof *env);
    if (!env) return -1;
    for (int i = 0, k = 0; i < n; i++)
        if (strncmp(environ[i], "LD_PRELOAD=", 11)) env[k++] = environ[i];
    /* nor the screen and sound we have open */
    for (int fd = 3; fd < 64; fd++) {
        int flags = fcntl(fd, F_GETFD);
        if (flags >= 0) fcntl(fd, F_SETFD, flags | FD_CLOEXEC);
    }
    posix_spawn_file_actions_t files;
    posix_spawn_file_actions_init(&files);
    posix_spawn_file_actions_addopen(&files, 0, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_addopen(&files, 1, out, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    posix_spawn_file_actions_addopen(&files, 2, err, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    posix_spawnattr_t attr;
    posix_spawnattr_init(&attr);
    /* its own group, so stopping it also stops what it started */
    short flags = POSIX_SPAWN_SETPGROUP;
#ifdef POSIX_SPAWN_USEVFORK /* don't copy our memory: that would slow a frame */
    flags |= POSIX_SPAWN_USEVFORK;
#endif
    posix_spawnattr_setflags(&attr, flags);
    posix_spawnattr_setpgroup(&attr, 0);
    int result = -1, status = 0;
    pid_t pid = 0;
    pthread_mutex_lock(&lock);
    bool started = !stopping && posix_spawn(&pid, path, &files, &attr, args, env) == 0;
    running_pid = started ? pid : 0;
    pthread_mutex_unlock(&lock);
    while (started) {
        struct stat st;
        usleep(50000);
        bool grew = watch && stat(watch, &st) == 0;
        pthread_mutex_lock(&lock); /* so end_program never ends some other program */
        if (grew) got_bytes = (long)st.st_size;
        pid_t got = waitpid(pid, &status, WNOHANG);
        if (got) running_pid = 0;
        pthread_mutex_unlock(&lock);
        if (!got) continue;
        if (got == pid && WIFEXITED(status) && WEXITSTATUS(status) < 126) result = WEXITSTATUS(status);
        break;
    }
    posix_spawn_file_actions_destroy(&files);
    posix_spawnattr_destroy(&attr);
    free(env);
    return result;
}

static void end_program(void)
{
    pthread_mutex_lock(&lock);
    stopping = true;
    if (running_pid > 0) kill(-running_pid, SIGKILL);
    pthread_mutex_unlock(&lock);
}

/* Asks curl for one address. Certificates are always checked; never add -k. */
static int run_curl(const char *url, const char *to, const char *max_size, bool big, const char *code, const char *err)
{
    char ca[PATH_MAX];
    in_dir(ca, sizeof ca, app_dir, "cacert.pem");
    if (access(ca, R_OK) || access(curl_path, X_OK)) return -1;
    /* -q: no settings file; -g: the address as it is. A big file may take as
     * long as it likes, but not stand still for half a minute. */
    char *args[] = {"curl", "-q", "-g", "-sS", "--proto", "=https", "-L", "--proto-redir", "=https", "--max-redirs", "3",
                    "--connect-timeout", "10", big ? "--speed-time" : "--max-time", big ? "30" : "25",
                    "--speed-limit", big ? "500" : "1", "--max-filesize", (char *)max_size, "--cacert", ca,
                    "-o", (char *)to, "-w", "%{http_code}", "--url", (char *)url, NULL};
    return run(curl_path, args, code, err, big ? to : NULL);
}

/* The start of a file, as text to free. NULL if it isn't there. */
static char *read_start(const char *path, size_t max)
{
    FILE *f = fopen(path, "rb");
    char *s = f ? malloc(max + 1) : NULL;
    if (s) s[fread(s, 1, max, f)] = 0;
    if (f) fclose(f);
    return s;
}

static UpdateError why_failed(int curl, const char *said)
{
    switch (curl) {
    case 35: case 51: case 60: /* the safe connection */
        if (before_build() || (said && (strstr(said, "not yet valid") || strstr(said, "expired")))) return UPDATE_BAD_DATE;
        return curl == 35 ? UPDATE_NO_NETWORK : UPDATE_UNSAFE;
    case -1: case 2: case 4: case 23: case 27: case 77: return UPDATE_BROKEN;
    case 63: return UPDATE_BAD_ANSWER;
    default: return UPDATE_NO_NETWORK;
    }
}

/* Where a program's words go until we've read them. */
static char code_path[PATH_MAX], err_path[PATH_MAX];

static void begin(void)
{
#ifdef __linux__
    setpriority(PRIO_PROCESS, 0, 15); /* this thread and what it runs: the game goes first */
#endif
    in_dir(code_path, sizeof code_path, tmp_dir, "funyunos_update.code");
    in_dir(err_path, sizeof err_path, tmp_dir, "funyunos_update.err");
    memset(&answer, 0, sizeof answer);
}

static void finish(void)
{
    remove(code_path);
    remove(err_path);
    pthread_mutex_lock(&lock);
    finished = true;
    pthread_mutex_unlock(&lock);
}

/* One request. False, with answer.error set, unless GitHub sent the file. */
static bool get(const char *url, const char *to, const char *max_size, bool big)
{
    answer.curl = run_curl(url, to, max_size, big, code_path, err_path);
    char *http = read_start(code_path, 8), *said = read_start(err_path, 2000);
    answer.http = http ? atoi(http) : 0;
    if (answer.curl) answer.error = why_failed(answer.curl, said);
    else if (answer.http == 403 || answer.http == 429) answer.error = UPDATE_BUSY;
    else if (answer.http != 200) answer.error = UPDATE_BAD_ANSWER;
    free(http);
    free(said);
    return !answer.curl && answer.http == 200;
}

static void *check(void *unused)
{
    (void)unused;
    char json[PATH_MAX];
    begin();
    in_dir(json, sizeof json, tmp_dir, "funyunos_update.json");
    remove(json);
    if (get(testing ? TEST_URL : RELEASE_URL, json, "1000000", false)) {
        char *text = read_start(json, ANSWER_MAX);
        answer.error = UPDATE_BAD_ANSWER;
        answer.ok = text && update_read_release(text, &answer.release, &answer.error);
        /* a release that's no newer doesn't need a zip we can use */
        if (answer.error == UPDATE_NOT_READY && update_compare(answer.release.version, FUNYUN_VERSION) <= 0) answer.ok = true;
        free(text);
    }
    remove(json);
    if (answer.ok) {
        /* the newest version, only written when it changes */
        char path[PATH_MAX], part[PATH_MAX];
        in_dir(path, sizeof path, app_dir, "update.txt");
        in_dir(part, sizeof part, app_dir, "update.tmp");
        char *old = read_start(path, 30), line[32];
        snprintf(line, sizeof line, "%s%s\n", answer.release.version, testing ? TEST_MARK : "");
        if (!old || strcmp(old, line)) {
            FILE *f = fopen(part, "w");
            if (f) {
                bool good = fputs(line, f) >= 0;
                good = fclose(f) == 0 && good;
                if (!good || rename(part, path)) remove(part);
            }
        }
        free(old);
        in_dir(path, sizeof path, tmp_dir, "funyunos_checked");
        FILE *f = fopen(path, "w"); /* gone when the Miyoo is turned off */
        if (f) fclose(f);
    }
    finish();
    return NULL;
}

/* Downloads `release` into .update, then has update.sh check and unpack it. */
static void *download(void *unused)
{
    (void)unused;
    char dir[PATH_MAX], zip[PATH_MAX], sig[PATH_MAX], script[PATH_MAX], size[24];
    begin();
    in_dir(dir, sizeof dir, app_dir, ".update");
    in_dir(zip, sizeof zip, app_dir, ".update/FunyunOS.zip");
    in_dir(sig, sizeof sig, app_dir, ".update/FunyunOS.zip.sig");
    in_dir(script, sizeof script, app_dir, "update.sh");
    snprintf(size, sizeof size, "%ld", release.size);
    mkdir(dir, 0755);
    /* room for the zip, what's in it and a copy of what it replaces;
     * update.sh looks again when it knows how big they are */
    struct statvfs disk;
    if (statvfs(dir, &disk) == 0 && (double)disk.f_bavail * disk.f_frsize < release.size * 3.5 + 4e6) {
        answer.error = UPDATE_CARD_FULL;
    } else if (get(release.sig_url, sig, "1000", false) && get(release.url, zip, size, true)) {
        pthread_mutex_lock(&lock);
        preparing = true;
        pthread_mutex_unlock(&lock);
        char *args[] = {"sh", script, "prepare", release.version, size, release.sha256, NULL};
        int said = run("/bin/sh", args, code_path, err_path, NULL);
        answer.ok = said == 0;
        answer.error = said == 22 ? UPDATE_UNSIGNED : said == 23 ? UPDATE_CARD_FULL
                     : said == 20 || said == 21 || said == 24 ? UPDATE_DAMAGED : UPDATE_BROKEN;
        answer.http = said;
        char *words = said ? read_start(err_path, 300) : NULL;
        if (words && *words) printf("Update: update.sh says: %s\n", words);
        free(words);
    } else if (answer.curl == 23) answer.error = UPDATE_CARD_FULL; /* couldn't write the file */
    else if (answer.curl == 63) answer.error = UPDATE_DAMAGED;     /* bigger than GitHub said */
    if (!answer.ok) {
        remove(zip);
        remove(sig);
    }
    finish();
    return NULL;
}

void update_start(void)
{
    char path[PATH_MAX];
    int v[3];
    in_dir(path, sizeof path, app_dir, "testing.txt");
    testing = access(path, F_OK) == 0;
    if (testing) printf("Update: looking for test versions, because there's a testing.txt\n");
    in_dir(path, sizeof path, app_dir, "update.txt");
    char *s = read_start(path, 30);
    if (s) {
        /* one heard of in the other place doesn't count */
        s[strcspn(s, "\r\n")] = 0;
        char *mark = strstr(s, TEST_MARK);
        if (mark) *mark = 0;
        if (!mark != !testing) *s = 0;
    }
    if (s && update_parse_version(s, v)) snprintf(known, sizeof known, "%d.%d.%d", v[0], v[1], v[2]);
    free(s);
    in_dir(path, sizeof path, tmp_dir, "funyunos_checked");
    tries_left = access(path, F_OK) ? TRIES : 0;
    next_check = FIRST_CHECK;

    /* how the last update went: "<word> <version>", see update.sh */
    char word[12] = "", version[16] = "";
    in_dir(path, sizeof path, app_dir, ".update/state");
    s = read_start(path, 40);
    failed_version[0] = trying[0] = 0;
    ran = 0;
    if (s && sscanf(s, "%11s %15s", word, version) == 2 && update_parse_version(version, v)) {
        if (!strcmp(word, "failed")) snprintf(failed_version, sizeof failed_version, "%s", version);
        if (!strcmp(word, "trying")) snprintf(trying, sizeof trying, "%s", version);
    }
    free(s);
}

/* Tells update.sh that this version works. */
static void confirm(void)
{
    char path[PATH_MAX], part[PATH_MAX];
    in_dir(path, sizeof path, app_dir, ".update/state");
    in_dir(part, sizeof part, app_dir, ".update/state.tmp");
    FILE *f = fopen(part, "w");
    if (!f) return;
    bool good = fprintf(f, "done %s\n", trying) > 0;
    good = fclose(f) == 0 && good;
    if (!good || rename(part, path)) remove(part);
}

static bool start_thread(void *(*job)(void *))
{
    pthread_t t;
    pthread_attr_t attr;
    pthread_mutex_lock(&lock);
    finished = stopping = preparing = false;
    got_bytes = 0;
    pthread_mutex_unlock(&lock);
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    bool ok = pthread_create(&t, &attr, job, NULL) == 0;
    pthread_attr_destroy(&attr);
    return ok;
}

static bool ask(void) { return start_thread(check); }
static bool fetch(void) { return start_thread(download); }

static bool answered(float dt)
{
    (void)dt;
    pthread_mutex_lock(&lock);
    bool done = finished;
    if (state == UPDATE_DOWNLOADING && preparing) state = UPDATE_PREPARING;
    pthread_mutex_unlock(&lock);
    return done;
}

void update_stop(void) { end_program(); }

void update_test_setup(const char *app, const char *tmp, const char *curl, time_t now)
{
    snprintf(app_dir, sizeof app_dir, "%s", app);
    snprintf(tmp_dir, sizeof tmp_dir, "%s", tmp);
    snprintf(curl_path, sizeof curl_path, "%s", curl);
    test_now = now;
    state = UPDATE_IDLE;
    known[0] = 0;
}
#endif

/* ---- for the game ---------------------------------------------------------- */

static void fail(UpdateError e)
{
    state = UPDATE_FAILED;
    error = e;
}

static bool working(void) { return state == UPDATE_CHECKING || state == UPDATE_DOWNLOADING || state == UPDATE_PREPARING; }

void update_check(int wifi)
{
    if (working() || state == UPDATE_READY) return;
    if (wifi <= 0) {
        fail(wifi < 0 ? UPDATE_NO_RADIO : UPDATE_NO_WIFI);
        return;
    }
    state = UPDATE_CHECKING;
    if (!ask()) fail(UPDATE_BROKEN);
}

void update_download(int wifi)
{
    if (state != UPDATE_NEWER) return;
    if (wifi <= 0) {
        fail(UPDATE_NO_WIFI);
        return;
    }
    cancelled = false;
    state = UPDATE_DOWNLOADING;
    if (!fetch()) fail(UPDATE_BROKEN);
}

void update_cancel(void)
{
    if (state != UPDATE_DOWNLOADING) return;
    cancelled = true;
    end_program();
}

long update_got(void)
{
#ifndef __EMSCRIPTEN__
    pthread_mutex_lock(&lock);
#endif
    long n = got_bytes;
#ifndef __EMSCRIPTEN__
    pthread_mutex_unlock(&lock);
#endif
    return n;
}

void update_tick(float dt, int wifi)
{
    if (trying[0] && (ran += dt) >= WORKS_AFTER) {
        confirm();
        printf("Update: version %s works\n", trying);
        trying[0] = 0;
        just_installed = true;
    }
    if (working()) {
        bool checking = state == UPDATE_CHECKING;
        if (!answered(dt)) return;
        if (!checking) {
            if (answer.ok) state = UPDATE_READY;
            else if (cancelled) state = UPDATE_NEWER;
            else fail(answer.error);
            if (answer.ok) printf("Update: %s is ready to install\n", release.version);
            else if (cancelled) printf("Update: download cancelled\n");
            else printf("Update: %s (curl %d, then %d)\n", update_error_text(0), answer.curl, answer.http);
        } else if (answer.ok) {
            release = answer.release;
            snprintf(known, sizeof known, "%s", release.version);
            state = update_compare(release.version, FUNYUN_VERSION) > 0 ? UPDATE_NEWER : UPDATE_CURRENT;
            tries_left = 0;
            printf("Update check: the newest version is %s\n", release.version);
        } else {
            fail(answer.error);
            next_check = TRY_AGAIN;
            printf("Update check: didn't work (%s curl %d, http %d)\n", update_error_text(0), answer.curl, answer.http);
        }
        fflush(stdout);
        return;
    }
    if (tries_left <= 0) return;
    if (next_check > 0) next_check -= dt;
    if (next_check > 0 || wifi <= 0) return;
    tries_left--;
    update_check(wifi);
}

const char *update_failed_version(void) { return failed_version[0] ? failed_version : NULL; }

bool update_just_installed(void)
{
    bool yes = just_installed;
    just_installed = false;
    return yes;
}

UpdateState update_state(void) { return state; }
bool update_testing(void) { return testing; }
const UpdateRelease *update_release(void) { return &release; }
UpdateError update_error(void) { return error; }

const char *update_available(void)
{
    return known[0] && update_compare(known, FUNYUN_VERSION) > 0 ? known : NULL;
}

const char *update_error_text(int line)
{
    static const char *const TEXT[UPDATE_ERRORS][2] = {
        [UPDATE_NO_WIFI] = {"Wi-Fi isn't connected.", "Turn it on in Onion's Settings first."},
        [UPDATE_NO_RADIO] = {"This Miyoo doesn't have Wi-Fi.", "New versions are on the GitHub page."},
        [UPDATE_NO_NETWORK] = {"Can't reach GitHub.", "Check your Wi-Fi and try again."},
        [UPDATE_BAD_DATE] = {"Can't check for updates.", "Check the date."},
        [UPDATE_UNSAFE] = {"Can't connect to GitHub safely.", "Try a different Wi-Fi network."},
        [UPDATE_BUSY] = {"GitHub is busy.", "Try again in an hour."},
        [UPDATE_BAD_ANSWER] = {"GitHub sent an answer I can't read.", "Try again later."},
        [UPDATE_NOT_READY] = {"The new version isn't ready yet.", "Try again later."},
        [UPDATE_BROKEN] = {"The updater can't run.", "Copy FunyunOS to the card again."},
        [UPDATE_CARD_FULL] = {"The card is full.", "Make some room on it and try again."},
        [UPDATE_DAMAGED] = {"The download was damaged.", "Nothing was changed. Try again."},
        [UPDATE_UNSIGNED] = {"This update isn't signed by FunyunOS.", "Nothing was changed. Don't install it."},
    };
    return TEXT[error][line];
}
