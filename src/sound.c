#include "sound.h"

#include <string.h>

#include "music.h"
#include "platform.h"

typedef enum { WAVE_SQUARE, WAVE_TRIANGLE, WAVE_NOISE } Wave;

/* One note: a wave sliding from f0 to f1 Hz, starting after delay seconds
 * and fading out over its length. */
typedef struct {
    Wave wave;
    float f0, f1, len, delay, vol;
} Note;

typedef struct {
    Note n;
    float t, phase;
    uint32_t noise;
    int on;
} Voice;

#define VOICES 8
static Voice voices[VOICES];

static void add(Wave w, float f0, float f1, float len, float delay, float vol)
{
    int pick = 0;
    for (int i = 0; i < VOICES; i++) {
        if (!voices[i].on) { pick = i; break; }
        if (voices[i].t > voices[pick].t) pick = i; /* else replace the oldest */
    }
    Voice v = {{w, f0, f1, len, delay, vol}, 0, 0, 0x1234567u, 1};
    voices[pick] = v;
}

/* All effects together, against the music (which this leaves alone). */
#define SFX_VOLUME 0.6f

void sound_play(Sound s)
{
    audio_lock();
    switch (s) {
    case SND_BONK: add(WAVE_SQUARE, 180, 90, 0.12f, 0, 0.16f); break;
    case SND_JUMP: add(WAVE_SQUARE, 330, 660, 0.09f, 0, 0.08f); break;
    case SND_JUMP2: add(WAVE_SQUARE, 520, 1040, 0.09f, 0, 0.07f); break;
    case SND_LAND: add(WAVE_NOISE, 900, 300, 0.05f, 0, 0.08f); break;
    case SND_TICK: add(WAVE_TRIANGLE, 1320, 1320, 0.03f, 0, 0.18f); break;
    case SND_DOOR:
        add(WAVE_TRIANGLE, 784, 784, 0.10f, 0, 0.16f);
        add(WAVE_TRIANGLE, 1047, 1047, 0.16f, 0.08f, 0.16f);
        break;
    case SND_PIPE: add(WAVE_SQUARE, 700, 140, 0.22f, 0, 0.12f); break;
    case SND_PICK: {
        static const float notes[] = {523, 659, 784, 1047};
        for (int i = 0; i < 4; i++) add(WAVE_SQUARE, notes[i], notes[i], i == 3 ? 0.22f : 0.07f, i * 0.06f, 0.13f);
        break;
    }
    case SND_DIE:
        for (int i = 0; i < 6; i++) add(WAVE_NOISE, 3000, 3000, 0.02f, i * 0.05f, 0.10f);
        break;
    case SND_OPEN:
        add(WAVE_TRIANGLE, 660, 990, 0.12f, 0, 0.25f);
        break;
    default: break;
    }
    audio_unlock();
}

void sound_mix(int16_t *out, int frames, int rate)
{
    float dt = 1.0f / (float)rate;
    for (int i = 0; i < frames; i++) {
        float sum = music_sample(rate);
        for (int k = 0; k < VOICES; k++) {
            Voice *v = &voices[k];
            if (!v->on) continue;
            v->t += dt;
            float t = v->t - v->n.delay;
            if (t < 0) continue;
            if (t >= v->n.len) { v->on = 0; continue; }
            float u = t / v->n.len, f = v->n.f0 + (v->n.f1 - v->n.f0) * u;
            v->phase += f * dt;
            if (v->phase >= 1) v->phase -= (float)(int)v->phase;
            float s;
            switch (v->n.wave) {
            case WAVE_SQUARE: s = v->phase < 0.5f ? 1 : -1; break;
            case WAVE_TRIANGLE: s = v->phase < 0.5f ? 4 * v->phase - 1 : 3 - 4 * v->phase; break;
            default: /* noise, changing value f times a second */
                if (v->phase < f * dt) v->noise = v->noise * 1664525u + 1013904223u;
                s = (float)(v->noise >> 16) / 32768.0f - 1;
                break;
            }
            float env = (1 - u) * (t < 0.004f ? t / 0.004f : 1); /* quick attack, fade out */
            sum += s * v->n.vol * env * SFX_VOLUME;
        }
        if (sum > 1) sum = 1;
        if (sum < -1) sum = -1;
        out[i] = (int16_t)(sum * 32000);
    }
}
