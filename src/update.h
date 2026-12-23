/* Looks for a newer FunyunOS on GitHub, using Onion's curl in the background,
 * and downloads it when you ask. update.sh (in the app folder) checks the
 * download and installs it at the next start; see there for how.
 *
 * Looking writes only update.txt to the card, the newest version it has heard
 * of, so the desk can say so before (or without) the next check. */
#ifndef FUNYUN_UPDATE_H
#define FUNYUN_UPDATE_H

#include <stdbool.h>
#include <stddef.h>
#include <time.h>

typedef enum {
    UPDATE_IDLE, UPDATE_CHECKING, UPDATE_CURRENT, UPDATE_NEWER, UPDATE_FAILED,
    UPDATE_DOWNLOADING, UPDATE_PREPARING, /* checking and unpacking the download */
    UPDATE_READY                          /* installs when FunyunOS next opens */
} UpdateState;

typedef enum {
    UPDATE_NO_WIFI, UPDATE_NO_RADIO, /* turned off or out of reach; a Miyoo without Wi-Fi */
    UPDATE_NO_NETWORK,  /* GitHub can't be reached */
    UPDATE_BAD_DATE,    /* the certificate check failed because of the clock */
    UPDATE_UNSAFE,      /* ... or for another reason */
    UPDATE_BUSY,        /* GitHub's limit on questions per hour */
    UPDATE_BAD_ANSWER,
    UPDATE_NOT_READY,   /* a newer release without its zip or signature */
    UPDATE_BROKEN,      /* one of our files or Onion's programs is missing */
    UPDATE_CARD_FULL,
    UPDATE_DAMAGED,     /* the download isn't what it should be */
    UPDATE_UNSIGNED,    /* not signed with our key */
    UPDATE_ERRORS
} UpdateError;

/* What GitHub says about the latest release. */
typedef struct {
    char version[16];   /* "0.5.0" */
    char notes[3000];   /* plain text, one paragraph or point per line */
    char url[300], sig_url[300], sha256[65];
    long size;
} UpdateRelease;

/* Call once at the start, then every frame. wifi is desk_wifi(). By itself it
 * checks once each time the Miyoo is turned on, when Wi-Fi is connected. */
void update_start(void);
void update_tick(float dt, int wifi);
void update_stop(void); /* before leaving: ends a check that's still going */

/* Check now, for the Updates screen. */
void update_check(int wifi);
/* Download the version update_check found, and stop doing that. */
void update_download(int wifi);
void update_cancel(void);
/* How much has arrived, in bytes, while UPDATE_DOWNLOADING. */
long update_got(void);
UpdateState update_state(void);
/* Looking for test versions, because App/FunyunOS/testing.txt is there. */
bool update_testing(void);
const UpdateRelease *update_release(void); /* when UPDATE_NEWER */
/* What went wrong, as two short lines, when UPDATE_FAILED. */
UpdateError update_error(void);
const char *update_error_text(int line);
/* The newer version there is, or NULL. */
const char *update_available(void);
/* The version that was put back out because it didn't open, or NULL. */
const char *update_failed_version(void);
/* True once, a few seconds after an update opens for the first time. */
bool update_just_installed(void);

/* The parts, for the tests. */
/* "1.2.3" or "v1.2.3" into three numbers. False for anything else. */
bool update_parse_version(const char *s, int out[3]);
/* More than 0 when a is newer than b. Both must be versions. */
int update_compare(const char *a, const char *b);
/* Reads GitHub's answer. False if it isn't a release we can use; *error says why. */
bool update_read_release(const char *json, UpdateRelease *out, UpdateError *error);
void update_test_setup(const char *app, const char *tmp, const char *curl, time_t now);
/* Browser: what the pretend GitHub says: "new", "none", an error's number, or
 * "new" and a number for an error when you download. */
void update_test_answer(const char *answer);
void update_test_testing(bool on); /* ... and that there is a testing.txt */

#endif
