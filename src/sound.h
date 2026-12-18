/* Short sound effects, made from simple waves at run time, so no sound
 * files ship with FunyunOS. */
#ifndef FUNYUN_SOUND_H
#define FUNYUN_SOUND_H

#include <stdint.h>

typedef enum {
    SND_JUMP,   /* a rising blip */
    SND_JUMP2,  /* the double jump: higher */
    SND_LAND,   /* a soft thump */
    SND_TICK,   /* a new thing in front of you */
    SND_DOOR,   /* going through a door: two notes */
    SND_PIPE,   /* down a pipe: a falling sweep */
    SND_PICK,   /* a game chosen: four rising notes */
    SND_DIE,    /* the die rolling: quick clicks */
    SND_OPEN,   /* search opens */
    SND_BONK,   /* a letter that doesn't fit in your name */
    SND_COUNT
} Sound;

void sound_play(Sound s);

/* Fills out with frames of mono 16-bit sound at rate per second. Called by
 * the platform from its audio callback. */
void sound_mix(int16_t *out, int frames, int rate);

#endif
