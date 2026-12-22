#include "music.h"

#include <ctype.h>
#include <dirent.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "platform.h"

#define STB_VORBIS_HEADER_ONLY
#include "../third-party/stb_vorbis/stb_vorbis.c" /* the declarations; vorbis.c has the code */

#define MAX_CH 32
#define MAX_PAT 256
#define MAX_INST 128
#define MUSIC_GAIN 0.10f /* per channel, before the sound effects are added */

typedef struct { uint8_t note, inst, vol, eff, par; } Cell;

typedef struct {
    float *data;      /* -1 to 1 */
    int len, loop_start, loop_len; /* loop_len 0: plays once */
    int vol, finetune, relnote;
} Sample;

typedef struct {
    Sample *smp;
    int nsmp;
    uint8_t map[96];
    int env_n, env_x[12], env_y[12], env_type, env_sus, env_ls, env_le;
    int fade, vib_sweep, vib_depth, vib_rate;
} Inst;

typedef struct {
    int inst, smp;
    bool active, keyon;
    double pos, step;
    float vol;          /* 0 to 64 */
    int env_pos, fade;  /* fade 65536 down to 0 */
    int vib_pos, vib_age;
    int period;
    /* a note waiting for its delay (EDx) */
    int delay, d_note, d_inst, d_vol;
    int cut;            /* tick to cut at (ECx), or -1 */
} Voice;

static struct {
    int songlen, restart, nch, npat, ninst, speed, bpm;
    uint8_t order[256];
    Cell *pat[MAX_PAT];
    int rows[MAX_PAT];
    Inst inst[MAX_INST];
} song;

static Voice voices[MAX_CH];
static bool loaded;
static int cur_order, cur_row, cur_tick, speed, bpm;
static double tick_left;

/* ---- loading ------------------------------------------------------------ */

static uint32_t u32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static int u16(const uint8_t *p) { return p[0] | p[1] << 8; }

