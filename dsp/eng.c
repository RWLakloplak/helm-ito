/* Helm & Ito: a string model after Karplus and Strong, laid out in the five stages of FL Studio's Sakura:
 *
 *   TOUCH -> VIBRATION -> STRING MIX -> BODY -> ACOUSTICS
 *   click/noise   two loops     mix, spread,   eight        chorus, delay,
 *   hi/lo cut,    of delay +    saturation,    resonators   reverb
 *   drive, ADS    loss + lowpass  ADSR
 *
 * Written from the published theory (Karplus-Strong 1983, Jaffe-Smith 1983); no code or data of Sakura's.
 * One loop:  out = buf[now - D];  z += (1-a)(out - z);  buf[now] = +-g z + touch
 * D is corrected for the lowpass's own delay, so the damping does not detune the string, and g for its loss at the
 * fundamental, so DECAY is the real time to -60 dB as long as the loop can stay stable. */
#include "plat.h"
#include "eng.h"
void *memset(void *d, int c, __SIZE_TYPE__ n);          /* fm1-base has it; the chip's toolchain has no string.h */

#define SLEN 2048u                          /* a string's longest loop: 21.6 Hz */
#define SMASK (SLEN - 1u)
#define DLEN 32768u                         /* echo: 0.74 s */
#define TWO_PI 6.28318530718f

const float RATIO[NRATIO] = {0.5f, 0.666667f, 0.75f, 1.0f, 1.125f, 1.2f, 1.25f, 1.333333f,
                             1.5f, 1.6f, 1.666667f, 1.75f, 2.0f, 2.5f, 3.0f, 4.0f};
const uint8_t DIV24[NDIV] = {24, 12, 8, 6, 4, 3};

uint8_t eng_p[P_N];
static float P[P_N];                        /* the same, gliding: a knob's steps are not heard */
seq_t eng_seq;
volatile float eng_touch[TOUCH_CAP];
volatile uint32_t eng_touch_n = TOUCH_CAP;

/* the body models: eight modes in Hz and their weight. Air and plate modes in the usual places for each
 * instrument's size; made by ear and from textbook ranges, not measured from one instrument */
typedef struct { uint16_t hz[NRES]; uint8_t g[NRES]; } body_t;
static const body_t BODY[NBODY] = {
    {{100, 200, 400, 800, 1200, 1800, 2700, 4000}, {64, 64, 64, 64, 64, 64, 64, 64}},       /* FLAT */
    {{103, 204, 290, 405, 545, 820, 1250, 2300}, {120, 112, 70, 84, 60, 50, 42, 34}},       /* GUITAR */
    {{178, 344, 520, 790, 1130, 1700, 2450, 3300}, {112, 96, 86, 74, 70, 64, 60, 34}},      /* KOTO */
    {{275, 460, 550, 850, 1200, 2100, 2700, 3400}, {110, 112, 104, 70, 72, 84, 100, 66}},   /* VIOLIN */
    {{98, 176, 220, 330, 580, 1000, 1600, 2300}, {116, 118, 100, 74, 66, 62, 66, 40}},      /* CELLO */
    {{150, 236, 390, 610, 980, 1450, 2200, 3600}, {90, 84, 76, 70, 62, 54, 46, 38}},        /* HARP */
    {{310, 720, 1100, 1650, 2400, 3300, 4300, 5600}, {100, 88, 104, 82, 76, 64, 52, 44}},   /* BANJO */
    {{220, 607, 1190, 1967, 2938, 4103, 5462, 7015}, {120, 106, 96, 86, 74, 62, 50, 40}},   /* BELL */
};

typedef struct { float D, D_to, a, g, z; float kf, kt, kd, ks; int32_t kp; float *buf; } strng_t;   /* k*: what D, a, g were made from */
enum { ST_FREE, ST_ON, ST_STEAL };
typedef struct {
    uint8_t st, gate, vel, note, held_by_pedal;
    uint8_t pend_note, pend_vel;            /* the note waiting for a stolen voice's fade */
    uint32_t trig, age;                     /* age in control steps */
    float pitch, prs, prs_to;               /* pitch in semitones, gliding */
    float env, tenv, fenv;
    uint8_t es, ts, fs;                     /* 0 attack, 1 decay / sustain, 2 release */
    uint32_t w;
    strng_t s[2];
    float click, click_ph;                  /* the click: one raised-cosine pulse */
    float ns_a, ns_b, ns_ph;                /* held noise */
    float lp1, lp2, hp;                     /* touch filters */
    float exc_lvl, lvl, f0, gl, gr;
    float bow, lean;                        /* the bow's hold on the string: the hand's, the key pressure's */
    float dr[3], dr_to[3], hum;             /* this string's own weather, and how this one touch fell */
    uint32_t dr_n, fr_n;                    /* control steps to the next change of it; left of a tear */
    float side, ring, p_side, p_ring;       /* the hand that played it, -1 left .. 1 right; choked -1 .. 1 left ringing */
    float mx1, mx2;
    uint8_t ext, p_ext;                     /* played from outside: its own dynamics */
    uint8_t root, nk, hk[6];                /* where it was plucked; the keys down on it, in the order they came: the last one sounds */
    float sl_from, sl_t;                    /* a bend under way: from where, how far (1: there) */
    uint8_t fr_k, fixed;                    /* fixed: begun under the bow, so both ends are held whatever PHASE says */
} voice_t;

static voice_t vo[NVOICE];
static float sbuf[NVOICE][2][SLEN] PLAT_POOL;
static int16_t dline[DLEN] PLAT_POOL;
#define CLEN 2048u
static float cline[CLEN] PLAT_POOL;
static const uint16_t RLEN[4] = {1427, 1783, 2113, 2557};
static float rline[4][2560] PLAT_POOL;
#define AP1 347u
#define AP2 113u
static float ap1[AP1], ap2[AP2];

static struct { float a1, a2, b, y1, y2, lvl, g, hold; } res[NRES];
static float res_hz[NRES];
static uint32_t ri[4], ai1, ai2, di, ci;
static float rlp[4], dlp, dtime_now, ch_ph, sm_body, sm_ch, sm_dl, sm_rv, gain_now, dc_x[2], dc_y[2];
static float lfo_ph, lfo_v, lfo_s[2 + NRES], bend, wheel, meter[M_N];
#ifndef SEED
#define SEED 0x1234567u
#endif
static uint32_t lfo_n, rng = SEED, trig_n, rest_n, poly = NVOICE, pedal, last_voice;
static volatile uint32_t panic_req, panic_done, snap_req = 1u, snap_done;
static float gust, gust_to, sway, sway_to, tear;
static uint32_t gust_n, tear_n, heals;
/* what was just played, for the stutter: written while whole, read round and round while torn */
#define HLEN 8192u
static int16_t hist[HLEN] PLAT_POOL;
static uint32_t hi_w, st_left, st_len, st_at;
static float st_dir, st_mix;

static inline float rnd(void)               /* -1..1 */
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return (float)(int32_t)rng * (1.0f / 2147483648.0f);
}

static float atanf_(float x)                /* x >= 0; within 1e-5 */
{
    float inv = 0.0f, t;
    if (x > 1.0f) {
        x = 1.0f / x;
        inv = 1.0f;
    }
    t = x * x;
    t = x * (0.9998660f + t * (-0.3302995f + t * (0.1801410f + t * (-0.0851330f + t * 0.0208351f))));
    return inv != 0.0f ? 1.57079633f - t : t;
}

