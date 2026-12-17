/* A small player for XM tracker files (what MilkyTracker saves). It supports
 * what chiptune songs use: looped sample waves, the volume column, volume
 * envelopes with sustain and loop, fade out, auto-vibrato, note cut (ECx) and
 * note delay (EDx). Other effects are ignored. The song repeats forever. */
#ifndef FUNYUN_MUSIC_H
#define FUNYUN_MUSIC_H

#include <stdbool.h>

/* Reads the song from a file. Returns false if the file is missing or not an
 * XM file; then music_sample() stays silent. */
bool music_load(const char *path);

/* The next mono sample of the song, from -1 to 1, at rate samples a second.
 * Called from the audio callback. */
float music_sample(int rate);

#endif