static bool parse(const uint8_t *d, size_t n)
{
    if (n < 80 + 256 || memcmp(d, "Extended Module: ", 17) != 0) return false;
    size_t hs = u32(d + 60);
    song.songlen = u16(d + 64);
    song.restart = u16(d + 66);
    song.nch = u16(d + 68);
    song.npat = u16(d + 70);
    song.ninst = u16(d + 72);
    int flags = u16(d + 74);
    song.speed = u16(d + 76);
    song.bpm = u16(d + 78);
    if (!(flags & 1)) return false; /* only the linear frequency table */
    if (song.songlen < 1 || song.songlen > 256 || song.nch < 1 || song.nch > MAX_CH) return false;
    if (song.npat > MAX_PAT || song.ninst > MAX_INST || hs < (size_t)(20 + song.songlen)) return false;
    if (song.restart >= song.songlen) song.restart = 0;
    if (song.speed < 1) song.speed = 6;
    if (song.bpm < 32) song.bpm = 125;
    memcpy(song.order, d + 80, 256);
    for (int i = 0; i < song.songlen; i++)
        if (song.order[i] >= song.npat) return false;

    size_t p = 60 + hs;
    for (int i = 0; i < song.npat; i++) {
        if (p + 9 > n) return false;
        size_t hl = u32(d + p);
        int rows = u16(d + p + 5);
        size_t size = u16(d + p + 7);
        if (rows < 1 || rows > 256 || p + hl + size > n) return false;
        Cell *cells = calloc((size_t)rows * song.nch, sizeof(Cell));
        if (!cells) return false;
        song.pat[i] = cells;
        song.rows[i] = rows;
        const uint8_t *q = d + p + hl, *end = q + size;
        for (int c = 0; c < rows * song.nch && q < end; c++) {
            Cell *cl = &cells[c];
            uint8_t b = *q++;
            if (b & 0x80) {
                if ((b & 1) && q < end) cl->note = *q++;
                if ((b & 2) && q < end) cl->inst = *q++;
                if ((b & 4) && q < end) cl->vol = *q++;
                if ((b & 8) && q < end) cl->eff = *q++;
                if ((b & 16) && q < end) cl->par = *q++;
            } else if (q + 4 <= end) {
                cl->note = b; cl->inst = q[0]; cl->vol = q[1]; cl->eff = q[2]; cl->par = q[3];
                q += 4;
            }
        }
        p += hl + size;
    }

    for (int i = 0; i < song.ninst; i++) {
        if (p + 29 > n) return false;
        size_t sz = u32(d + p);
        int ns = u16(d + p + 27);
        Inst *in = &song.inst[i];
        if (ns == 0 || ns > 16) { p += sz; continue; }
        if (p + 243 > n) return false;
        size_t shs = u32(d + p + 29);
        memcpy(in->map, d + p + 33, 96);
        in->env_n = d[p + 225];
        if (in->env_n > 12) in->env_n = 12;
        for (int k = 0; k < in->env_n; k++) {
            in->env_x[k] = u16(d + p + 129 + k * 4);
            in->env_y[k] = u16(d + p + 131 + k * 4);
        }
        in->env_sus = d[p + 227];
        in->env_ls = d[p + 228];
        in->env_le = d[p + 229];
        in->env_type = d[p + 233];
        in->vib_sweep = d[p + 236];
        in->vib_depth = d[p + 237];
        in->vib_rate = d[p + 238];
        in->fade = u16(d + p + 239);

        in->smp = calloc((size_t)ns, sizeof(Sample));
        if (!in->smp) return false;
        in->nsmp = ns;
        size_t q = p + sz;
        size_t hdr = q;
        q += (size_t)ns * shs;
        for (int s = 0; s < ns; s++) {
            if (hdr + (size_t)(s + 1) * shs > n) return false;
            const uint8_t *h = d + hdr + (size_t)s * shs;
            Sample *sm = &in->smp[s];
            size_t len = u32(h), ls = u32(h + 4), ll = u32(h + 8);
            int type = h[14];
            bool wide = (type & 0x10) != 0;
            sm->vol = h[12];
            sm->finetune = (int8_t)h[13];
            sm->relnote = (int8_t)h[16];
            if (q + len > n) return false;
            if (wide) { len /= 2; ls /= 2; ll /= 2; }
            sm->data = malloc((len + 1) * sizeof(float));
            if (!sm->data) return false;
            int acc = 0;
            for (size_t k = 0; k < len; k++) {
                if (wide) { acc += (int16_t)u16(d + q + k * 2); sm->data[k] = (float)(int16_t)acc / 32768.0f; }
                else { acc += (int8_t)d[q + k]; sm->data[k] = (float)(int8_t)acc / 128.0f; }
            }
            sm->len = (int)len;
            if ((type & 3) && ll > 0 && ls + ll <= len) { sm->loop_start = (int)ls; sm->loop_len = (int)ll; }
            sm->data[len] = sm->loop_len ? sm->data[sm->loop_start] : 0;
            q += wide ? len * 2 : len;
        }
        p = q;
    }
    return true;
}

static void xm_free(void)
{
    for (int i = 0; i < MAX_PAT; i++) { free(song.pat[i]); song.pat[i] = NULL; }
    for (int i = 0; i < MAX_INST; i++) {
        for (int k = 0; k < song.inst[i].nsmp; k++) free(song.inst[i].smp[k].data);
        free(song.inst[i].smp);
    }
    memset(&song, 0, sizeof song);
}

static bool xm_open(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *d = n > 0 && n < (8 << 20) ? malloc((size_t)n) : NULL;
    bool ok = d && fread(d, 1, (size_t)n, f) == (size_t)n && parse(d, (size_t)n);
    fclose(f);
    free(d);
    if (!ok) { xm_free(); return false; }
    speed = song.speed;
    bpm = song.bpm;
    cur_order = 0;
    cur_row = 0;
    cur_tick = 0;
    tick_left = 0;
    memset(voices, 0, sizeof voices);
    return true;
}

/* ---- playing ------------------------------------------------------------ */

static void set_step(Voice *v, int rate)
{
    const Sample *sm = &song.inst[v->inst].smp[v->smp];
    int period = v->period;
    const Inst *in = &song.inst[v->inst];
    if (in->vib_depth) {
        float amp = in->vib_depth;
        if (in->vib_sweep > 0 && v->vib_age < in->vib_sweep) amp = amp * v->vib_age / in->vib_sweep;
        period += (int)(sinf(6.2831853f * (float)(v->vib_pos & 255) / 256.0f) * amp);
    }
    (void)sm;
    double hz = 8363.0 * pow(2.0, (4608.0 - period) / 768.0);
    v->step = hz / rate;
}