/* a cheap saturator, exact at 0 and flat at +-3 */
static inline float sat(float x)
{
    float x2;
    x = fm_clampf(x, -3.0f, 3.0f);
    x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

/* ---------------------------------------------------------------- notes --- */
eng_ext_t eng_ext = {1.0f, 26.0f, XL_TOUCH};
static uint32_t clock_n;
#define KEYQ 32u
static volatile eng_key_t keyq[KEYQ];       /* the render writes, the main loop reads */
static volatile uint32_t key_w, key_r;
int eng_key_take(eng_key_t *k)
{
    if (key_r == key_w)
        return 0;
    __asm__ volatile("" ::: "memory");
    *k = *(const eng_key_t *)&keyq[key_r % KEYQ];
    __asm__ volatile("" ::: "memory");
    key_r++;
    return 1;
}
uint32_t eng_now(void) { return clock_n; }
typedef struct { uint8_t type, a, b; } ev_t;    /* 0 note, 1 pressure */
#define EVQ 64u
static volatile ev_t evq[EVQ];                  /* main loop writes, the render reads */
static volatile uint32_t ev_w, ev_r;
static void post(int type, int a, int b)
{
    uint32_t w = ev_w;
    if (w - ev_r >= EVQ)
        return;
    evq[w % EVQ].type = (uint8_t)type;
    evq[w % EVQ].a = (uint8_t)a;
    evq[w % EVQ].b = (uint8_t)b;
    __asm__ volatile("" ::: "memory");
    ev_w = w + 1u;
}
void eng_note(int note, int vel) { post(0, note, vel); }
void eng_pressure(int note, int v) { post(1, note, v); }

static void voice_start(voice_t *v, uint32_t note, uint32_t vel, int restrike)
{
    uint32_t s, legato = eng_p[P_GLIDE] > 0;
    const voice_t *from = &vo[last_voice];
    float p0 = (float)note;
    if (legato && from->st != ST_FREE)
        p0 = from->pitch;
    for (s = 0; s < 2u && !restrike; s++) {     /* a ringing string struck again keeps its motion */
        memset(v->s[s].buf, 0, SLEN * sizeof(float));
        v->s[s].z = 0.0f;
        v->s[s].D = 0.0f;                   /* 0: the first control step sets it without a ramp */
    }
    v->st = ST_ON;
    v->gate = 1;
    v->held_by_pedal = 0;
    v->note = (uint8_t)note;
    v->vel = (uint8_t)vel;
    v->pitch = p0;
    v->prs = v->prs_to = 0.0f;
    v->age = 0;
    if (!restrike)
        v->env = 0.0f;
    v->tenv = v->fenv = 0.0f;
    v->es = v->ts = v->fs = 0;
    v->click = 1.0f;
    v->root = (uint8_t)note;
    v->sl_t = 1.0f;
    v->click_ph = 0.0f;
    v->ns_a = rnd();
    v->ns_b = rnd();
    v->ns_ph = 0.0f;
    v->lp1 = v->lp2 = v->hp = 0.0f;
    if (!restrike)
        v->lvl = 0.0f;
    v->exc_lvl = 0.0f;
    if (!restrike) {
        v->bow = v->lean = 0.0f;
        v->mx1 = v->mx2 = -1.0f;            /* the first control step sets it without a ramp */
    }
    v->side = v->p_side;
    v->ring = v->p_ring;
    v->ext = v->p_ext;
    st_left = 0;                            /* a new touch is always heard: it ends a stutter */
    v->hum = rnd();
    if (!restrike)
        v->fixed = eng_p[P_HAND] > 54u;
    v->fr_n = 0;
    v->trig = ++trig_n;
    last_voice = (uint32_t)(v - vo);
    eng_touch_n = 0;
}

static uint8_t nx_ext, nx_auto;             /* auto: the hands or the ostinato play it, not a key */
static float nx_side, nx_ring;              /* how the next note is played; a key: neither */
static uint32_t strings(void)               /* how many there are to play on */
{
    uint32_t n = eng_p[P_NSTR] >= FREE_STR ? NVOICE : eng_p[P_NSTR] + 1u;
    return n < poly ? n : poly;
}
static void keys_only(voice_t *v, uint32_t note) { v->nk = 1; v->hk[0] = (uint8_t)note; }
static void key_down(voice_t *v, uint32_t note)
{
    uint32_t i, k = 0;
    for (i = 0; i < v->nk; i++)
        if (v->hk[i] != note)
            v->hk[k++] = v->hk[i];
    if (k == sizeof v->hk)                  /* more than it remembers: the first one is forgotten */
        for (k--, i = 0; i < k; i++)
            v->hk[i] = v->hk[i + 1u];
    v->hk[k++] = (uint8_t)note;
    v->nk = (uint8_t)k;
}
/* A string that sounds goes to another note: the finger pushes it there, it is not plucked. hit: how hard the finger comes down */
static void bend_to(voice_t *v, uint32_t note, float hit)
{
    if (v->st == ST_STEAL) {                /* it has not even begun: it begins there */
        v->pend_note = (uint8_t)note;
        return;
    }
    v->note = (uint8_t)note;
    v->sl_from = v->pitch;
    v->sl_t = 0.0f;
    if (hit > 0.0f) {
        v->click = hit;
        v->click_ph = 0.0f;
        v->tenv = fm_maxf(v->tenv, hit);
        v->ts = 1;
        v->trig = ++trig_n;
        last_voice = (uint32_t)(v - vo);
        eng_touch_n = 0;
    }
}
static void replace(voice_t *v, uint32_t note, uint32_t vel)     /* it fades over a control step, then starts */
{
    v->st = ST_STEAL;
    v->pend_note = (uint8_t)note;
    v->pend_vel = (uint8_t)vel;
    v->p_side = nx_side;
    v->p_ring = nx_ring;
    v->p_ext = nx_ext;
}
/* A neck with a few strings: each has one voice. A key takes a string that is at rest; else the nearest that only rings on.
 * Are all of them held, the nearest is bent over to the new key, and back when you let that go. */
static void neck_on(uint32_t note, uint32_t vel, uint32_t n)
{
    uint32_t i, best = NVOICE, pass;
    for (i = 0; i < n; i++)                 /* the same key again: the same string */
        if (vo[i].st == ST_ON && vo[i].note == note) {
            key_down(&vo[i], note);
            vo[i].p_side = nx_side;
            vo[i].p_ring = nx_ring;
            vo[i].p_ext = nx_ext;
            voice_start(&vo[i], note, vel, 1);
            return;
        }
    for (i = 0; i < n; i++)
        if (vo[i].st == ST_FREE) {
            keys_only(&vo[i], note);
            vo[i].p_side = nx_side;
            vo[i].p_ring = nx_ring;
            vo[i].p_ext = nx_ext;
            voice_start(&vo[i], note, vel, 0);
            return;
        }
    for (pass = 0; pass < 2u && best == NVOICE; pass++) {
        int32_t near = 999;
        for (i = 0; i < n; i++) {
            int32_t d = (int32_t)(vo[i].st == ST_STEAL ? vo[i].pend_note : vo[i].note) - (int32_t)note;
            d = d < 0 ? -d : d;
            if ((pass || !vo[i].nk) && (d < near || (d == near && vo[i].trig < vo[best].trig))) {
                near = d;
                best = i;
            }
        }
    }
    if (nx_auto || !vo[best].nk) {          /* who plays by himself plucks; so does a key on a string nobody holds */
        keys_only(&vo[best], note);
        replace(&vo[best], note, vel);
        return;
    }
    key_down(&vo[best], note);
    if (vo[best].st == ST_ON && vo[best].lvl < 0.002f && vo[best].bow + vo[best].lean < 0.05f)
        replace(&vo[best], note, vel);      /* nothing left in it to bend: it is plucked */
    else
        bend_to(&vo[best], note, (float)eng_p[P_HAMMER] * (1.0f / 127.0f) * (0.4f + 0.6f * (float)vel * (1.0f / 127.0f)));
}
static void voice_on(uint32_t note, uint32_t vel)
{
    uint32_t i, best = NVOICE;
    float low = 1e9f;
    int again = 0;
    if (eng_p[P_NSTR] < FREE_STR) {
        neck_on(note, vel, strings());
        return;
    }
    for (i = 0; i < NVOICE; i++)            /* the same key again: its own string is struck again */
        if (vo[i].st == ST_ON && vo[i].note == note) {
            best = i;
            again = 1;
        }
    for (i = 0; i < poly && best == NVOICE; i++)
        if (vo[i].st == ST_FREE)
            best = i;
    if (best < NVOICE) {
        vo[best].p_side = nx_side;
        vo[best].p_ring = nx_ring;
        vo[best].p_ext = nx_ext;
        keys_only(&vo[best], note);
        voice_start(&vo[best], note, vel, again);
        return;
    }
    for (i = 0; i < poly; i++) {            /* the quietest, released ones first */
        float q = vo[i].lvl + (vo[i].gate ? 1.0f : 0.0f) + (vo[i].st == ST_STEAL ? 4.0f : 0.0f);
        if (q < low) {
            low = q;
            best = i;
        }
    }
    keys_only(&vo[best], note);
    replace(&vo[best], note, vel);
}

static void voice_off(uint32_t note)
{
    uint32_t i;
    for (i = 0; i < NVOICE; i++) {
        voice_t *v = &vo[i];
        if (v->st == ST_FREE)
            continue;
        {                                   /* its key leaves the string; is there another still on it, the string goes back to that */
            uint32_t j, k = 0, top = v->nk && v->hk[v->nk - 1u] == note;
            for (j = 0; j < v->nk; j++)
                if (v->hk[j] != note)
                    v->hk[k++] = v->hk[j];
            v->nk = (uint8_t)k;
            if (k) {
                if (top)
                    bend_to(v, v->hk[k - 1u], (float)eng_p[P_HAMMER] * (0.5f / 127.0f));
                continue;
            }
        }
        if (v->st == ST_STEAL && v->pend_note == note)
            v->pend_vel |= 0x80u;           /* let go before it began: it starts already released */
        else if (v->st == ST_ON && v->gate && v->note == note) {
            if (pedal)
                v->held_by_pedal = 1;
            else
                v->gate = 0;
        }
    }
}

/* ------------------------------------------------------------- plucks --- */
/* Whoever plays by itself, the two hands or the ostinato, only says what it will pluck and when; a pluck waits here for
 * its moment (to 0.7 ms) and here it ends. */
#define NPEND 48u
#define NOFF 24u
static struct { float t, dur, side, ring; uint8_t note, vel, who, ext; } pend[NPEND];
static struct { float t; uint8_t note, who; } offs[NOFF];
static uint32_t npend, noff, pluck_n[WHO_N];
static uint8_t pluck_note[WHO_N];

static void pluck(float t, int note, float vel, float dur, float side, float ring, uint32_t who, uint32_t ext)
{
    if (npend >= NPEND)
        return;
    while (note > 115)
        note -= 12;
    while (note < 16)
        note += 12;
    pend[npend].t = t;
    pend[npend].dur = dur;
    pend[npend].side = side;
    pend[npend].ring = ring;
    pend[npend].note = (uint8_t)note;
    pend[npend].vel = (uint8_t)fm_clampf(vel, 1.0f, 127.0f);
    pend[npend].ext = (uint8_t)ext;
    pend[npend++].who = (uint8_t)who;
}
static void off_at(uint32_t i)
{
    voice_off(offs[i].note);
    offs[i] = offs[--noff];
}
static void forget(uint32_t mask, int let_go)           /* these players stop; let_go: and lift their fingers */
{
    uint32_t i;
    for (i = 0; i < npend;)
        if (mask >> pend[i].who & 1u)
            pend[i] = pend[--npend];
        else
            i++;
    for (i = 0; i < noff && let_go;)
        if (mask >> offs[i].who & 1u)
            off_at(i);
        else
            i++;
}
static void drop_all(void) { npend = noff = 0; }
static void plucks(void)
{
    uint32_t i, k;
    for (i = 0; i < noff;)
        if ((offs[i].t -= (float)CTL) <= 0.0f)
            off_at(i);
        else
            i++;
    for (i = 0; i < npend;) {
        if ((pend[i].t -= (float)CTL) > 0.0f) {
            i++;
            continue;
        }
        for (k = 0; k < noff;)               /* the same string again; and a choking hand lays itself on all it played */
            if (offs[k].note == pend[i].note)
                offs[k] = offs[--noff];
            else if (pend[i].ring < -0.25f && offs[k].who == pend[i].who && pend[i].who != WHO_DRONE && offs[k].t < 0.6f * pend[i].dur)
                off_at(k);
            else
                k++;
        if (noff >= NOFF)
            off_at(0);
        nx_side = pend[i].side;
        nx_ring = pend[i].ring;
        nx_ext = pend[i].ext;
        nx_auto = 1;
        voice_on(pend[i].note, pend[i].vel);
        nx_side = nx_ring = 0.0f;
        nx_ext = nx_auto = 0;
        pluck_note[pend[i].who] = pend[i].note;
        pluck_n[pend[i].who]++;
        offs[noff].t = pend[i].dur;
        offs[noff].note = pend[i].note;
        offs[noff++].who = pend[i].who;
        pend[i] = pend[--npend];
    }
}
uint32_t eng_pluck(uint32_t who, int *note) { *note = pluck_note[who % WHO_N]; return pluck_n[who % WHO_N]; }

/* --------------------------------------------------------- the two hands --- */
/* Not an arpeggiator that steps through a list, but a stroke over the strings you hold.
 *   FAN     the middle: all at once. Outward, the stroke opens until every string has a step of its own, up or down;
 *           the wider, the more it hurries to its end, as a rasgueado does
 *   ANCHOR  between the strings the hand returns to a drone: left the lowest string (then an octave under it), right a
 *           high fifth over them all
 *   WEAVE   the strings are shared by two hands. First they only miss each other (hocket), then the right one goes
 *           round 3, 4, 5 times while the left goes 2, 3, 4; and they part in the room
 *   RING    left: short, choked by the next stroke, with the nail. Right: nothing is damped, with the flesh */
static uint8_t held[16], held_v[16], held_x[16];
static uint32_t nheld, kd[4], h_count, h_left, h_was;
static float h_t[2], h_int, h_acc;
static volatile uint8_t seq_on;
static volatile int8_t seq_pos = -1;
#ifdef ENG_FOLLOW                           /* under a host with a song of its own (hanami-vibe): its tempo, and its beats */
eng_song_t eng_song;
static float quarter(void) { return ENG_FS * 60.0f / (eng_song.bpm > 1.0f ? eng_song.bpm : (float)(40u + eng_p[P_TEMPO])); }
static float on_grid(float left, float step)            /* frames left to a step, drawn to the nearest line of the song's grid */
{
    double x;
    float d;
    if (!eng_song.playing || eng_song.bpm <= 1.0f)
        return left;
    x = eng_song.beat * (double)quarter() / (double)step;
    d = left - (1.0f - (float)(x - (double)(int64_t)x)) * step;
    return left - (d - step * fm_floorf(d / step + 0.5f));
}
#define ON_START(step) (eng_song.playing && eng_song.bpm > 1.0f ? 0.45f * (step) : 0.0f)       /* the line ahead, or one only just gone */
#else
#define ON_START(step) 0.0f
static float quarter(void) { return ENG_FS * 60.0f / (float)(40u + eng_p[P_TEMPO]); }   /* frames */
#endif
static float r01(void) { return rnd() * 0.5f + 0.5f; }

static int near_step(void);
static void note_in(uint32_t note, uint32_t vel, uint32_t ext)
{
    uint32_t i, j, on = eng_p[P_AMODE], first = !(kd[0] | kd[1] | kd[2] | kd[3]), raw = vel;
    note &= 127u;
    if (vel && ext)
        vel = (uint32_t)fm_clampf(127.0f * fm_powf((float)vel / 127.0f, eng_ext.curve) + 0.5f, 1.0f, 127.0f);
    if (vel && key_w - key_r < KEYQ) {
        volatile eng_key_t *k = &keyq[key_w % KEYQ];
        k->note = (uint8_t)note;
        k->vel = (uint8_t)vel;
        k->raw = (uint8_t)raw;
        k->ext = (uint8_t)ext;
        k->step = (int8_t)near_step();
        k->t = clock_n;
        __asm__ volatile("" ::: "memory");
        key_w++;
    }
    if (vel)
        kd[note >> 5] |= 1u << (note & 31u);
    else
        kd[note >> 5] &= ~(1u << (note & 31u));
    if (vel && first && on && eng_p[P_ALATCH])
        nheld = 0;                          /* held for you until now: a new chord takes its place */
    for (i = 0; i < nheld && held[i] != note; i++) {}
    if (vel) {
        if (i == nheld && nheld < 16u) {    /* kept sorted, low to high */
            for (i = nheld; i > 0 && held[i - 1] > note; i--) {
                held[i] = held[i - 1];
                held_v[i] = held_v[i - 1];
                held_x[i] = held_x[i - 1];
            }
            held[i] = (uint8_t)note;
            nheld++;
        }
        if (i < 16u) {
            held_v[i] = (uint8_t)vel;
            held_x[i] = (uint8_t)ext;
        }
    } else if (i < nheld && !(on && eng_p[P_ALATCH])) {
        for (j = i; j + 1u < nheld; j++) {
            held[j] = held[j + 1u];
            held_v[j] = held_v[j + 1u];
            held_x[j] = held_x[j + 1u];
        }
        nheld--;
    }
    if (on)
        return;                             /* the hands play them */
    if (vel) {
        nx_ext = (uint8_t)ext;
        voice_on(note, vel);
        nx_ext = 0;
    } else
        voice_off(note);
}
uint32_t eng_held(uint8_t *note)
{
    uint32_t i, n = nheld;
    for (i = 0; i < n && i < 16u; i++)
        note[i] = held[i];
    return n;
}

static void weave(uint32_t *left, uint32_t *right, float *phase, int *two)       /* right goes round so often while left goes so often */
{
    float w = P[P_WEAVE];
    uint32_t z = w < 43.0f ? 0u : w < 71.0f ? 1u : w < 99.0f ? 2u : 3u;
    *two = w >= 5.0f;
    *left = 1u + z;
    *right = z ? 2u + z : 1u;
    *phase = z ? 0.0f : fm_minf(0.5f, w * (0.5f / 38.0f));
}
static void stroke(uint32_t h, float len)
{
    uint32_t octs = 1u + eng_p[P_AOCT] % 4u, total = nheld * octs, lo, n, i, l, r;
    float f = (P[P_FAN] - 64.0f) / 63.0f, a = (P[P_ANCHOR] - 64.0f) / 63.0f, ring = (P[P_RING] - 64.0f) / 63.0f, af, c, dur, side, ph, t = 0.0f;
    int two, drone, top;
    weave(&l, &r, &ph, &two);
    total = total > 12u ? 12u : total;
    lo = two ? (total + 1u) / 2u : total;
    n = h ? total - lo : lo;
    side = two ? fm_minf(1.0f, P[P_WEAVE] / 70.0f) * (h ? 1.0f : -1.0f) : 0.0f;
    if (h && !n)
        n = 1;                              /* one string, two hands: the right one an octave over it */
    af = fm_fabsf(f) < 0.03f ? 0.0f : fm_fabsf(f);
    c = 1.0f + 0.9f * af;
    dur = ring < 0.0f ? len * (0.92f + 0.80f * ring) : len * (0.95f + 5.0f * ring * ring + ring);
    dur = fm_maxf(dur, 0.03f * ENG_FS);
    top = held[nheld - 1u] + 12 * (int)(octs - 1u);
    drone = a < 0.0f ? held[0] - (a < -0.5f ? 12 : 0) : held[0] + 7;
    while (a > 0.0f && drone <= top)
        drone += 12;
    for (i = 0; i < n; i++) {
        uint32_t k = f < 0.0f ? n - 1u - i : i, q = h ? (lo < total ? lo + k : k) : k;
        float u = (float)i / (float)n, v = (float)held_v[q % nheld], nt;
        int note = held[q % nheld] + 12 * (int)(q / nheld) + (h && lo >= total ? 12 : 0);
        t = len * af * (1.0f - fm_powf(1.0f - u, c));
        nt = i + 1u < n ? len * af * (1.0f - fm_powf(1.0f - (float)(i + 1u) / (float)n, c)) : len;
        v *= (h_count & 1u && !af ? 0.80f : 1.0f) * (1.0f - 0.26f * af * (1.0f - u)) * (1.0f + 0.05f * rnd());      /* it leans into its end */
        pluck(t, note, v, dur, side, ring, h ? WHO_HIGH : WHO_LOW, held_x[q % nheld]);
        if (fm_fabsf(a) > 0.04f && h == (two && a > 0.0f)) {        /* the thumb goes home between two strings */
            h_acc += fm_fabsf(a);
            if (h_acc >= 1.0f) {
                h_acc -= 1.0f;
                pluck(0.5f * (t + nt), drone, v * (0.62f + 0.34f * fm_fabsf(a)), dur, a < 0.0f ? -0.3f : 0.3f, ring, WHO_DRONE, held_x[q % nheld]);
            }
        }
    }
}
static float stroke_len(uint32_t n)         /* how long one takes: a step when closed, a step for each string when wide open */
{
    float af = fm_fabsf(P[P_FAN] - 64.0f) / 63.0f;
    return quarter() * (float)DIV24[eng_p[P_ARATE] % NDIV] / 24.0f * (float)(1u + (uint32_t)(af * (float)(n - 1u) + 0.5f));
}
static void hands(void)
{
    uint32_t on = eng_p[P_AMODE], i, n, l, r, down = kd[0] | kd[1] | kd[2] | kd[3];
    float ph;
    int two;
    if (on != h_was) {                      /* taken over from the keys, or given back */
        h_was = on;
        for (i = 0; i < nheld; i++)
            if (on)
                voice_off(held[i]);
        if (!on) {
            forget(7u, 1);
            if (!down)
                nheld = 0;
        }
        h_int = 0.0f;
    }
    if (on && nheld && !down && !eng_p[P_ALATCH])
        nheld = 0;                          /* no longer held for you */
    if (!on || !nheld) {
        if (h_int > 0.0f)
            forget(7u, P[P_RING] < 72.0f);
        h_int = 0.0f;
        return;
    }
    n = nheld * (1u + eng_p[P_AOCT] % 4u);
    n = n > 12u ? 12u : n;
    weave(&l, &r, &ph, &two);
    if (h_int == 0.0f) {                    /* the first key: at once, but for the few ms the others of a chord may need */
        h_int = 1.0f;
        h_t[0] = 0.012f * ENG_FS;
        h_count = h_left = 0;
        h_acc = 0.5f;
    }
#ifdef ENG_FOLLOW
    h_t[0] = on_grid(h_t[0], quarter() * (float)DIV24[eng_p[P_ARATE] % NDIV] / 24.0f);
#endif
    if ((h_t[0] -= (float)CTL) <= 0.0f) {
        h_int = stroke_len(two ? (n + 1u) / 2u : n);
        stroke(0, h_int);
        if (two && h_count % l == 0u) {     /* both begin together again */
            h_t[1] = ph * h_int;
            h_left = r;
        }
        h_count++;
        h_t[0] += h_int;
        if (h_t[0] < 0.0f)
            h_t[0] = h_int;
    }
    if (two && h_left && (h_t[1] -= (float)CTL) <= 0.0f) {
        float len = h_int * (float)l / (float)r;
        stroke(1, len);
        h_left--;
        h_t[1] += len;
    }
}

/* -------------------------------------------------------- the ostinato --- */
/* The phrase is a seed, not a tape.
 *   CELL     only a cell of it goes round, 7 to 3 steps, and its start may slip on each time round
 *   DRIFT    how often a step moves to a neighbour in the phrase's own scale, to another octave, or gets an ornament.
 *            What has moved stays so, until it moves again. A locked step never does
 *   PULL     how surely the turn of the cell falls back to the root, and what had drifted comes home
 *   RATCHET  accents burst into rolls that quicken; the ends run into one another; at the far end a drone rattles between */
static int8_t mut[NSTEP];
static uint32_t c_start, c_i;
static float seq_t_;
static volatile uint32_t skip;              /* step + 1, note */
void eng_skip(uint32_t step, uint32_t note) { skip = (step + 1u) << 8 | note; }
static int near_step(void)                  /* where a note played now belongs: the step that sounds, or the next if that is nearer */
{
    uint32_t n = eng_seq.len < 1u || eng_seq.len > NSTEP ? NSTEP : eng_seq.len;
    if (!seq_on || seq_pos < 0)
        return -1;
    return seq_t_ < 0.5f * quarter() * (float)DIV24[eng_seq.rate % NDIV] / 24.0f ? (int)((c_start + c_i) % n) : seq_pos;
}
void eng_cell_of(uint32_t v, uint32_t phrase, uint32_t *len, uint32_t *slip)
{
    uint32_t z;
    phrase = phrase < 1u ? 1u : phrase > NSTEP ? NSTEP : phrase;
    *len = phrase;
    *slip = 0;
    if (v < 6u)
        return;
    z = (v - 6u) * 11u / 122u;
    *slip = z > 9u ? 2u : z & 1u;
    z = 7u - (z > 9u ? 4u : z / 2u);
    *len = z < phrase ? z : phrase;
}
void eng_cell(uint32_t *start, uint32_t *len)
{
    uint32_t slip;
    eng_cell_of(eng_p[P_CELL], eng_seq.len, len, &slip);
    *start = c_start;
}
int eng_mut(uint32_t step) { return mut[step % NSTEP]; }
static int lowest(uint32_t k)
{
    int i, lo = 0;
    for (i = 0; i < 4; i++)
        if (eng_seq.step[k].note[i] && (!lo || eng_seq.step[k].note[i] < lo))
            lo = eng_seq.step[k].note[i];
    return lo;
}
int eng_root(void)
{
    uint32_t i;
    int r = 0;
    for (i = 0; i < NSTEP && i < eng_seq.len && !r; i++)
        r = lowest(i);
    return r;
}
static uint32_t scale_of(int root)          /* the phrase's own notes; with few of them, the pentatonic they fit in */
{
    uint32_t i, k, m = 0, n = 0;
    for (i = 0; i < eng_seq.len && i < NSTEP; i++)
        for (k = 0; k < 4u; k++)
            if (eng_seq.step[i].note[k])
                m |= 1u << (((int)eng_seq.step[i].note[k] - root + 120) % 12);
    for (i = 0; i < 12u; i++)
        n += m >> i & 1u;
    if (n < 5u)
        m |= m & (1u << 1) ? 0x1A3u : m & (1u << 3) ? 0x4A9u : 0x295u;      /* in-sen; minor; major */
    return m;
}
static int neighbour(int note, int dir, int root, uint32_t m)
{
    int i;
    for (i = 0; i < 12; i++) {
        note += dir;
        if (m >> ((note - root + 120) % 12) & 1u)
            break;
    }
    return note;
}
static void ostinato(void)
{
    float step = quarter() * (float)DIV24[eng_seq.rate % NDIV] / 24.0f, d = P[P_DRIFT] / 127.0f, q = P[P_PULL] / 127.0f, h = P[P_RATCHET] / 127.0f,
          v, dur, grace = 0.0f, spread;
    uint32_t len, slip, at, i, j, k, n, last, accent, locked, m, sv, sx, leave;
    int root, note, lo;
    const step_t *s;
    if (!seq_on) {
        if (seq_pos >= 0) {
            forget(1u << WHO_OST, 1);
            seq_pos = -1;
            c_i = c_start = 0;
            memset(mut, 0, sizeof mut);
        }
        return;
    }
    if (seq_pos < 0)
        seq_t_ = ON_START(step);
#ifdef ENG_FOLLOW
    seq_t_ = on_grid(seq_t_, step);
#endif
    if ((seq_t_ -= (float)CTL) > 0.0f)
        return;
    seq_t_ += step;
    eng_cell_of(eng_p[P_CELL], eng_seq.len, &len, &slip);
    n = eng_seq.len < 1u || eng_seq.len > NSTEP ? NSTEP : eng_seq.len;
    if (c_i >= len)
        c_i = 0;
    if (!slip && c_i == 0u)
        c_start = 0;
    at = (c_start + c_i) % n;
    last = c_i == len - 1u && len > 1u;
    s = &eng_seq.step[at];
    seq_pos = (int8_t)at;
    root = eng_root();
    if (c_i == 0u && r01() < q * q)          /* home: all that had wandered off */
        memset(mut, 0, sizeof mut);
    sv = s->vel & 127u;                     /* the top bit: recorded from outside keys, and played with their dynamics */
    sx = s->vel >> 7;
    leave = skip >> 8 == at + 1u ? skip & 127u : 0u;
    skip = 0;
    accent = c_i == 0u || sv >= 104u;
    if (++c_i >= len) {
        c_i = 0;
        c_start = (c_start + slip) % n;
    }
    lo = lowest(at);
    if (!root)
        return;
    m = scale_of(root);
    locked = eng_seq.lock >> at & 1u;
    if (locked || d < 0.02f)
        mut[at] = 0;
    else if (lo && r01() < 0.08f * d + 0.75f * d * d) {
        float r = r01();
        if (r < 0.55f) {                     /* a step along the scale, not further than a fifth from home */
            int to = neighbour(lo + mut[at], r < 0.275f ? 1 : -1, root, m) - lo;
            mut[at] = (int8_t)(to > 7 || to < -7 ? 0 : to);
        } else if (r < 0.75f)
            mut[at] = mut[at] ? 0 : (int8_t)(r < 0.68f ? 12 : -12);
        else
            grace = 1.0f;
    }
    v = sv ? (float)sv : 90.0f;
    dur = step * (0.05f + (float)eng_seq.gate * (0.93f / 127.0f) + 5.0f * h * h);
    if (last && r01() < q) {                 /* the turn: the root, and its octave under it */
        note = root;
        while (lo && note + 12 <= lo)
            note += 12;
        pluck(0.0f, note, v, dur * 1.5f, 0.0f, 0.3f * h, WHO_OST, sx);
        if (q > 0.5f)
            pluck(0.006f * ENG_FS, root - 12, v * 0.85f, dur * 2.5f, 0.0f, 0.3f * h, WHO_OST, sx);
        return;
    }
    n = 1u;
    if (accent && h > 0.05f)
        n += (uint32_t)(h * (3.0f + 3.0f * r01()) + 0.3f);
    else if (h > 0.45f && r01() < h - 0.35f)
        pluck(0.5f * step, root + 12, v * 0.55f, dur * 0.5f, 0.25f, 0.0f, WHO_OST, sx);
    spread = 0.007f * ENG_FS;
    for (k = 0, i = 0; k < 4u; k++) {
        if (!s->note[k] || s->note[k] == leave)
            continue;
        note = s->note[k] + mut[at];
        if (grace > 0.0f && !i)
            pluck(0.0f, neighbour(note, 1, root, m), v * 0.7f, 0.05f * ENG_FS, 0.0f, 0.0f, WHO_OST, sx);
        for (j = 0; j < n; j++) {            /* a roll: it quickens, and swells again after its first */
            float u = (float)j / (float)n;
            pluck(step * 0.98f * (1.0f - fm_powf(1.0f - u, 1.0f + 0.7f * h)) + (float)i * spread + (j ? 0.0f : grace * 0.05f * ENG_FS),
                  note, v * (j ? 0.58f + 0.36f * u : 1.0f), dur, 0.0f, 0.3f * h, WHO_OST, sx);
        }
        i++;
    }
}

void eng_play(int on) { seq_on = (uint8_t)(on != 0); }
int eng_playing(void) { return seq_on; }
int eng_step(void) { return seq_pos; }

static float x_touch, breath_cc;
void eng_midi(uint32_t st, uint32_t d1, uint32_t d2)
{
    static const uint8_t CC[][2] = {{20, P_HAND}, {21, P_MATTER}, {22, P_WIND}, {23, P_FRAY},
                                    {24, P_FAN}, {25, P_ANCHOR}, {26, P_WEAVE}, {27, P_RING}, {28, P_CELL}, {29, P_DRIFT}, {30, P_PULL}, {31, P_RATCHET}, {16, P_BLEND}, {17, P_DEC1}, {18, P_DMP1}, {19, P_BMIX}, {71, P_HRESO}, {72, P_SR},
                                    {73, P_SA}, {74, P_HICUT}, {75, P_SD}, {76, P_LRATE}, {77, P_VIB}, {91, P_RMIX},
                                    {93, P_CMIX}, {94, P_DMIX}};
    uint32_t i;
    switch (st & 0xF0u) {
    case 0x90: note_in(d1, d2, 1); break;
    case 0x80: note_in(d1, 0, 1); break;
    case 0xA0:
        for (i = 0; i < NVOICE; i++)
            if (vo[i].st == ST_ON && vo[i].note == d1)
                vo[i].prs_to = (float)d2 / 127.0f;
        break;
    case 0xD0:
        x_touch = (float)d1 / 127.0f;       /* for all of them, and for those still to come */
        break;
    case 0xE0: bend = ((float)(d1 | d2 << 7) - 8192.0f) / 4096.0f; break;   /* +-2 semitones */
    case 0xB0:
        if (d1 == 1u)
            wheel = (float)d2 / 127.0f;
        else if (d1 == 2u || d1 == 11u)
            breath_cc = (float)d2 / 127.0f;
        else if (d1 == 64u) {
            pedal = d2 >= 64u;
            for (i = 0; !pedal && i < NVOICE; i++)
                if (vo[i].held_by_pedal) {
                    vo[i].held_by_pedal = 0;
                    vo[i].gate = 0;
                }
        } else if (d1 == 120u || d1 == 123u) {
            x_touch = 0.0f;
            nheld = 0;
            kd[0] = kd[1] = kd[2] = kd[3] = 0;
            drop_all();
            for (i = 0; i < NVOICE; i++)
                vo[i].gate = vo[i].nk = 0;
        } else
            for (i = 0; i < sizeof CC / sizeof CC[0]; i++)
                if (CC[i][0] == d1)
                    eng_p[CC[i][1]] = (uint8_t)d2;
        break;
    default: break;
    }
}

/* --------------------------------------------------------- control step --- */
/* the way of a one-pole in a control step */
static float glide_coef(float sec) { return 1.0f - fm_expf(-(float)CTL / (ENG_FS * sec)); }

static float env_step(float e, uint8_t *st, int gate, float a, float d, float s, float r)
{
    if (!gate)
        *st = 2;
    if (*st == 0) {
        e += (float)CTL / (ENG_FS * a);
        if (e >= 1.0f) {
            e = 1.0f;
            *st = 1;
        }
    } else if (*st == 1)
        e += (s - e) * glide_coef(d * 0.3f);
    else
        e -= e * glide_coef(r * 0.3f);
    return e;
}

static inline float step_(float a, float b, float x)      /* 0 below a, 1 above b, round between */
{
    x = fm_clampf((x - a) / (b - a), 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}
/* a tear in one string: its loop is another length for a moment (the wave in it stays, so it chirps like a harmonic
 * touched), or it falls silent, or its samples are held */
enum { FR_OCT, FR_FIFTH, FR_TWO, FR_DOWN, FR_SLIP, FR_GAP, FR_HOLD, FR_N };
static void fray_voice(voice_t *v, float f)
{
    if (v->fr_n) {
        v->fr_n--;
        return;
    }
    if (f < 0.01f || v->lvl < 1e-3f || rnd() * 0.5f + 0.5f > (0.4f + 13.0f * f * f) * (float)CTL / ENG_FS)
        return;
    v->fr_k = (uint8_t)((rnd() * 0.5f + 0.4999f) * (float)FR_N);
    if (v->fr_k >= FR_N)
        v->fr_k = FR_SLIP;
    v->fr_n = 14u + (uint32_t)((rnd() * 0.5f + 0.5f) * (30.0f + 190.0f * f));       /* 10 .. 170 ms */
    tear = 1.0f;
    tear_n++;
}

typedef struct { float bv, bs, air; float hc_g, hc_r, lc, nr, blend, drive, tgain, sgain, pos, pkpos, pklv, satg, satn, mix1, mix2; } vctl_t;

static void string_set(strng_t *s, float f, float t60, float dampv, float sharp_oct, int minus)
{
    float w, a, fc, D, mag, c, sn, g, q, k;
    if (s->D > 0.0f && f == s->kf && t60 == s->kt && dampv == s->kd && sharp_oct == s->ks && minus == s->kp)
        return;                             /* nothing moved: most of a note's life */
    s->kf = f;
    s->kt = t60;
    s->kd = dampv;
    s->ks = sharp_oct;
    s->kp = minus;
    while (f < ENG_FS / 2040.0f)
        f *= 2.0f;                          /* below the loop's reach: the octave above */
    if (minus)
        f *= 2.0f;                          /* one inverted end: half the loop for the same pitch */
    while (f > ENG_FS / 5.0f)
        f *= 0.5f;
    fc = 18000.0f * fm_exp2f(-dampv * (6.5f / 127.0f) - sharp_oct) * fm_sqrtf(fm_clampf(f / 262.0f, 0.1f, 8.0f));
    fc = fm_clampf(fc, 60.0f, 20000.0f);
    a = fm_expf(-TWO_PI * fc / ENG_FS);
    w = TWO_PI * (minus ? 0.5f * f : f) / ENG_FS;       /* the fundamental */
    c = fm_cosf(w);
    sn = fm_sinf(w);
    /* DAMP takes the overtones first: it may shorten the note itself to a third of DECAY and no further, so a dark
     * sound still rings at the top of the keyboard. The a at which the fundamental's own loss is that much: */
    mag = fm_expf(-2.0f * 6.9078f * (3.0f + 3.0f * sharp_oct) / (f * t60));
    mag = fm_maxf(mag, 1e-6f);              /* a low string cut very short: e^-190 is 0 here, and must not divide */
    q = (1.0f - mag) / mag;
    k = 4.0f * fm_sinf(0.5f * w) * fm_sinf(0.5f * w);
    q = ((2.0f * q + k) - fm_sqrtf(k * (4.0f * q + k))) / (2.0f * q);
    a = fm_minf(a, q);
    mag = (1.0f - a) / fm_sqrtf(1.0f - 2.0f * a * c + a * a);
    D = ENG_FS / f - atanf_(a * sn / (1.0f - a * c)) / w;
    D = fm_clampf(D, 2.0f, (float)SLEN - 4.0f);
    g = fm_expf(-6.9078f / (f * t60)) / mag;
    s->g = fm_minf(g, 0.99995f) * (minus ? -1.0f : 1.0f);
    s->a = a;
    if (s->D <= 0.0f)
        s->D = D;
    s->D_to = D;
}

static void voice_ctl(voice_t *v, vctl_t *c)
{
    float m[DST_N] = {0}, src[SRC_N], f, dmp, dec, vel = (float)v->vel / 127.0f, fade, lv, pan, per, hold, q, sharp, vr = (float)eng_p[P_VELS] * (1.0f / 80.0f), loud = 1.0f, prs_to = v->prs_to;
    float l1, l2, t_ad, b, nrm, sus = (float)P[P_TS] / 127.0f;
    /* the four gestures. HAND: a pluck, a brush, the bow, breath. MATTER: moss, wood, (the sound itself), glass, ice.
     * WIND: how far everything strays. FRAY: how often it tears */
    float hand = P[P_HAND] / 127.0f, brush = step_(0.0f, 0.42f, hand), bowk = step_(0.4f, 0.68f, hand),
          breath = step_(0.78f, 1.0f, hand), mt = (P[P_MATTER] - 64.0f) / 63.0f, wind = P[P_WIND] / 127.0f, ta, td, lim;
    uint32_t i;
    v->age++;
    if (v->dr_n-- == 0u) {
        v->dr_n = 60u + (uint32_t)((rnd() * 0.5f + 0.5f) * (700.0f - 560.0f * wind));
        for (i = 0; i < 3u; i++)
            v->dr_to[i] = rnd();
    }
    for (i = 0; i < 3u; i++)
        v->dr[i] += (v->dr_to[i] - v->dr[i]) * (0.004f + 0.02f * wind);
    fray_voice(v, P[P_FRAY] / 127.0f);
    if (v->ext) {
        float x = eng_ext.lean == XL_WHEEL ? wheel : eng_ext.lean == XL_BREATH ? breath_cc : eng_ext.lean == XL_FORCE ? fm_maxf(0.0f, vel - 0.55f) * 2.2f : x_touch;
        prs_to = v->gate ? fm_maxf(prs_to, x) : 0.0f;
        loud = fm_exp2f((3.0f - eng_ext.range * fm_minf(vr, 1.3f) * (1.0f - vel)) * (1.0f / 6.02f));      /* even steps to the ear, not to the number */
        vr *= 0.6f + 0.04f * eng_ext.range;
    }
    v->prs += (prs_to - v->prs) * 0.05f;
    v->env = env_step(v->env, &v->es, v->gate, map_time(P[P_SA]), map_time(P[P_SD]), (float)P[P_SS] / 127.0f,
                      map_time(P[P_SR]) * (v->ring < 0.0f ? 1.0f + 0.93f * v->ring : 1.0f + 1.5f * v->ring));
    ta = fm_maxf(P[P_TA], 48.0f * brush);
    td = fm_maxf(P[P_TD], 84.0f * brush);
    v->tenv = env_step(v->tenv, &v->ts, v->gate, map_time(ta), map_time(td), sus, 0.05f);
    v->fenv = env_step(v->fenv, &v->fs, v->gate, map_time(P[P_FA]), map_time(P[P_FD]),
                       (float)P[P_FS] / 127.0f, map_time(P[P_FR]));
    fade = P[P_LFADE] ? fm_minf(1.0f, (float)v->age * (float)CTL / (ENG_FS * map_time(P[P_LFADE]))) : 1.0f;
    l1 = (P[P_LS1] - 64.0f) / 63.0f * lfo_s[0] * fade;          /* each string on the LFO by itself: */
    l2 = (P[P_LS2] - 64.0f) / 63.0f * lfo_s[1] * fade;          /* a little pitch, more light, and how loud */
    src[SRC_OFF] = 0.0f;
    src[SRC_LFO] = lfo_v * fade;
    src[SRC_ENV] = v->fenv;
    src[SRC_VEL] = vel;
    src[SRC_PRESS] = v->prs;
    src[SRC_KEY] = ((float)v->note - 60.0f) / 48.0f;
    src[SRC_WHEEL] = wheel;
    for (i = 0; i < 4u; i++)
        m[eng_p[P_MDST0 + i] % DST_N] += src[eng_p[P_MSRC0 + i] % SRC_N] * ((float)P[P_MAMT0 + i] - 64.0f) / 63.0f;

    if (v->sl_t < 1.0f) {                   /* bent: it sets off softly, and arrives softly */
        v->sl_t = fm_minf(1.0f, v->sl_t + (float)CTL / (ENG_FS * map_time(P[P_SLIDE])));
        v->pitch = v->sl_from + ((float)v->note - v->sl_from) * step_(0.0f, 1.0f, v->sl_t);
    } else if (P[P_GLIDE])
        v->pitch += ((float)v->note - v->pitch) * glide_coef(map_time(P[P_GLIDE]) * 0.3f);
    else
        v->pitch = (float)v->note;
    q = v->pitch + (float)eng_p[P_TRANS] - 36.0f + ((float)P[P_TUNE] - 50.0f) * 0.01f + bend + 12.0f * m[DST_PITCH]
        + src[SRC_LFO] * (float)P[P_VIB] * (float)P[P_VIB] * (1.0f / 16129.0f);      /* vibrato: up to a semitone */
    q += wind * wind * (0.45f * v->dr[0] + 0.25f * sway);
    /* the bow comes down at the touch's own speed, a hard touch faster; it is lifted, and the string rings on */
    {
        float to = v->gate ? bowk * (0.45f + 0.55f * vel) * fm_maxf(0.15f, 1.0f + wind * (1.1f * gust - 0.5f + 0.4f * v->dr[2])) : 0.0f;
        float ln = v->gate ? v->prs * P[P_PRESS] / 127.0f : 0.0f;
        v->bow += (to - v->bow) * (to > v->bow ? 0.006f + 0.02f * vel : 0.018f);
        v->lean += (ln - v->lean) * 0.02f;
        if (v->bow + v->lean < 1e-4f)
            v->bow = v->lean = 0.0f;
    }
    f = 440.0f * fm_exp2f((q - 69.0f) / 12.0f);
    f = fm_clampf(f, 12.0f, 8000.0f);
    v->f0 = f;
    if (v->fr_n) {
        static const float LEAP[FR_N] = {2.0f, 1.5f, 4.0f, 0.5f, 1.0f, 1.0f, 1.0f};
        f *= LEAP[v->fr_k];
        if (v->fr_k == FR_SLIP)
            f *= 1.0f + 0.06f * v->hum * (float)(v->fr_n & 15u) * 0.1f;
        f = fm_clampf(f, 22.0f, 8000.0f);
    }
    lim = fm_minf(1.0f, 1.4f * (v->bow + v->lean));
    lim = fm_maxf(127.0f, fm_maxf(P[P_DEC1], P[P_DEC2])) - 66.0f * (float)(int32_t)(lim * 32.0f) * (1.0f / 32.0f);     /* a bowed string is held: no endless ring under the bow */
    dmp = 80.0f * m[DST_DAMP] - (mt > 0.0f ? 40.0f : 50.0f) * mt + 24.0f * wind * v->dr[2];
    dec = 80.0f * m[DST_DECAY] + (mt > 0.0f ? 28.0f : 46.0f) * mt + (v->ring < 0.0f ? 34.0f : 16.0f) * v->ring;
    sharp = (float)P[P_SHARP] / 127.0f;
    sharp = 4.0f * sharp * fm_minf(1.0f, (float)v->age * (float)CTL / ENG_FS * (0.3f + 6.0f * sharp));   /* the damper closing in */
    string_set(&v->s[0], f * fm_exp2f(l1 * fm_fabsf(l1) * (22.0f / 1200.0f)), map_decay(fm_clampf((float)P[P_DEC1] + dec, 0.0f, lim)),
               fm_clampf((float)P[P_DMP1] + dmp - 26.0f * l1, 0.0f, 127.0f), sharp, eng_p[P_PHS1] && !v->fixed);
    string_set(&v->s[1], f * RATIO[eng_p[P_RATIO] % NRATIO]
               * fm_exp2f(((float)P[P_DETUNE] - 64.0f) * (0.5f / 768.0f) + m[DST_RATIO] + l2 * fm_fabsf(l2) * (22.0f / 1200.0f) + 0.06f * fm_maxf(0.0f, mt - 0.35f) * mt),
               map_decay(fm_clampf((float)P[P_DEC2] + dec, 0.0f, lim)),
               fm_clampf((float)P[P_DMP2] + dmp - 26.0f * l2, 0.0f, 127.0f), sharp, eng_p[P_PHS2] && !v->fixed);

    /* touch */
    b = fm_clampf((float)P[P_BLEND] / 127.0f + m[DST_BLEND], 0.0f, 1.0f);
    b += (1.0f - b) * 0.6f * brush;
    c->blend = b;
    q = map_cut(fm_clampf((float)P[P_HICUT] + 80.0f * m[DST_HICUT] + 20.0f * mt - 10.0f * brush - (v->ring < 0.0f ? 10.0f : 22.0f) * v->ring + wind * (34.0f * v->dr[1] + 12.0f * v->hum) + (vel - 0.75f) * 40.0f * vr,
                          0.0f, 127.0f));
    c->hc_g = fm_minf(1.2f, 2.0f * fm_sin_turns(fm_minf(q, 7300.0f) / (2.0f * ENG_FS)));     /* Chamberlin's f */
    c->hc_r = 1.5f - 1.4f * (float)P[P_HRESO] / 127.0f;
    c->lc = 1.0f - fm_expf(-TWO_PI * map_locut(fm_clampf((float)P[P_LOCUT] + 80.0f * m[DST_LOCUT], 0.0f, 127.0f)) / ENG_FS);
    q = fm_clampf((float)P[P_NRATE] / 127.0f + m[DST_NRATE], 0.0f, 1.0f);
    c->nr = fm_exp2f(-6.0f * (1.0f - q));                                      /* new noise every 64 .. 1 frames */
    c->drive = 1.0f + 0.12f * (float)P[P_DRIVE];
    /* a loop keeps what it is given: long touches and long decays add up. Both are levelled here */
    per = f;
    t_ad = map_time(ta) + 0.5f * map_time(td);
    q = v->s[0].g * v->s[0].g;
    q = 1.0f / fm_maxf(1.0f - q, 1e-4f);                                       /* a steady noise's build-up, power */
    hold = 1.0f / fm_sqrtf(q);
    nrm = 1.0f / fm_sqrtf(1.0f + fm_minf(t_ad * per, q));
    lv = (v->ext ? loud : 1.0f - 0.8f * (float)P[P_VELS] / 127.0f * (1.0f - vel)) * (float)P[P_TLEVEL] / 100.0f;
    q = fm_minf(v->tenv, sus);
    c->tgain = lv * ((v->tenv - q) * nrm * 1.6f + (q * 0.16f + v->prs * (float)P[P_PRESS] / ((eng_p[P_PHS1] | eng_p[P_PHS2]) && !v->fixed ? 500.0f : 2000.0f)) * hold);
    c->sgain = lv * 1.3f * fm_sqrtf(fm_sqrtf(fm_clampf(f / 262.0f, 0.3f, 16.0f)));   /* the click, evened over the keyboard */
    c->tgain *= 1.0f - 0.75f * bowk;
    c->sgain *= (1.0f - bowk) * (1.0f + 0.5f * wind * v->hum);
    /* a gust sounds the strings by itself, as on an aeolian harp; breath is a bow too light to grip */
    c->air = lv * hold * ((v->gate ? 0.5f : 0.15f) * wind * wind * fm_maxf(0.0f, gust - 0.3f) + 0.10f * breath * v->bow);
    c->pos = map_pos(P[P_POS]) * (1.0f + wind * (0.45f * v->dr[1] + 0.35f * v->hum));
    c->pos = fm_clampf(c->pos, 0.02f, 0.5f);
    q = fm_minf(1.0f, 4.0f * (v->bow + v->lean));
    c->pos += (fm_clampf(c->pos + 0.16f * breath, 0.10f, 0.30f) - c->pos) * q;    /* where a bow can hold it */
    q = fm_minf(1.0f, v->bow + v->lean);
    c->bv = q > 0.0f ? 0.02f + 0.18f * q : 0.0f;
    c->bs = fm_maxf(1.0f, 4.4f - 2.0f * q + 1.5f * breath + 1.2f * wind * v->dr[0]);
    c->pkpos = map_pos(P[P_PKPOS]);
    c->pklv = fm_clampf((float)P[P_PKLVL] / 127.0f + m[DST_PICKUP], 0.0f, 1.0f);
    c->satg = 1.0f + (float)P[P_SAT] * 0.08f;
    c->satn = 1.0f / fm_sqrtf(c->satg);                                        /* thicker, not just louder */
    q = (float)P[P_MIX] / 127.0f;
    c->mix1 = fm_minf(1.0f, 2.0f * (1.0f - q)) * (1.0f + 0.7f * l1);
    c->mix2 = fm_minf(1.0f, 2.0f * q) * (1.0f + 0.7f * l2);
    pan = fm_clampf(0.5f + 0.5f * m[DST_PAN] + 0.4f * wind * v->dr[1] + 0.36f * v->side, 0.0f, 1.0f);
    q = v->env * fm_clampf(1.0f + m[DST_LEVEL], 0.0f, 2.0f) * (float)P[P_LEVEL] / 100.0f;
    q *= 1.0f - bowk * (1.0f - loud);       /* a bow is as loud as it is, however softly it was put down: from outside it is told */
    if (v->st == ST_STEAL)
        q = 0.0f;
    if (v->fr_n && v->fr_k == FR_GAP)
        q *= 0.06f;
    /* strings carry far more energy low than high: evened by 4 dB an octave, by the key, so vibrato is no tremolo */
    q *= fm_clampf(fm_exp2f((0.65f - 0.5f * fm_minf(1.0f, 3.0f * (v->bow + v->lean))) * ((float)v->note + (float)eng_p[P_TRANS] - 96.0f) / 12.0f), 0.25f, 2.6f);
    v->gl = q * (1.0f - pan) * 2.0f;                                           /* targets; the loop ramps v->amp */
    v->gr = q * pan * 2.0f;
}

/* One string for one control step: out = what is heard of it. The loop's delay is read by a 4-point Lagrange, flat and
 * never above 1; its four weights, and the taps' fractions, move in a straight line over the step (D itself moves by a
 * small part of a frame, or not at all), so a sample costs a few multiplies instead of a polynomial. With no wrap of
 * the buffer inside the step the indexes need no mask: the same code twice. */
static inline void lag_w(float f, float *c)
{
    float f1 = f + 1.0f, fm = f - 1.0f, f2 = f - 2.0f;
    c[0] = -f * fm * f2 * (1.0f / 6.0f);
    c[1] = f1 * fm * f2 * 0.5f;
    c[2] = -f1 * f * f2 * 0.5f;
    c[3] = f1 * f * fm * (1.0f / 6.0f);
}
static inline __attribute__((always_inline)) void string_loop(strng_t *s, uint32_t w, const float *e, const vctl_t *vc, float *out,
                                                               uint32_t mask, uint32_t n, int bowed)
{
    float *b = s->buf, D0 = s->D, D1 = D0 + (s->D_to - D0) * (float)n / (float)CTL, c[4], d[4];
    float z = s->z, a = 1.0f - s->a, g = s->g, inv = 1.0f / (float)n;
    uint32_t I = (uint32_t)(0.5f * (D0 + D1)), i, r, p, q, Ip, Iq;
    float c0, c1, c2, c3, d0, d1, d2, d3, fp, fq, dp, dq, pk = vc->pklv, bv = vc->bv, bs = vc->bs;
    lag_w(D0 - (float)I, c);
    lag_w(D1 - (float)I, d);
    c0 = c[0]; c1 = c[1]; c2 = c[2]; c3 = c[3];
    d0 = (d[0] - c0) * inv; d1 = (d[1] - c1) * inv; d2 = (d[2] - c2) * inv; d3 = (d[3] - c3) * inv;
    fp = 1.0f + D0 * vc->pos;               /* where it is touched */
    Ip = (uint32_t)fp;
    fp -= (float)Ip;
    dp = (D1 - D0) * vc->pos * inv;
    fq = 1.0f + D0 * vc->pkpos;             /* the pickup */
    Iq = (uint32_t)fq;
    fq -= (float)Iq;
    dq = (D1 - D0) * vc->pkpos * inv;
    r = w - I - 2u;
    p = w - Ip - 1u;
    q = w - Iq - 1u;
    if (mask == ~0u) {                      /* no wrap in here: start inside the buffer, then count */
        w &= SMASK; r &= SMASK; p &= SMASK; q &= SMASK;
    }
    for (i = 0; i < n; i++) {
        float x = c3 * b[r & mask] + c2 * b[(r + 1u) & mask] + c1 * b[(r + 2u) & mask] + c0 * b[(r + 3u) & mask], t;
        c0 += d0; c1 += d1; c2 += d2; c3 += d3;
        z += a * (x - z);
        if (bowed) {
            /* Stick and slip. The string's speed under the bow is the wave coming from one end less the one from the
             * other. Near the bow's speed it is held and carried along; past the grip it lets go and slides. That is
             * the whole of a violin's sawtooth. The push goes out both ways: into the write place and into the tap */
            float in = g * z, y = b[p & mask], dv = bv - (in - y), q2 = fm_fabsf(dv) * bs + 0.75f;
            q2 *= q2;
            q2 *= q2;
            t = q2 > 1.0f ? dv / q2 : dv;
            b[w & mask] = in + t + e[i] + 1e-18f;
            b[p & mask] = y - t;
            x -= y;
        } else {
            b[w & mask] = g * z + e[i] + 1e-18f;
            t = b[p & mask];
            x -= b[(p + 1u) & mask] + fp * (t - b[(p + 1u) & mask]);
            fp += dp;
        }
        if (pk > 0.0f) {
            t = b[(q + 1u) & mask];
            x -= pk * (t + fq * (b[q & mask] - t));
            fq += dq;
            q++;
        }
        out[i] = x;
        r++;
        p++;
        w++;
    }
    s->z = fm_flush(z);
    s->D = n == CTL ? s->D_to : D1;
}
static void string_run(strng_t *s, uint32_t w, const float *e, const vctl_t *vc, float *out)
{
    float move = s->D_to - s->D;
    uint32_t D = (uint32_t)s->D, i;
    int bowed = vc->bv > 0.0f && s->g > 0.0f;       /* a free end gives the bow nothing to pull against */
    if (fm_fabsf(move) > 0.25f) {           /* a glide or a deep bend: a sample at a time, each its own weights */
        float to = s->D_to, step = move / (float)CTL;
        for (i = 0; i < CTL; i++) {
            s->D_to = s->D + step * (float)CTL;
            string_loop(s, w + i, e + i, vc, out + i, SMASK, 1u, bowed);
        }
        s->D = s->D_to = to;
        return;
    }
    /* every index in the step runs from (w - D - 4) to (w + CTL): one stretch of the buffer? */
    if ((w & SMASK) >= D + 6u && (w & SMASK) + CTL + 2u < SLEN)
    {
        if (bowed)
            string_loop(s, w, e, vc, out, ~0u, CTL, 1);
        else
            string_loop(s, w, e, vc, out, ~0u, CTL, 0);
    } else
        string_loop(s, w, e, vc, out, SMASK, CTL, bowed);
}

static float pan_l[NVOICE], pan_r[NVOICE];
static void voice_run(voice_t *v, uint32_t vi, float *L, float *R)
{
    vctl_t c;
    uint32_t i, k;
    float peak = 0.0f, ex = 0.0f, l0 = pan_l[vi], r0 = pan_r[vi], dl, dr, spread, p1l, p2l, click_w;
    float e[CTL], o1[CTL], o2[CTL];
    voice_ctl(v, &c);
    dl = (v->gl - l0) / (float)CTL;
    dr = (v->gr - r0) / (float)CTL;
    spread = ((float)P[P_SPREAD] - 64.0f) / 64.0f;
    p1l = 0.5f * (1.0f - spread);
    p2l = 0.5f * (1.0f + spread);
    /* the touch: one click, or held noise, or both; nothing to do once it is over */
    if (v->click > 0.0f || c.tgain * c.blend + c.air > 1e-6f || fm_fabsf(v->lp1) + fm_fabsf(v->lp2) + fm_fabsf(v->hp) > 1e-7f) {
        float ng = c.tgain * c.blend + c.air, lp1 = v->lp1, lp2 = v->lp2, hp = v->hp;
        click_w = 1.0f / fm_clampf(0.12f * ENG_FS / v->f0, 6.0f, 60.0f);
        for (i = 0; i < CTL; i++) {
            float n;
            v->ns_ph += c.nr;
            if (v->ns_ph >= 1.0f) {
                v->ns_ph -= 1.0f;
                v->ns_a = v->ns_b;
                v->ns_b = rnd();
            }
            n = (v->ns_a + (v->ns_b - v->ns_a) * v->ns_ph) * ng;
            if (v->click > 0.0f) {
                float q = 1.0f - fm_fabsf(2.0f * v->click_ph - 1.0f);
                n += q * q * (3.0f - 2.0f * q) * c.sgain * v->click * (1.0f - c.blend);
                v->click_ph += click_w;
                if (v->click_ph >= 1.0f)
                    v->click = 0.0f;
            }
            if (c.drive > 1.0f)
                n = sat(n * c.drive);
            lp2 += c.hc_g * lp1;                                    /* hi cut, resonant */
            lp1 += c.hc_g * (n - lp2 - c.hc_r * lp1);
            if (c.hc_r < 0.0f)              /* past safe it whistles by itself: held to a whistle */
                lp1 = fm_clampf(lp1, -0.08f, 0.08f);
            hp += c.lc * (lp2 - hp);                                /* lo cut */
            e[i] = lp2 - hp;
            ex = fm_maxf(ex, fm_fabsf(e[i]));
        }
        v->lp1 = fm_flush(lp1);
        v->lp2 = fm_flush(lp2);
        v->hp = fm_flush(hp);
    } else {
        v->lp1 = v->lp2 = v->hp = 0.0f;
        for (i = 0; i < CTL; i++)
            e[i] = 0.0f;
    }
    if (vi == last_voice)
        for (i = 0; i < CTL && eng_touch_n < TOUCH_CAP; i += 4u) {
            eng_touch[eng_touch_n] = e[i];
            eng_touch_n++;
        }
    string_run(&v->s[0], v->w, e, &c, o1);
    string_run(&v->s[1], v->w, e, &c, o2);
    v->w += CTL;
    ex = fm_maxf(ex, c.bv * 0.5f);
    if (v->fr_n && v->fr_k == FR_HOLD) {    /* held samples: the string through an old sampler */
        uint32_t m = 3u + (v->trig + v->fr_n / 40u) % 4u * 4u;
        for (i = 0; i < CTL; i++) {
            o1[i] = o1[i - i % m];
            o2[i] = o2[i - i % m];
        }
    }
    {                                       /* how much of each string, in a straight line over the step */
        float k1 = v->mx1 < 0.0f ? c.mix1 : v->mx1, k2 = v->mx2 < 0.0f ? c.mix2 : v->mx2;
        float d1 = (c.mix1 - k1) / (float)CTL, d2 = (c.mix2 - k2) / (float)CTL;
        if (c.satg > 1.0f)
            for (i = 0; i < CTL; i++) {
                o1[i] = sat(o1[i] * (k1 += d1) * c.satg) * c.satn;
                o2[i] = sat(o2[i] * (k2 += d2) * c.satg) * c.satn;
            }
        else
            for (i = 0; i < CTL; i++) {
                o1[i] *= k1 += d1;
                o2[i] *= k2 += d2;
            }
        v->mx1 = c.mix1;
        v->mx2 = c.mix2;
    }
    for (i = 0; i < CTL; i++) {
        float x, y;
        l0 += dl;
        r0 += dr;
        x = (o1[i] * p1l + o2[i] * p2l) * l0;
        y = (o1[i] * p2l + o2[i] * p1l) * r0;
        L[i] += x;
        R[i] += y;
        peak = fm_maxf(peak, fm_fabsf(x) + fm_fabsf(y));
    }
    pan_l[vi] = v->gl;
    pan_r[vi] = v->gr;
    v->exc_lvl += (ex - v->exc_lvl) * (ex > v->exc_lvl ? 1.0f : 0.02f);
    v->lvl += (peak - v->lvl) * (peak > v->lvl ? 1.0f : 0.02f);
    if (v->st == ST_STEAL) {
        k = v->pend_vel;
        voice_start(v, v->pend_note, k & 0x7Fu, 0);
        if (k & 0x80u)
            v->gate = 0;
    } else if (!v->gate && v->env < 1e-4f)
        v->st = ST_FREE;
    else if (v->age > 700u && v->lvl < 2e-5f && v->exc_lvl < 2e-5f && !v->gate)
        v->st = ST_FREE;
}

/* ------------------------------------------------------- body, acoustics --- */
static float lfo_wave(float p, uint32_t k);
static void body_ctl(void)
{
    uint32_t i;
    float size = map_size(P[P_BSIZE]), q = 0.4f + 0.6f * (float)P[P_BRES] / 127.0f;
    for (i = 0; i < NRES; i++) {
        float f, g = (float)P[P_RG0 + i] / 127.0f, r, t60, m = (P[P_RL0 + i] - 64.0f) / 63.0f;
        lfo_s[2u + i] += (lfo_wave(lfo_ph + (float)(i + 1u) * 0.125f * P[P_LSPR] / 127.0f, i + 2u) - lfo_s[2u + i]) * 0.55f;
        m *= lfo_s[2u + i];                 /* its own tune, up to a fourth, and its own loudness, on the LFO */
        f = fm_minf(map_resf(P[P_RF0 + i]) * size * fm_exp2f(0.42f * m * fm_fabsf(m)), 12000.0f);
        res_hz[i] = f;
        t60 = 0.004f + 0.5f * q * q * q * g * g * fm_minf(1.0f, 500.0f / f + 0.15f);    /* FB: longer and louder */
        r = fm_expf(-6.9078f / (ENG_FS * t60));
        res[i].a1 = 2.0f * r * fm_cosf(TWO_PI * f / ENG_FS);
        res[i].a2 = -r * r;
        res[i].b = (1.0f - r * r) * 0.5f;
        res[i].g = g * g * (1.0f + 3.0f * q * g) * (1.0f + 0.85f * m);
    }
}

static float lfo_wave(float p, uint32_t k)   /* the LFO's shape at p; k: whose drift, in DRIFT every one has its own */
{
    uint32_t h;
    float a = fm_floorf(p);
    p -= a;
    switch (eng_p[P_LSHAPE] % LFO_N) {
    case LFO_SINE: return fm_sinf(TWO_PI * p);
    case LFO_TRI: return p < 0.5f ? 4.0f * p - 1.0f : 3.0f - 4.0f * p;
    case LFO_SAW: return 1.0f - 2.0f * p;
    case LFO_SQR: return p < 0.5f ? 1.0f : -1.0f;
    default:
        h = (lfo_n + (uint32_t)a + 77u * k) * 2654435761u;
        h ^= h >> 15;
        h *= 0x2C1B3C6Du;
        return (float)(int32_t)(h ^ h >> 13) * (1.0f / 2147483648.0f);
    }
}
static void lfo_step(void)
{
    uint32_t k;
    lfo_ph += map_lfo(P[P_LRATE]) * (float)CTL / ENG_FS;
    if (lfo_ph >= 1.0f) {
        lfo_ph -= 1.0f;
        lfo_n++;
    }
    lfo_v += (lfo_wave(lfo_ph, 0) - lfo_v) * 0.25f;     /* corners rounded: no clicks */
    for (k = 0; k < 2u; k++)
        lfo_s[k] += (lfo_wave(lfo_ph + 0.5f * (float)k * P[P_LSPR] / 127.0f, k) - lfo_s[k]) * 0.25f;
}

static void weather(void)                   /* slow and never the same: a gust 0..1, a sway -1..1 */
{
    float w = P[P_WIND] / 127.0f;
    if (gust_n-- == 0u) {
        float r = rnd() * 0.5f + 0.5f;
        gust_n = 200u + (uint32_t)((rnd() * 0.5f + 0.5f) * (2400.0f - 1500.0f * w));     /* 0.15 .. 1.9 s */
        gust_to = r * r * 1.1f;                                                         /* mostly calm, now and then strong */
        sway_to = rnd();
    }
    gust += (gust_to - gust) * (gust_to > gust ? 0.006f : 0.002f);
    sway += (sway_to - sway) * 0.003f;
    tear *= 0.985f;
}

/* FRAY for all strings at once: the last moment comes round again, forward, backward or at half speed */
static void stutter(float *L, float *R)
{
    float f = P[P_FRAY] / 127.0f, m = 0.0f;
    uint32_t i;
    if (!st_left && f > 0.12f && meter[M_OUT] > 0.004f
        && rnd() * 0.5f + 0.5f < (0.1f + 4.0f * f * f) * (float)CTL / ENG_FS) {
        uint32_t d = 1u << (uint32_t)((rnd() * 0.5f + 0.4999f) * 4.0f);
        st_len = (uint32_t)(quarter() * 0.25f) / d;                                     /* parts of a sixteenth: it falls in time */
        st_len = st_len < 256u ? 256u : st_len > HLEN - 64u ? HLEN - 64u : st_len;
        st_left = st_len * (2u + (uint32_t)((rnd() * 0.5f + 0.5f) * (2.0f + 5.0f * f)));
        st_left = st_left > 30000u ? 30000u : st_left;
        i = rng >> 5 & 3u;
        st_dir = i == 0u ? -1.0f : i == 1u ? 0.5f : 1.0f;
        st_at = 0;
        tear = 1.0f;
        tear_n++;
    }
    for (i = 0; i < CTL; i++) {
        float to = st_left ? 1.0f : 0.0f, x;
        st_mix += (to - st_mix) * 0.02f;
        if (st_left || st_mix > 1e-3f) {
            float p = (float)(st_at < st_len - 1u - st_at ? st_at : st_len - 1u - st_at) * (1.0f / 48.0f), at = (float)st_at * st_dir;
            uint32_t k = st_dir < 0.0f ? hi_w - 1u - st_at : hi_w - st_len + (uint32_t)at;
            x = (float)hist[k & (HLEN - 1u)] * (1.0f / 8192.0f) * fm_minf(1.0f, p);     /* no edge where it joins */
            L[i] += (x - L[i]) * st_mix;
            R[i] += (x - R[i]) * st_mix;
            if (++st_at >= st_len)
                st_at = 0;
            if (st_left)
                st_left--;
        } else {
            m = fm_clampf((L[i] + R[i]) * 4096.0f, -32000.0f, 32000.0f);
            hist[hi_w++ & (HLEN - 1u)] = (int16_t)m;
        }
    }
}

static float mdec(float m, float x) { return x > m ? x : m + (x - m) * 0.02f; }

static void fx_run(float *L, float *R)
{
    static const float RP[NRES] = {0.5f, 0.35f, 0.65f, 0.25f, 0.75f, 0.4f, 0.6f, 0.5f};
    uint32_t i, k;
    float bl[CTL] = {0}, br[CTL] = {0}, pk[M_N] = {0};
    float tb = fm_clampf((P[P_BMIX] - 0.35f * (P[P_MATTER] - 64.0f)) / 127.0f, 0.0f, 1.1f), tc = (float)P[P_CMIX] / 127.0f, td = (float)P[P_DMIX] / 127.0f,
          tr = (float)P[P_RMIX] / 127.0f, dt, dfb, rg, rc, cd, cs, ddt, dov, rov;
    static float dfb_dc;
    for (k = 0; k < NRES; k++) {            /* the body rings on the sum of all voices, as a real one does */
        float y1 = res[k].y1, y2 = res[k].y2, a1 = res[k].a1, a2 = res[k].a2, b = res[k].b, p = 0.0f;
        float gl = (1.0f - RP[k]) * 2.0f, gr = RP[k] * 2.0f, h = res[k].hold, dh;
        /* a mode that a pluck only taps would swell without end under a bow: past a level the wood gives way */
        dh = (res[k].g / (1.0f + 3.0f * fm_maxf(0.0f, res[k].lvl - 0.15f)) - h) * (1.0f / (float)CTL);
        for (i = 0; i < CTL; i++) {
            float y = b * (L[i] + R[i]) + a1 * y1 + a2 * y2;
            y2 = y1;
            y1 = y;
            h += dh;
            bl[i] += y * h * gl;
            br[i] += y * h * gr;
            p = fm_maxf(p, fm_fabsf(y));
        }
        res[k].hold = h;
        res[k].y1 = fm_flush(y1);
        res[k].y2 = fm_flush(y2);
        res[k].lvl = mdec(res[k].lvl, p * res[k].g);
    }
    dt = eng_p[P_DSYNC] ? quarter() * (float)DIV24[(eng_p[P_DSYNC] - 1u) % NDIV] / 24.0f : map_dtime(P[P_DTIME]) * ENG_FS;
    while (dt > (float)(DLEN - 8u))
        dt *= 0.5f;
    if (dtime_now <= 0.0f)
        dtime_now = dt;
    ddt = (dt - dtime_now) * 0.01f / (float)CTL;     /* a tape's glide, not a click */
    dfb = fm_minf((float)P[P_DFB], 127.0f) * (0.92f / 127.0f);
    dov = over_of(P[P_DFB]);
    dfb += 0.22f * dov;                     /* past safe: each echo louder than the one before, until the tape is full */
    rov = over_of(P[P_RDEC]);
    rg = map_decay(20.0f + (float)P[P_RDEC] * 0.8f);
    rc = 1.0f - fm_expf(-TWO_PI * map_cut(40.0f + (float)P[P_RCOL] * 0.65f) / ENG_FS);
    cd = 20.0f + (float)P[P_CDEPTH] * 4.0f;
    cs = 0.05f * fm_exp2f((float)P[P_CSPEED] * (7.0f / 127.0f)) * (float)CTL / ENG_FS;
    ch_ph += cs;
    if (ch_ph >= 1.0f)
        ch_ph -= 1.0f;
    {
        static float c1p, c2p;
        float c1 = cd * (1.02f + fm_sinf(TWO_PI * ch_ph)), c2 = cd * (1.02f + fm_cosf(TWO_PI * ch_ph));
        float d1 = (c1 - c1p) / (float)CTL, d2 = (c2 - c2p) / (float)CTL, g[4];
        for (k = 0; k < 4u; k++) {
            g[k] = fm_expf(-6.9078f * (float)RLEN[k] / (ENG_FS * rg));
            g[k] += rov * (1.012f - g[k]);  /* past safe: the fog no longer lifts, it gathers */
        }
        if (c1p == 0.0f) {
            c1p = c1; c2p = c2; d1 = d2 = 0.0f;
        }
        for (i = 0; i < CTL; i++) {
            float l, r, m, x, y, e0, e1, e2, e3, h;
            uint32_t j;
            sm_body += (tb - sm_body) * 0.001f;
            sm_ch += (tc - sm_ch) * 0.001f;
            sm_dl += (td - sm_dl) * 0.001f;
            sm_rv += (tr - sm_rv) * 0.001f;
            l = L[i] * (1.0f - sm_body) + bl[i] * sm_body * 0.7f;
            r = R[i] * (1.0f - sm_body) + br[i] * sm_body * 0.7f;
            /* chorus: two moving taps a quarter turn apart */
            cline[ci & (CLEN - 1u)] = 0.5f * (l + r);
            c1p += d1;
            c2p += d2;
            j = (uint32_t)c1p;
            x = cline[(ci - j) & (CLEN - 1u)];
            x += (c1p - (float)j) * (cline[(ci - j - 1u) & (CLEN - 1u)] - x);
            j = (uint32_t)c2p;
            y = cline[(ci - j) & (CLEN - 1u)];
            y += (c2p - (float)j) * (cline[(ci - j - 1u) & (CLEN - 1u)] - y);
            ci++;
            l += (x * 1.2f - l * 0.4f) * sm_ch;
            r += (y * 1.2f - r * 0.4f) * sm_ch;
            pk[M_CHORUS] = fm_maxf(pk[M_CHORUS], fm_fabsf(x - y) * sm_ch);
            /* delay */
            dtime_now += ddt;
            j = (uint32_t)dtime_now;
            x = (float)dline[(di - j) & (DLEN - 1u)];
            x += (dtime_now - (float)j) * ((float)dline[(di - j - 1u) & (DLEN - 1u)] - x);
            x *= 1.0f / 8192.0f;
            dlp += 0.45f * (x - dlp);
            h = dlp * dfb;
            if (dov > 0.0f) {
                dfb_dc += 0.002f * (h - dfb_dc);
                h = sat(h - dfb_dc);
            }
            h = fm_clampf((0.5f * (l + r) + h) * 8192.0f, -32000.0f, 32000.0f);
            dline[di & (DLEN - 1u)] = (int16_t)h;
            di++;
            x = dlp * sm_dl;
            pk[M_DELAY] = fm_maxf(pk[M_DELAY], fm_fabsf(x));
            l += x;
            r += x;
            /* reverb: two diffusers into a four-line feedback network */
            m = 0.35f * (l + r);
            y = ap1[ai1];
            x = m + 0.6f * y;
            ap1[ai1] = x;
            m = y - 0.6f * x;
            if (++ai1 >= AP1)
                ai1 = 0;
            y = ap2[ai2];
            x = m + 0.6f * y;
            ap2[ai2] = x;
            m = y - 0.6f * x;
            if (++ai2 >= AP2)
                ai2 = 0;
            e0 = rline[0][ri[0]]; e1 = rline[1][ri[1]]; e2 = rline[2][ri[2]]; e3 = rline[3][ri[3]];
            rlp[0] += rc * (e0 - rlp[0]); rlp[1] += rc * (e1 - rlp[1]);
            rlp[2] += rc * (e2 - rlp[2]); rlp[3] += rc * (e3 - rlp[3]);
            if (rov > 0.0f)
                for (k = 0; k < 4u; k++)
                    rlp[k] = sat(rlp[k]);
            h = 0.5f * (rlp[0] * g[0] + rlp[1] * g[1] + rlp[2] * g[2] + rlp[3] * g[3]);
            rline[0][ri[0]] = m + rlp[0] * g[0] - h + 1e-18f;
            rline[1][ri[1]] = m + rlp[1] * g[1] - h + 1e-18f;
            rline[2][ri[2]] = m + rlp[2] * g[2] - h + 1e-18f;
            rline[3][ri[3]] = m + rlp[3] * g[3] - h + 1e-18f;
            for (k = 0; k < 4u; k++)
                if (++ri[k] >= RLEN[k])
                    ri[k] = 0;
            x = (e0 + e2) * sm_rv * 0.7f;
            y = (e1 + e3) * sm_rv * 0.7f;
            pk[M_REVERB] = fm_maxf(pk[M_REVERB], fm_fabsf(x) + fm_fabsf(y));
            L[i] = l + x;
            R[i] = r + y;
        }
        c1p = c1;
        c2p = c2;
    }
    for (k = 0; k < 4u; k++)
        rlp[k] = fm_flush(rlp[k]);
    dlp = fm_flush(dlp);
    for (k = M_CHORUS; k < M_N; k++)
        meter[k] = mdec(meter[k], pk[k]);
}

static void clear_all(void)
{
    uint32_t i;
    for (i = 0; i < NVOICE; i++) {
        vo[i].st = ST_FREE;
        vo[i].gate = 0;
        vo[i].lvl = vo[i].exc_lvl = vo[i].env = vo[i].bow = vo[i].lean = 0.0f;
        pan_l[i] = pan_r[i] = 0.0f;
    }
    memset(dline, 0, sizeof dline);
    memset(cline, 0, sizeof cline);
    memset(rline, 0, sizeof rline);
    memset(hist, 0, sizeof hist);
    st_left = 0;
    st_mix = tear = 0.0f;
    snap_req++;
    memset(ap1, 0, sizeof ap1);
    memset(ap2, 0, sizeof ap2);
    for (i = 0; i < NRES; i++)
        res[i].y1 = res[i].y2 = res[i].lvl = res[i].hold = 0.0f;
    for (i = 0; i < 4u; i++)
        rlp[i] = 0.0f;
    x_touch = 0.0f;
    dlp = dc_x[0] = dc_x[1] = dc_y[0] = dc_y[1] = 0.0f;
    nheld = 0;
    kd[0] = kd[1] = kd[2] = kd[3] = 0;
    npend = noff = 0;
    seq_on = 0;
    pedal = 0;
}

void eng_init(void)
{
    uint32_t i;
    for (i = 0; i < NVOICE; i++) {
        vo[i].s[0].buf = sbuf[i][0];
        vo[i].s[1].buf = sbuf[i][1];
    }
    clear_all();
}
void eng_panic(void) { panic_req++; }       /* the render clears: the main loop never touches what it plays from */

void eng_render(int32_t *lr, uint32_t n, uint32_t gain_q12)
{
    uint32_t done, i;
    float gain = (float)gain_q12 * (8000000.0f / 4096.0f);
    if (panic_done != panic_req) {
        panic_done = panic_req;
        clear_all();
    }
#ifdef ENG_FOLLOW                           /* called a control step at a time there: this still once in 256 frames */
    static uint32_t part;
    if ((part++ & 7u) == 0u) {
#endif
    for (i = 0; i < P_N; i++) {             /* 25 ms behind the knob; there at once with a new sound */
        float d = (float)eng_p[i] - P[i];
        P[i] = snap_done != snap_req || fm_fabsf(d) < 0.03f ? (float)eng_p[i] : P[i] + d * 0.22f;
    }
    snap_done = snap_req;
    body_ctl();
#ifdef ENG_FOLLOW
    }
#endif
    for (done = 0; done + CTL <= n; done += CTL, lr += 2u * CTL) {
        float L[CTL] = {0}, R[CTL] = {0}, pk = 0.0f;
        while (ev_r != ev_w) {
            volatile ev_t *e = &evq[ev_r % EVQ];
            __asm__ volatile("" ::: "memory");
            if (e->type == 0)
                note_in(e->a, e->b, 0);
            else
                eng_midi(0xA0u, e->a, e->b);
            ev_r++;
        }
        clock_n++;
        lfo_step();
        weather();
        hands();
        ostinato();
        plucks();
        rest_n++;
        for (i = 0; i < NVOICE; i++)
            if (vo[i].st != ST_FREE) {
                voice_run(&vo[i], i, L, R);
                rest_n = 0;
            }
        if (rest_n > (uint32_t)(3.0f * ENG_FS / (float)CTL))
            poly = NVOICE;                  /* three seconds of rest: the voices eng_shed took come back */
        stutter(L, R);
        fx_run(L, R);
        for (i = 0; i < CTL; i++) {
            float l = L[i], r = R[i], y;
            y = l - dc_x[0] + 0.9985f * dc_y[0];     /* no DC to the speaker */
            dc_x[0] = l;
            dc_y[0] = y;
            l = sat(y * 0.65f);
            y = r - dc_x[1] + 0.9985f * dc_y[1];
            dc_x[1] = r;
            dc_y[1] = y;
            r = sat(y * 0.65f);
            pk = fm_maxf(pk, fm_maxf(fm_fabsf(l), fm_fabsf(r)));
            gain_now += (gain - gain_now) * 0.004f;
            lr[2u * i] = (int32_t)(l * gain_now);
            lr[2u * i + 1u] = (int32_t)(r * gain_now);
        }
        if (!(fm_fabsf(dc_y[0]) + fm_fabsf(dc_y[1]) < 1e6f)) {      /* no number any more: begin again rather than stay silent */
            int on = seq_on;
            clear_all();
            sm_body = sm_ch = sm_dl = sm_rv = dtime_now = gain_now = 0.0f;
            meter[M_OUT] = meter[M_CHORUS] = meter[M_DELAY] = meter[M_REVERB] = 0.0f;
            seq_on = (uint8_t)on;
            for (i = 0; i < 2u * CTL; i++)
                lr[i] = 0;
            heals++;
            continue;
        }
        dc_y[0] = fm_flush(dc_y[0]);
        dc_y[1] = fm_flush(dc_y[1]);
        meter[M_OUT] = mdec(meter[M_OUT], pk);
    }
}

void eng_snap(void) { snap_req++; }
uint32_t eng_heals(void) { return heals; }
#ifdef PLAT_HOST
void eng_poison(void) { volatile float z = 0.0f; sm_body = vo[last_voice].s[0].z = z / z; }     /* the tests: is it healed? */
#endif
float eng_wind(void) { return P[P_WIND] / 127.0f * (0.8f * sway + 0.9f * gust); }
float eng_glitch(uint32_t *n) { *n = tear_n; return tear; }

void eng_shed(void)
{
    if (poly > 4u)
        poly--;
}
int eng_poly(void) { return (int)poly; }

/* ---------------------------------------------------------------- views --- */
void eng_view(uint32_t i, eng_view_t *o)
{
    const voice_t *v = &vo[i % NVOICE];
    o->note = v->st == ST_FREE ? -1 : (int8_t)v->note;
    o->gate = v->gate;
    o->vel = v->vel;
    o->trig = v->trig;
    o->env = v->env;
    o->tenv = v->tenv;
    o->fenv = v->fenv;
    o->exc = v->exc_lvl;
    o->lvl = v->st == ST_FREE ? 0.0f : v->lvl;
    o->f0 = v->f0;
    o->bow = o->note < 0 ? 0.0f : fm_minf(1.0f, v->bow + v->lean);
    o->torn = v->fr_n != 0;
    o->prs = v->prs;
    o->side = v->side;
    o->root = v->root;
    o->nk = v->nk;
    {
        uint32_t k;
        for (k = 0; k < sizeof o->hk; k++)
            o->hk[k] = v->hk[k];
    }
    o->pitch = v->pitch;
}

/* The loop holds the wave going out and coming back. Their sum at each place is the string itself: both ends still
 * with phase +, one end swinging free with phase -. */
void eng_shape(uint32_t i, uint32_t s, float *y, uint32_t n)
{
    const voice_t *v = &vo[i % NVOICE];
    const strng_t *t = &v->s[s & 1u];
    float D = t->D, sign = t->g < 0.0f ? 1.0f : -1.0f;
    uint32_t k, w = v->w - 1u;
    for (k = 0; k < n; k++) {
        float p = 0.5f * D * (float)k / (float)(n - 1u);
        y[k] = t->buf[(w - (uint32_t)p) & SMASK] + sign * t->buf[(w - (uint32_t)(D - p)) & SMASK];
    }
}
float eng_res_level(uint32_t i) { return res[i % NRES].lvl; }
float eng_lfo(void) { return lfo_v; }
float eng_lfo_phase(void) { return lfo_ph; }
float eng_lfo_of(uint32_t k) { return lfo_s[k % (2u + NRES)]; }
float eng_res_hz(uint32_t i) { return res_hz[i % NRES]; }
float eng_wheel(void) { return wheel; }
float eng_meter(uint32_t m) { return meter[m % M_N]; }

void eng_body_model(uint32_t m)
{
    uint32_t i;
    m %= NBODY;
    for (i = 0; i < NRES; i++) {
        float v = fm_log2f((float)BODY[m].hz[i] / 60.0f) * (127.0f / 7.0f);
        eng_p[P_RF0 + i] = (uint8_t)fm_clampf(v + 0.5f, 0.0f, 127.0f);
        eng_p[P_RG0 + i] = BODY[m].g[i];
    }
    eng_p[P_BMODEL] = (uint8_t)m;
}
