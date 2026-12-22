/* The background music. A song is an XM tracker file (played by our own small
 * player) or an Ogg Vorbis file (decoded as it plays). Every song repeats
 * forever. The player handles what the songs in web/music/ use in XM files:
 * looped sample waves, the volume column, volume envelopes with sustain and
 * loop, fade out, auto-vibrato, note cut (ECx) and note delay (EDx). Other XM
 * effects are ignored. */
#ifndef FUNYUN_MUSIC_H
#define FUNYUN_MUSIC_H

#include <stdbool.h>

/* Looks in dir for .xm and .ogg files, sorted by name. Returns how many. */
int music_scan(const char *dir);
int music_count(void);
const char *music_file(int i);  /* the file name, like "baby_bear.ogg" */
const char *music_title(int i); /* like "Baby Bear" */

/* Plays song i from the beginning, or stops the music for i < 0. Returns
 * false if it can't be played (then the music is off). */
bool music_select(int i);
int music_current(void); /* -1 when off */

/* How loud the music is, 0 to MUSIC_VOLUME_MAX. The sound effects stay as they are. */
#define MUSIC_VOLUME_MAX 10
#define MUSIC_VOLUME_START 7 /* the songs' own level */
int music_volume(void);
void music_set_volume(int v);

/* The next mono sample of the music, from -1 to 1, at rate samples a second.
 * Called from the audio callback. */
float music_sample(int rate);

#endif