static void trigger(Voice *v, int note, int inst, int volcol)
{
    if (inst >= 1 && inst <= song.ninst) v->inst = inst - 1;
    Inst *in = &song.inst[v->inst];
    if (note == 97) {
        v->keyon = false;
    } else if (note >= 1 && note <= 96 && in->nsmp) {
        int s = in->map[note - 1];
        if (s >= in->nsmp) s = 0;
        const Sample *sm = &in->smp[s];
        v->smp = s;
        v->period = 7680 - (note - 1 + sm->relnote) * 64 - sm->finetune / 2;
        v->pos = 0;
        v->vol = (float)sm->vol;
        v->env_pos = 0;
        v->fade = 65536;
        v->keyon = true;
        v->vib_pos = 0;
        v->vib_age = 0;
        v->active = true;
    }
    if (volcol >= 0x10 && volcol <= 0x50) v->vol = (float)(volcol - 0x10);
}

static void process_row(const Cell *row)
{
    for (int c = 0; c < song.nch; c++) {
        const Cell *cl = &row[c];
        Voice *v = &voices[c];
        v->cut = -1;
        v->delay = -1;
        if (cl->eff == 0x0E && (cl->par >> 4) == 0x0C) v->cut = cl->par & 15;
        if (cl->eff == 0x0E && (cl->par >> 4) == 0x0D && (cl->par & 15) > 0) {
            v->delay = cl->par & 15;
            v->d_note = cl->note;
            v->d_inst = cl->inst;
            v->d_vol = cl->vol;
            continue;
        }
        if (cl->note || cl->inst || cl->vol) trigger(v, cl->note, cl->inst, cl->vol);
    }
}

static float env_value(const Inst *in, int pos)
{
    int n = in->env_n;
    if (n == 0) return 64;
    if (pos >= in->env_x[n - 1]) return (float)in->env_y[n - 1];
    for (int i = 0; i + 1 < n; i++) {
        if (pos >= in->env_x[i] && pos < in->env_x[i + 1]) {
            int dx = in->env_x[i + 1] - in->env_x[i];
            if (dx <= 0) return (float)in->env_y[i];
            return in->env_y[i] + (float)(in->env_y[i + 1] - in->env_y[i]) * (float)(pos - in->env_x[i]) / (float)dx;
        }
    }
    return (float)in->env_y[0];
}

/* Per voice, once a tick: the volume level the mixer will use this tick. */
static float level[MAX_CH];

static void run_tick(int rate)
{
    if (cur_tick == 0) process_row(&song.pat[song.order[cur_order]][cur_row * song.nch]);
    for (int c = 0; c < song.nch; c++) {
        Voice *v = &voices[c];
        if (v->delay == cur_tick) trigger(v, v->d_note, v->d_inst, v->d_vol);
        if (v->cut == cur_tick) v->vol = 0;
        if (!v->active) { level[c] = 0; continue; }
        const Inst *in = &song.inst[v->inst];
        float env = 64;
        if (in->env_type & 1) {
            env = env_value(in, v->env_pos);
            bool hold = (in->env_type & 2) && v->keyon && in->env_sus < in->env_n && v->env_pos == in->env_x[in->env_sus];
            if (!hold) {
                v->env_pos++;
                if ((in->env_type & 4) && in->env_le < in->env_n && v->env_pos >= in->env_x[in->env_le])
                    v->env_pos = in->env_x[in->env_ls < in->env_n ? in->env_ls : 0];
            }
        } else if (!v->keyon) {
            env = 0;
        }
        if (!v->keyon) {
            v->fade -= in->fade;
            if (v->fade < 0) { v->fade = 0; v->active = false; }
        }
        level[c] = v->vol / 64.0f * env / 64.0f * (float)v->fade / 65536.0f;
        v->vib_pos += in->vib_rate;
        if (in->vib_sweep > 0) v->vib_age++;
        set_step(v, rate);
    }
    if (++cur_tick >= speed) {
        cur_tick = 0;
        if (++cur_row >= song.rows[song.order[cur_order]]) {
            cur_row = 0;
            if (++cur_order >= song.songlen) cur_order = song.restart;
        }
    }
}

