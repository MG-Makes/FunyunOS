/* Made by tools/make_character.py. Don't edit by hand. */
#ifndef FUNYUN_SPRITES_H
#define FUNYUN_SPRITES_H

#include <stdint.h>

#include "platform.h"

enum { ANIM_STAND, ANIM_BLINK, ANIM_WAVE, ANIM_WALK, ANIM_RUN, ANIM_FAST, ANIM_SKID, ANIM_REBOUND, ANIM_TAKEOFF, ANIM_RISE, ANIM_APEX, ANIM_FALL, ANIM_SQUASH, ANIM_SPRING, ANIM_SPIN, ANIM_UNTUCK, ANIM_DOORIN, ANIM_DOOROUT, ANIM_PIPE, ANIM_CELEBRATE, ANIM_DROPIN, ANIM_PUNCH, ANIM_DROPTHRU, ANIM_CAPTIP, ANIM_WOBBLE, ANIM_PANIC };

/* A row of same-coloured pixels, in half-size pixels from between the feet. */
typedef struct { int8_t x, y; uint8_t len, colour; } SpriteRun;
typedef struct { uint32_t first, count; } SpriteFrame;
/* faces: 3 if there are normal, happy and heart versions, else 1. */
typedef struct { uint16_t first, frames, faces; } SpriteAnim;

extern const Color sprite_palette[];
extern const SpriteRun sprite_runs[];
extern const SpriteFrame sprite_frames[];
extern const SpriteAnim sprite_anims[];

#endif
