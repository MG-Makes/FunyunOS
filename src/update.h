/* Looks for a newer FunyunOS on GitHub, using Onion's curl in the background.
 * It only looks: nothing is downloaded or installed.
 *
 * The one thing it writes to the card is update.txt, the newest version it has
 * heard of, so the desk can say so before (or without) the next check. */
#ifndef FUNYUN_UPDATE_H
#define FUNYUN_UPDATE_H

#include <stdbool.h>
#include <stddef.h>
#include <time.h>

typedef enum { UPDATE_IDLE, UPDATE_CHECKING, UPDATE_CURRENT, UPDATE_NEWER, UPDATE_FAILED } UpdateState;

typedef enum {
    UPDATE_NO_WIFI, UPDATE_NO_RADIO, /* turned off or out of reach; a Miyoo without Wi-Fi */
    UPDATE_NO_NETWORK,  /* GitHub can't be reached */
    UPDATE_BAD_DATE,    /* the certificate check failed because of the clock */
    UPDATE_UNSAFE,      /* ... or for another reason */
    UPDATE_BUSY,        /* GitHub's limit on questions per hour */
    UPDATE_BAD_ANSWER,
    UPDATE_NOT_READY,   /* a newer release without its zip */
    UPDATE_BROKEN,      /* curl or cacert.pem is missing */
    UPDATE_ERRORS
} UpdateError;

/* What GitHub says about the latest release. */
typedef struct {
    char version[16];   /* "0.5.0" */
    char notes[3000];   /* plain text, one paragraph or point per line */
    char url[300], sha256[65];
    long size;
} UpdateRelease;

/* Call once at the start, then every frame. wifi is desk_wifi(). By itself it
 * checks once each time the Miyoo is turned on, when Wi-Fi is connected. */
void update_start(void);
void update_tick(float dt, int wifi);
void update_stop(void); /* before leaving: ends a check that's still going */

/* Check now, for the Updates screen. */
void update_check(int wifi);
UpdateState update_state(void);
const UpdateRelease *update_release(void); /* when UPDATE_NEWER */
/* What went wrong, as two short lines, when UPDATE_FAILED. */
UpdateError update_error(void);
const char *update_error_text(int line);
/* The newer version there is, or NULL. */
const char *update_available(void);

/* The parts, for the tests. */
/* "1.2.3" or "v1.2.3" into three numbers. False for anything else. */
bool update_parse_version(const char *s, int out[3]);
/* More than 0 when a is newer than b. Both must be versions. */
int update_compare(const char *a, const char *b);
/* Reads GitHub's answer. False if it isn't a release we can use; *error says why. */
bool update_read_release(const char *json, UpdateRelease *out, UpdateError *error);
void update_test_setup(const char *app, const char *tmp, const char *curl, time_t now);
/* Browser: what the pretend GitHub says: "new", "none" or an error's number. */
void update_test_answer(const char *answer);

#endif