static float xm_sample(int rate)
{
    if (tick_left <= 0) {
        run_tick(rate);
        tick_left += rate * 2.5 / bpm;
    }
    tick_left -= 1;
    float sum = 0;
    for (int c = 0; c < song.nch; c++) {
        Voice *v = &voices[c];
        if (!v->active || level[c] <= 0) continue;
        const Sample *sm = &song.inst[v->inst].smp[v->smp];
        int i = (int)v->pos;
        float frac = (float)(v->pos - i);
        int j = i + 1;
        if (sm->loop_len && j >= sm->loop_start + sm->loop_len) j = sm->loop_start;
        else if (j >= sm->len) j = i;
        sum += (sm->data[i] + (sm->data[j] - sm->data[i]) * frac) * level[c];
        v->pos += v->step;
        if (sm->loop_len) {
            while (v->pos >= sm->loop_start + sm->loop_len) v->pos -= sm->loop_len;
        } else if (v->pos >= sm->len) {
            v->active = false;
        }
    }
    return sum * MUSIC_GAIN;
}

/* ---- Ogg Vorbis songs ---------------------------------------------------- */

typedef struct {
    stb_vorbis *v;
    int channels;
    double step;       /* file samples per output sample */
    double frac;       /* between cur and next */
    float cur, next;
    short buf[2048];
    int n, pos;        /* frames in buf, and how many are used */
    bool done;
} Ogg;

static Ogg *ogg;

static float ogg_next(Ogg *o)
{
    if (o->pos >= o->n) {
        int frames = stb_vorbis_get_samples_short_interleaved(o->v, o->channels, o->buf, (int)(sizeof o->buf / sizeof o->buf[0]) / o->channels * o->channels);
        if (frames == 0) { /* the end: start again */
            stb_vorbis_seek_start(o->v);
            frames = stb_vorbis_get_samples_short_interleaved(o->v, o->channels, o->buf, (int)(sizeof o->buf / sizeof o->buf[0]) / o->channels * o->channels);
        }
        o->n = frames;
        o->pos = 0;
        if (frames == 0) { o->done = true; return 0; }
    }
    float sum = 0;
    for (int c = 0; c < o->channels; c++) sum += (float)o->buf[o->pos * o->channels + c];
    o->pos++;
    return sum / (32768.0f * (float)o->channels);
}

static Ogg *ogg_open(const char *path)
{
    int err = 0;
    stb_vorbis *v = stb_vorbis_open_filename(path, &err, NULL);
    if (!v) return NULL;
    stb_vorbis_info info = stb_vorbis_get_info(v);
    Ogg *o = calloc(1, sizeof *o);
    if (!o || info.channels < 1 || info.channels > 2 || info.sample_rate < 8000) {
        stb_vorbis_close(v);
        free(o);
        return NULL;
    }
    o->v = v;
    o->channels = info.channels;
    o->step = (double)info.sample_rate; /* divided by the output rate when playing */
    o->cur = ogg_next(o);
    o->next = ogg_next(o);
    return o;
}

static void ogg_close(Ogg *o)
{
    if (!o) return;
    stb_vorbis_close(o->v);
    free(o);
}

static float ogg_sample(Ogg *o, int rate)
{
    float out = o->cur + (o->next - o->cur) * (float)o->frac;
    o->frac += o->step / rate;
    while (o->frac >= 1 && !o->done) {
        o->frac -= 1;
        o->cur = o->next;
        o->next = ogg_next(o);
    }
    return out;
}

/* ---- the song list and switching ----------------------------------------- */

#define MAX_SONGS 32
static struct { char file[64], title[48], path[128]; bool xm; } songs[MAX_SONGS];
static int song_count, current = -1;
static char music_dir[96];

/* "baby_bear" -> "Baby Bear"; short words stay small, like "the" and "on" */
static void make_title(const char *file, char *out, size_t size)
{
    static const struct { const char *file, *title; } NAMES[] = {
        {"heckin_crows", "Heckin' Crows"},
    };
    char stem[64];
    snprintf(stem, sizeof stem, "%s", file);
    char *dot = strrchr(stem, '.');
    if (dot) *dot = 0;
    for (size_t i = 0; i < sizeof NAMES / sizeof NAMES[0]; i++)
        if (!strcmp(stem, NAMES[i].file)) { snprintf(out, size, "%s", NAMES[i].title); return; }
    size_t k = 0;
    bool start = true;
    for (const char *c = stem; *c && k + 1 < size; c++) {
        if (*c == '_') { out[k++] = ' '; start = true; continue; }
        out[k++] = start ? (char)toupper((unsigned char)*c) : *c;
        start = false;
    }
    out[k] = 0;
    static const char *const SMALL[] = {" On ", " The ", " In ", " A "};
    for (size_t i = 0; i < sizeof SMALL / sizeof SMALL[0]; i++) {
        char *at = strstr(out, SMALL[i]);
        if (at) at[1] = (char)tolower((unsigned char)at[1]);
    }
}

