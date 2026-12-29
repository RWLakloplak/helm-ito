/* Helm & Ito's sound engine. The audio interrupt calls eng_render; the main loop posts notes and reads the views. */
#pragma once
#include <stdint.h>
#include "params.h"

#define NVOICE 8
#define ENG_FS 44100.0f
#define CTL 32u                             /* frames per control step: 0.73 ms */

extern uint8_t eng_p[P_N];                  /* the sound being played; a byte each, so either side may write one */

/* the phrase: up to 16 steps of up to 4 notes. The ostinato plays cells of it */
#define NSTEP 16
typedef struct { uint8_t note[4], vel; } step_t;
typedef struct { step_t step[NSTEP]; uint8_t len, gate, rate, rsv; uint16_t lock; } seq_t;     /* rate: a DIV24; lock: a bit for each step that never drifts */
extern seq_t eng_seq;

#ifdef ENG_FOLLOW                           /* not on the FM-1: a host's song, as it stands at the next control step. bpm 0: there is none */
typedef struct { float bpm; int playing; double beat; } eng_song_t;
extern eng_song_t eng_song;
#endif

void eng_init(void);
void eng_panic(void);                       /* silence at once */
void eng_render(int32_t *lr, uint32_t n, uint32_t gain_q12);

/* main loop side: queued, played at the next control step */
void eng_note(int note, int vel);           /* vel 0 = off */
void eng_pressure(int note, int v);
/* audio side (MIDI in is read in the render) */
void eng_midi(uint32_t st, uint32_t d1, uint32_t d2);
/* Outside keys (MIDI in) are not the pads: they have a wider touch, no lean of their own, and each its own curve. */
enum { XL_TOUCH, XL_WHEEL, XL_BREATH, XL_FORCE, XL_N };         /* what leans on the string for them: aftertouch, CC 1, CC 2 / 11, how hard the key was hit */
typedef struct { float curve, range; uint8_t lean; } eng_ext_t;                 /* exponent of the velocity; dB from softest to hardest */
extern eng_ext_t eng_ext;
/* every key pressed, pads and MIDI alike, for whoever records them */
typedef struct { uint8_t note, vel, raw, ext; int8_t step; uint32_t t; } eng_key_t;      /* step: the ostinato's nearest, -1 at rest; t: control steps */
int eng_key_take(eng_key_t *k);             /* main loop; 0: none */
uint32_t eng_now(void);                     /* the same clock */
void eng_skip(uint32_t step, uint32_t note);            /* it was just played by hand: the ostinato leaves it out once */
void eng_play(int on);                      /* sequencer */
int eng_playing(void);
int eng_step(void);                         /* the step sounding, -1 stopped */
void eng_shed(void);                        /* the render ran long: one voice fewer */
int eng_poly(void);                         /* the voices allowed now */

/* what the sound is doing, for the screen and the lights: measured in the engine, never guessed */
typedef struct {
    int8_t note;                            /* -1 = silent */
    uint8_t gate, vel;
    uint32_t trig;                          /* counts note starts on this voice */
    float env, tenv, fenv;                  /* string, touch and free envelope, 0..1 */
    float exc;                              /* the touch signal's level now */
    float lvl;                              /* the voice's output level now */
    float f0;
    float bow;                              /* how hard the bow is on it, 0..1 */
    uint8_t torn;                           /* a glitch holds this string now */
    float prs, side;                        /* key pressure; which hand it was: -1 left .. 1 right */
    uint8_t root, nk, hk[6];                /* the note it was plucked at; the keys that are down on this string, the last one sounds */
    float pitch;                            /* where it is between them now, semitones */
} eng_view_t;
void eng_view(uint32_t v, eng_view_t *o);
/* voice v's string s as it stands this instant: n points of displacement from one end to the other */
void eng_shape(uint32_t v, uint32_t s, float *y, uint32_t n);
float eng_res_level(uint32_t i);            /* resonator i's own output level */
float eng_lfo(void);                        /* -1..1 */
float eng_lfo_phase(void);                  /* 0..1 */
float eng_lfo_of(uint32_t k);               /* the same for one thing: 0, 1 the strings, 2 .. 9 the resonators */
float eng_res_hz(uint32_t i);               /* where resonator i stands now */
float eng_wheel(void);
/* who plucked last, and what: counts every pluck of one player */
enum { WHO_LOW, WHO_HIGH, WHO_DRONE, WHO_OST, WHO_N };
uint32_t eng_pluck(uint32_t who, int *note);
uint32_t eng_held(uint8_t *note);           /* the keys the hands play from, low to high, 16 at most */
void eng_cell(uint32_t *start, uint32_t *len);          /* the part of the phrase going round now */
int eng_mut(uint32_t step);                 /* how far this step has drifted, semitones */
int eng_root(void);                         /* the note the phrase is pulled to; 0 without a phrase */
void eng_cell_of(uint32_t v, uint32_t phrase, uint32_t *len, uint32_t *slip);    /* what CELL at v means */
enum { M_OUT, M_CHORUS, M_DELAY, M_REVERB, M_N };
float eng_meter(uint32_t m);
#define TOUCH_CAP 200u                      /* the last note's touch signal, every 4th frame: the first 18 ms */
extern volatile float eng_touch[TOUCH_CAP];
extern volatile uint32_t eng_touch_n;
float eng_wind(void);                       /* the drift every string feels now, about -1..1; 0 with WIND at 0 */
float eng_glitch(uint32_t *n);              /* 1 as something tears, falling to 0; n counts the tears */
uint32_t eng_heals(void);                   /* times the engine had to begin again: 0, if all is well */
void eng_snap(void);                        /* a new sound: no gliding from the old one's values */
void eng_body_model(uint32_t m);            /* the model's eight resonators into eng_p */
