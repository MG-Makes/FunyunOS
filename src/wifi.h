/* Turns Wi-Fi on and off, only when you press the button in Setup. Networks
 * and passwords stay in Onion's own Settings.
 *
 * It does what Onion's menu does: change "wifi" in system.json, then run
 * Onion's update_networking.sh, which starts or stops everything. */
#ifndef FUNYUN_WIFI_H
#define FUNYUN_WIFI_H

#include <stdbool.h>

typedef enum {
    WIFI_NONE,                 /* a Miyoo without Wi-Fi */
    WIFI_OFF, WIFI_STOPPING,
    WIFI_STARTING,             /* turned on a moment ago, still connecting */
    WIFI_ALONE,                /* on, but not connected to a network */
    WIFI_CONNECTED,
    WIFI_HOTSPOT               /* Onion's hotspot is using it: hands off */
} WifiState;

/* strength is desk_wifi(): -1 no Wi-Fi, 0 not connected, 1 to 3. */
void wifi_look(void); /* reads the setting: call when Setup opens */
void wifi_tick(float dt, int strength);
WifiState wifi_state(void);
bool wifi_switch(void); /* on or off, whichever it isn't. False if it couldn't. */

void wifi_test_setup(const char *sd, const char *tmp); /* for the tests */

#endif