/* The included songs play in this order; any songs you add come after them,
 * alphabetically. */
static const char *const ORDER[] = {
    "napping_on_a_cloud.xm", "baby_bear.ogg", "magic_crystal.ogg", "sippy_pop.ogg",
    "strap_yourselves_in.ogg", "escalate.ogg", "two_left_socks.ogg", "along_the_way.ogg",
    "heckin_crows.ogg", "headscratcher.ogg",
};

static int rank_of(const char *file)
{
    for (size_t i = 0; i < sizeof ORDER / sizeof ORDER[0]; i++)
        if (!strcmp(file, ORDER[i])) return (int)i;
    return (int)(sizeof ORDER / sizeof ORDER[0]);
}

static int by_file(const void *a, const void *b)
{
    int ra = rank_of((const char *)a), rb = rank_of((const char *)b);
    return ra != rb ? ra - rb : strcmp((const char *)a, (const char *)b);
}

int music_scan(const char *dir)
{
    snprintf(music_dir, sizeof music_dir, "%s", dir);
    song_count = 0;
    DIR *d = opendir(dir);
    if (!d) return 0;
    static char names[MAX_SONGS][64];
    int n = 0;
    struct dirent *e;
    while ((e = readdir(d)) && n < MAX_SONGS) {
        if (e->d_name[0] == '.') continue; /* a Mac leaves ._name files beside songs */
        size_t len = strlen(e->d_name);
        if (len < 4 || len >= sizeof names[0]) continue;
        const char *ext = e->d_name + len - 3;
        if (strcmp(ext, ".xm") && strcmp(ext, "ogg")) continue;
        snprintf(names[n++], sizeof names[0], "%s", e->d_name);
    }
    closedir(d);
    qsort(names, (size_t)n, sizeof names[0], by_file);
    for (int i = 0; i < n; i++) {
        snprintf(songs[i].file, sizeof songs[i].file, "%s", names[i]);
        snprintf(songs[i].path, sizeof songs[i].path, "%s/%s", dir, names[i]);
        songs[i].xm = names[i][strlen(names[i]) - 1] == 'm';
        make_title(names[i], songs[i].title, sizeof songs[i].title);
    }
    song_count = n;
    return n;
}

int music_count(void) { return song_count; }
const char *music_file(int i) { return i >= 0 && i < song_count ? songs[i].file : ""; }
const char *music_title(int i) { return i >= 0 && i < song_count ? songs[i].title : ""; }
int music_current(void) { return current; }

bool music_select(int i)
{
    /* Open the new song first, away from the audio callback; the callback
     * only ever sees a finished song, or none. */
    Ogg *next_ogg = NULL;
    bool next_xm = false;
    if (i >= 0 && i < song_count) {
        if (songs[i].xm) {
            audio_lock();
            loaded = false;
            audio_unlock();
            xm_free();
            next_xm = xm_open(songs[i].path);
        } else {
            next_ogg = ogg_open(songs[i].path);
        }
    }
    audio_lock();
    Ogg *old = ogg;
    ogg = next_ogg;
    loaded = next_xm;
    audio_unlock();
    ogg_close(old);
    if (!next_xm && !next_ogg) { current = -1; return false; }
    current = i;
    return true;
}

static int volume = MUSIC_VOLUME_START;
int music_volume(void) { return volume; }
void music_set_volume(int v) { volume = v < 0 ? 0 : v > MUSIC_VOLUME_MAX ? MUSIC_VOLUME_MAX : v; }

float music_sample(int rate)
{
    float s = ogg ? ogg_sample(ogg, rate) : loaded ? xm_sample(rate) : 0;
    return s * (float)volume / MUSIC_VOLUME_START;
}
