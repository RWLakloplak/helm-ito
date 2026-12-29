/* Helm & Ito: the parameters, their ranges and what each value means in real units. Engine and screen both read this
 * file, so a number on the screen is always the number the sound uses. */
#pragma once
#include <stdint.h>
#include "fastmath.h"

enum {
    /* TOUCH: what hits the string */
    P_BLEND, P_NRATE, P_HICUT, P_HRESO, P_LOCUT, P_DRIVE, P_POS, P_TLEVEL,
    /* VIBRATION: the two strings */
    P_DEC1, P_DMP1, P_PHS1, P_SHARP, P_DEC2, P_DMP2, P_PHS2, P_RATIO,
    P_PKPOS, P_PKLVL, P_DETUNE, P_MIX, P_SPREAD, P_SAT, P_LEVEL, P_GLIDE,
    /* envelopes: touch, string, free */
    P_TA, P_TD, P_TS, P_PRESS, P_SA, P_SD, P_SS, P_SR, P_FA, P_FD, P_FS, P_FR,
    /* LFO */
    P_LRATE, P_LSHAPE, P_LFADE, P_VIB,
    /* modulation matrix: four slots of source, amount, destination */
    P_MSRC0, P_MSRC1, P_MSRC2, P_MSRC3, P_MAMT0, P_MAMT1, P_MAMT2, P_MAMT3, P_MDST0, P_MDST1, P_MDST2, P_MDST3,
    /* BODY: eight resonators */
    P_BMODEL, P_BSIZE, P_BRES, P_BMIX,
    P_RF0, P_RF1, P_RF2, P_RF3, P_RF4, P_RF5, P_RF6, P_RF7,
    P_RG0, P_RG1, P_RG2, P_RG3, P_RG4, P_RG5, P_RG6, P_RG7,
    /* ACOUSTICS */
    P_CDEPTH, P_CSPEED, P_CMIX, P_DTIME, P_DFB, P_DMIX, P_DSYNC, P_RDEC, P_RCOL, P_RMIX,
    /* playing */
    P_AMODE, P_ARATE, P_AOCT, P_AGATE, P_TEMPO, P_TRANS, P_TUNE, P_VELS,
    /* gestures: each moves many of the above at once, on top of the sound (voice_ctl). 0, 64, 0, 0 leave it as it is */
    P_HAND, P_MATTER, P_WIND, P_FRAY,
    /* the hands (ARP): how held keys are played */
    P_FAN, P_ANCHOR, P_WEAVE, P_RING,
    /* the ostinato (SEQ): how the phrase lives on */
    P_CELL, P_DRIFT, P_PULL, P_RATCHET,
    P_ALATCH,
    /* the LFO on each string and each resonator by itself (64: not at all), and how far apart in its wave they stand */
    P_LS1, P_LS2, P_LSPR, P_RL0, P_RL1, P_RL2, P_RL3, P_RL4, P_RL5, P_RL6, P_RL7,
    /* the neck: how many strings there are, how long a bend takes, how hard the finger comes down for it */
    P_NSTR, P_SLIDE, P_HAMMER,
    P_N
};

enum { SRC_OFF, SRC_LFO, SRC_ENV, SRC_VEL, SRC_PRESS, SRC_KEY, SRC_WHEEL, SRC_N };
enum { DST_OFF, DST_PITCH, DST_LEVEL, DST_PAN, DST_HICUT, DST_LOCUT, DST_BLEND, DST_NRATE, DST_DECAY, DST_DAMP,
       DST_RATIO, DST_PICKUP, DST_N };
enum { LFO_SINE, LFO_TRI, LFO_SAW, LFO_SQR, LFO_RAND, LFO_N };
#define FREE_STR 7u                         /* P_NSTR: 0 .. 6 are 1 .. 7 strings; this: a string for every key, as a piano has */
#define NRATIO 16
#define NDIV 6                              /* 1/4 1/8 1/8T 1/16 1/16T 1/32 */
/* 127 is as far as a thing is safe. Some may go on to PMAX: past it the sound may howl, freeze or break, and that is the point */
#define PMAX 139u
static inline float over_of(float v) { return v > 127.0f ? (v - 127.0f) * (1.0f / 12.0f) : 0.0f; }     /* 0 safe .. 1 as far over as it goes */
#define NBODY 8                             /* body models */
#define NRES 8

extern const float RATIO[NRATIO];
extern const uint8_t DIV24[NDIV];           /* a division in 24ths of a quarter */

static inline float map_time(float v) { return 0.001f * fm_exp2f(v * (13.0f / 127.0f)); }          /* 1 ms .. 8.2 s */
static inline float map_decay(float v) { return 0.05f * fm_exp2f(v * (9.0f / 127.0f)); }           /* T60: 50 ms .. 25.6 s */
static inline float map_cut(float v) { return 40.0f * fm_exp2f(v * (8.8f / 127.0f)); }             /* 40 Hz .. 17.8 kHz */
static inline float map_locut(float v) { return 15.0f * fm_exp2f(v * (8.0f / 127.0f)); }           /* 15 Hz .. 3.8 kHz */
static inline float map_resf(float v) { return 60.0f * fm_exp2f(v * (7.0f / 127.0f)); }            /* 60 Hz .. 7.7 kHz */
static inline float map_lfo(float v) { return 0.05f * fm_exp2f(v * (8.6f / 127.0f)); }             /* 0.05 .. 19 Hz */
static inline float map_size(float v) { return fm_exp2f((64.0f - v) * (1.0f / 64.0f)); }           /* x2 (small) .. x0.5 (big) */
static inline float map_dtime(float v) { return 0.010f * fm_exp2f(v * (6.18f / 127.0f)); }         /* 10 .. 725 ms */
static inline float map_pos(float v) { return 0.02f + v * (0.48f / 127.0f); }                      /* 2 % .. 50 % of the string */
