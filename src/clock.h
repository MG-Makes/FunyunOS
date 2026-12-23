/* Helps Onion get the Miyoo's clock right (not in the browser). Only when
 * "Set automatically via internet" is on in Tweaks:
 * - Onion tries to set the time once when the Miyoo turns on, and not again
 *   for a while when Wi-Fi was slow. This asks it to try again.
 * - Onion then writes local time to the clock chip, and the next start reads
 *   it as UTC, so it's off by the time zone. This writes it again, as UTC.
 *   RedOnion already does that itself, so there it changes nothing.
 * It also reads the time zone Onion saved, which we don't get when the Miyoo
 * starts in FunyunOS. It never turns Wi-Fi on. */
#ifndef FUNYUN_CLOCK_H
#define FUNYUN_CLOCK_H

void clock_start(void); /* the time zone, before anything reads the time */
void clock_tick(float dt, int strength); /* strength is desk_wifi() */

void clock_test_setup(const char *sd, const char *tmp, const char *chip); /* for the tests */

#endif
