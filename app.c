/* SPDX-License-Identifier: MPL-2.0 */
/* Helm & Ito: the panel, the screen and the memory. The sound is dsp/eng.c.
 *
 * The rule of the screen: nothing moves unless the engine moved it. A stem is a string as it stands in its delay line,
 * the petals are its touch, the wind is the engine's wind, the tree flowers as the body rings (screen.inc).
 * Part of the unity build, after the platform (gfx.c and announce.c are in scope). */
#include "fastmath.h"
#include "eng.h"
#include "presets.inc"

/* ------------------------------------------------------------- the words --- */
typedef enum { F_NUM, F_PCT, F_BIP, F_BLEND, F_CUT, F_LOCUT, F_POS, F_DECAY, F_PHASE, F_RATIO, F_TIME, F_LFO, F_SHAPE, F_SRC,
               F_DST, F_BODY, F_SIZE, F_RESF, F_DTIME, F_SYNC, F_DIV, F_OCT, F_BPM, F_TRANS, F_TUNE, F_DET, F_MIX, F_HAND, F_MATTER, F_WIND, F_FRAY,
               F_FAN, F_ANCHOR, F_WEAVE, F_RING, F_CELL, F_DRIFT, F_PULL, F_RATCHET, F_ONOFF, F_NSTR } fmt_t;
typedef struct { const char *label; uint8_t fmt, max, def, step; } pdef_t;
static const pdef_t PD[P_N] = {
    [P_BLEND] = {"TOUCH", F_BLEND, 127, 20, 3}, [P_NRATE] = {"GRAIN", F_PCT, 127, 100, 3},
    [P_HICUT] = {"HI CUT", F_CUT, 127, 100, 2}, [P_HRESO] = {"RESO", F_PCT, PMAX, 10, 3},
    [P_LOCUT] = {"LO CUT", F_LOCUT, 127, 10, 2}, [P_DRIVE] = {"DRIVE", F_PCT, PMAX, 0, 3},
    [P_POS] = {"PLUCK AT", F_POS, 127, 30, 2}, [P_TLEVEL] = {"FORCE", F_PCT, PMAX, 100, 2},
    [P_DEC1] = {"DECAY 1", F_DECAY, PMAX, 84, 2}, [P_DMP1] = {"DAMP 1", F_PCT, 127, 36, 2},
    [P_PHS1] = {"PHASE 1", F_PHASE, 1, 0, 1}, [P_SHARP] = {"SHARP", F_PCT, 127, 0, 3},
    [P_DEC2] = {"DECAY 2", F_DECAY, PMAX, 80, 2}, [P_DMP2] = {"DAMP 2", F_PCT, 127, 32, 2},
    [P_PHS2] = {"PHASE 2", F_PHASE, 1, 0, 1}, [P_RATIO] = {"RATIO", F_RATIO, NRATIO - 1, 3, 1},
    [P_PKPOS] = {"PICKUP", F_POS, 127, 60, 2}, [P_PKLVL] = {"PU LEVEL", F_PCT, 127, 0, 3},
    [P_DETUNE] = {"DETUNE", F_DET, 127, 66, 1}, [P_MIX] = {"MIX 1-2", F_MIX, 127, 50, 3},
    [P_SPREAD] = {"SPREAD", F_BIP, 127, 84, 3}, [P_SAT] = {"SATUR", F_PCT, PMAX, 0, 3},
    [P_LEVEL] = {"LEVEL", F_PCT, PMAX, 90, 2}, [P_GLIDE] = {"GLIDE", F_TIME, 127, 0, 3},
    [P_TA] = {"ATTACK", F_TIME, 127, 0, 2}, [P_TD] = {"DECAY", F_TIME, 127, 46, 2}, [P_TS] = {"SUSTAIN", F_PCT, 127, 0, 3},
    [P_PRESS] = {"LEAN", F_PCT, PMAX, 50, 3},
    [P_SA] = {"ATTACK", F_TIME, 127, 0, 2}, [P_SD] = {"DECAY", F_TIME, 127, 127, 2}, [P_SS] = {"SUSTAIN", F_PCT, 127, 127, 3},
    [P_SR] = {"RELEASE", F_TIME, 127, 82, 2},
    [P_FA] = {"ATTACK", F_TIME, 127, 20, 2}, [P_FD] = {"DECAY", F_TIME, 127, 90, 2}, [P_FS] = {"SUSTAIN", F_PCT, 127, 0, 3},
    [P_FR] = {"RELEASE", F_TIME, 127, 80, 2},
    [P_LRATE] = {"RATE", F_LFO, PMAX, 90, 2}, [P_LSHAPE] = {"SHAPE", F_SHAPE, LFO_N - 1, 0, 1},
    [P_LFADE] = {"FADE IN", F_TIME, 127, 90, 3}, [P_VIB] = {"VIBRATO", F_PCT, PMAX, 0, 3},
    [P_MSRC0 ... P_MSRC3] = {"SOURCE", F_SRC, SRC_N - 1, 0, 1}, [P_MAMT0 ... P_MAMT3] = {"AMOUNT", F_BIP, 127, 64, 2},
    [P_MDST0 ... P_MDST3] = {"TARGET", F_DST, DST_N - 1, 0, 1},
    [P_BMODEL] = {"BODY", F_BODY, NBODY - 1, 1, 1}, [P_BSIZE] = {"SIZE", F_SIZE, 127, 64, 2},
    [P_BRES] = {"RING", F_PCT, PMAX, 64, 3}, [P_BMIX] = {"BODY MIX", F_PCT, PMAX, 50, 3},
    [P_RF0 ... P_RF7] = {"TUNE", F_RESF, 127, 64, 1}, [P_RG0 ... P_RG7] = {"FB", F_PCT, PMAX, 64, 3},
    [P_CDEPTH] = {"DEPTH", F_PCT, PMAX, 50, 3}, [P_CSPEED] = {"SPEED", F_PCT, 127, 50, 3}, [P_CMIX] = {"CHORUS", F_PCT, PMAX, 0, 3},
    [P_DTIME] = {"TIME", F_DTIME, 127, 100, 2}, [P_DFB] = {"FEEDBK", F_PCT, PMAX, 50, 3}, [P_DMIX] = {"DELAY", F_PCT, PMAX, 0, 3},
    [P_DSYNC] = {"SYNC", F_SYNC, NDIV, 0, 1},
    [P_RDEC] = {"DECAY", F_PCT, PMAX, 64, 3}, [P_RCOL] = {"COLOR", F_PCT, 127, 80, 3}, [P_RMIX] = {"REVERB", F_PCT, PMAX, 30, 3},
    [P_AMODE] = {"HANDS", F_ONOFF, 1, 0, 1}, [P_ARATE] = {"STEP", F_DIV, NDIV - 1, 1, 1},
    [P_AOCT] = {"SPAN", F_OCT, 3, 0, 1}, [P_AGATE] = {"GATE", F_PCT, 127, 70, 3}, [P_TEMPO] = {"TEMPO", F_BPM, 200, 70, 1},
    [P_TRANS] = {"TRANSP", F_TRANS, 72, 36, 1}, [P_TUNE] = {"TUNE", F_TUNE, 100, 50, 1}, [P_VELS] = {"VELOCITY", F_PCT, 127, 80, 3},
    [P_HAND] = {"HAND", F_HAND, 127, 0, 3}, [P_MATTER] = {"MATTER", F_MATTER, 127, 64, 3}, [P_WIND] = {"WIND", F_WIND, PMAX, 0, 3},
    [P_FRAY] = {"FRAY", F_FRAY, PMAX, 0, 3},
    [P_FAN] = {"FAN", F_FAN, 127, 84, 3}, [P_ANCHOR] = {"ANCHOR", F_ANCHOR, 127, 64, 3}, [P_WEAVE] = {"WEAVE", F_WEAVE, 127, 0, 3},
    [P_RING] = {"RING", F_RING, 127, 64, 3}, [P_CELL] = {"CELL", F_CELL, 127, 0, 3}, [P_DRIFT] = {"DRIFT", F_DRIFT, 127, 0, 3},
    [P_PULL] = {"PULL", F_PULL, 127, 0, 3}, [P_RATCHET] = {"RATCHET", F_RATCHET, 127, 0, 3}, [P_ALATCH] = {"HOLD", F_ONOFF, 1, 0, 1},
    [P_LS1] = {"STRING 1", F_BIP, 127, 64, 3}, [P_LS2] = {"STRING 2", F_BIP, 127, 64, 3}, [P_LSPR] = {"SPREAD", F_PCT, 127, 64, 3},
    [P_RL0 ... P_RL7] = {"SWAY", F_BIP, 127, 64, 3},
    [P_NSTR] = {"STRINGS", F_NSTR, FREE_STR, FREE_STR, 1}, [P_SLIDE] = {"SLIDE", F_TIME, 127, 62, 3}, [P_HAMMER] = {"HAMMER", F_PCT, 127, 0, 3},
};
static const char *const N_SHAPE[] = {"SINE", "TRI", "SAW", "SQUARE", "DRIFT"};
static const char *const N_SRC[] = {"OFF", "LFO", "FREE ENV", "VELOC", "LEAN", "KEY", "WHEEL"};
static const char *const N_DST[] = {"OFF", "PITCH", "LEVEL", "PAN", "HI CUT", "LO CUT", "TOUCH", "GRAIN", "DECAY", "DAMP", "RATIO",
                                    "PICKUP"};
static const char *const N_BODY[] = {"FLAT", "GUITAR", "KOTO", "VIOLIN", "CELLO", "HARP", "BANJO", "BELL"};
static const char *const N_DIV[] = {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
static const char *const N_RATIO[] = {"1:2", "2:3", "3:4", "1:1", "9:8", "6:5", "5:4", "4:3", "3:2", "8:5", "5:3", "7:4", "2:1", "5:2",
                                      "3:1", "4:1"};

static const char *const N_LEAN[] = {"TOUCH", "WHEEL", "BREATH", "FORCE"};

/* pages: a button, its pages in turn; K1..K4 each a parameter, or one of these */
enum { V_NONE = 200, V_DEC12, V_DMP12, V_SLOT, V_SRC, V_AMT, V_DST, V_RES, V_RF, V_RG, V_RL, V_RLALL, V_STEP, V_LOCK, V_SRATE, V_PADS, V_XCURVE, V_XRANGE, V_XLEAN };
enum { G_PLAY, G_TOUCH, G_STRING, G_ENV, G_FREE, G_LFO, G_SPLIT, G_MATRIX, G_BODY, G_CHORUS, G_DELAY, G_REVERB, G_HANDS, G_SEQ, G_OUT, G_KEYS, G_NECK };
typedef struct { const char *name; uint8_t btn, view, k[4]; const char *say; } page_t;       /* say: what this page is, in a few words */
static const page_t PAGE[] = {
    {"PLAY", B_HOME, G_PLAY, {P_HAND, P_MATTER, P_WIND, P_FRAY}, 0},
    {"TOUCH", B_EDIT, G_TOUCH, {P_BLEND, P_NRATE, P_HICUT, P_HRESO}, "What strikes or rubs the string"},
    {"FINGER", B_EDIT, G_TOUCH, {P_LOCUT, P_DRIVE, P_POS, P_TLEVEL}, "Where it is touched, and how hard"},
    {"STRINGS", B_SEL, G_STRING, {V_DEC12, V_DMP12, P_MIX, P_BMIX}, "Both strings together"},
    {"STRING 1", B_SEL, G_STRING, {P_DEC1, P_DMP1, P_PHS1, P_SHARP}, "The first string"},
    {"STRING 2", B_SEL, G_STRING, {P_DEC2, P_DMP2, P_PHS2, P_RATIO}, "The second string, tuned to the first"},
    {"PICKUP", B_SEL, G_STRING, {P_PKPOS, P_PKLVL, P_DETUNE, P_MIX}, "Where the string is heard"},
    {"NECK", B_SEL, G_NECK, {P_NSTR, P_SLIDE, P_HAMMER, V_NONE}, "A key too many bends the nearest string"},
    {"TOUCH ENV", B_ENV, G_ENV, {P_TA, P_TD, P_TS, P_PRESS}, "How long the touch lasts"},
    {"STRING ENV", B_ENV, G_ENV, {P_SA, P_SD, P_SS, P_SR}, "How the note swells and leaves"},
    {"FREE ENV", B_ENV, G_FREE, {P_FA, P_FD, P_FS, P_FR}, "A shape for the matrix to use"},
    {"LFO", B_LFO, G_LFO, {P_LRATE, P_LSHAPE, P_LFADE, P_VIB}, "One slow wave, for everything"},
    {"UNDERTOW", B_LFO, G_SPLIT, {P_LS1, P_LS2, V_RLALL, P_LSPR}, "The wave, for each part by itself"},
    {"MATRIX", B_LFO, G_MATRIX, {V_SLOT, V_SRC, V_AMT, V_DST}, "Four vines: what moves what"},
    {"BODY", B_FX, G_BODY, {P_BMODEL, P_BSIZE, P_BRES, P_BMIX}, "The wood the strings are on"},
    {"BLOSSOMS", B_FX, G_BODY, {V_RES, V_RF, V_RG, V_RL}, "Its eight resonances, one by one"},
    {"CHORUS", B_FX, G_CHORUS, {P_CDEPTH, P_CSPEED, V_NONE, P_CMIX}, "The string and its reflections"},
    {"DELAY", B_FX, G_DELAY, {P_DTIME, P_DFB, P_DSYNC, P_DMIX}, "Glints on the water, each an echo"},
    {"REVERB", B_FX, G_REVERB, {P_RDEC, P_RCOL, V_NONE, P_RMIX}, "Mist in the dunes"},
    {"HANDS", B_ARP, G_HANDS, {P_FAN, P_ANCHOR, P_WEAVE, P_RING}, 0},
    {"TIME", B_ARP, G_HANDS, {P_ARATE, P_TEMPO, P_AOCT, P_ALATCH}, "How fast the hands are, how wide"},
    {"OSTINATO", B_SEQ, G_SEQ, {P_CELL, P_DRIFT, P_PULL, P_RATCHET}, 0},
    {"PHRASE", B_SEQ, G_SEQ, {V_STEP, V_LOCK, V_SRATE, P_TEMPO}, "A locked step never drifts"},
    {"OUTPUT", B_GLO, G_OUT, {P_SPREAD, P_SAT, P_LEVEL, P_GLIDE}, "Width, warmth and level"},
    {"TUNING", B_GLO, G_OUT, {P_TRANS, P_TUNE, P_VELS, V_NONE}, "Pitch, and how keys feel"},
    {"KEYS", B_GLO, G_KEYS, {V_PADS, V_XCURVE, V_XRANGE, V_XLEAN}, "Play: left the pads, right your MIDI keys"},
};
#define NPAGE (sizeof PAGE / sizeof PAGE[0])

/* -------------------------------------------------------------- memory --- */
#define NUSER 16u
#define SET_MAGIC 0x484E4D34u                /* HNM4 */
#define SET_MAGIC3 0x484E4D33u               /* before Helm & Ito: no curves for the keys, no tempo */
#define SET_MAGIC2 0x484E4D32u               /* before the hands: 24 factory sounds, the phrase without its locks */
#define SET_MAGIC1 0x484E4D31u               /* before the gestures: 16 factory sounds */
#define BANK_MAGIC 0x484E4235u
#define BANK_MAGIC3 0x484E4234u              /* before the neck: P_NSTR parameters a sound */
#define BANK_MAGIC2 0x484E4233u              /* before the hands: P_FAN parameters a sound */
#define BANK_MAGIC1 0x484E4232u              /* before the gestures: P_HAND parameters a sound */
typedef struct {
    uint32_t magic;
    int8_t octave;
    uint8_t preset, rsv[2];
    seq_t seq;
    uint8_t pads, xcurve, xrange, xlean, tempo, more[3];        /* how pads and outside keys feel: yours, whatever sound is on */
} settings_t;
typedef struct { uint32_t magic; int8_t octave; uint8_t preset, rsv[2]; seq_t seq; } settings3_t;
typedef struct { uint32_t magic; int8_t octave; uint8_t preset, rsv[2]; step_t step[NSTEP]; uint8_t len, gate; } settings2_t;      /* as it was */
typedef struct { uint8_t used, p[P_N]; } patch_t;
typedef struct { uint32_t magic; patch_t u[NUSER]; } bank_t;
_Static_assert(sizeof(bank_t) <= PLAT_STORE_MAX, "the user sounds must fit one store object");
static settings_t set;
static bank_t bank PLAT_POOL;

/* the panel's state */
static struct {
    char msg[2][24];
    uint32_t msg_until, keys, btn, frame_t, slow_t, rec_t;
    uint8_t note[NKEYS], prs[NKEYS];
    uint8_t page, slot, res, step, armed, saving, dirty, moved, rec_new;
    uint8_t focus, back, turned;             /* the knob last turned; where a held button came from, and whether a knob was turned meanwhile */
    uint32_t focus_t, held_t;
    uint32_t last_trig[NVOICE], edited;      /* the keys' feel was turned: saved when you leave its page */
    uint8_t hit[2][2];                       /* the last velocity as it came and as it counted: pads, outside */
    uint32_t turn_t[4], flow_t, seed;
#define NFLOW (P_RATCHET - P_HAND + 1)
    float at[NFLOW], v[NFLOW];              /* the gestures, hands and ostinato have weight: where each is, how fast it goes */
    uint8_t before[P_N], grown, over[NFLOW]; /* over: this turn may go past safe */
} ui;

static void preset_name(uint32_t i, char *d);
static void preset_load(uint32_t i)
{
    uint32_t k;
    i %= NFACTORY + NUSER;
    ui.dirty = 0;
    set.preset = (uint8_t)i;
    if (i >= NFACTORY && bank.u[i - NFACTORY].used) {
        for (k = 0; k < P_N; k++) {
            uint8_t v = bank.u[i - NFACTORY].p[k];
            eng_p[k] = v > PD[k].max ? PD[k].max : v;
        }
        eng_snap();
        return;
    }
    for (k = 0; k < P_N; k++)
        if (k != P_TEMPO)                    /* the tempo stays: a sound changed in a running sequence */
            eng_p[k] = PD[k].def;
    if (i < NFACTORY) {
        eng_body_model(FACTORY[i].body);
        for (k = 0; k + 1u < sizeof FACTORY[i].set && FACTORY[i].set[k] != 255u; k += 2u)
            if (FACTORY[i].set[k] < P_N)
                eng_p[FACTORY[i].set[k]] = FACTORY[i].set[k + 1u];
    } else
        eng_body_model(1);
    eng_snap();
}

static void first_phrase(seq_t *q)           /* something to turn CELL and DRIFT on before you have played one: in-sen, eight steps */
{
    static const uint8_t N[8] = {57, 64, 65, 64, 59, 60, 64, 52}, V[8] = {112, 74, 92, 70, 106, 78, 96, 66};
    uint32_t i;
    memset(q, 0, sizeof *q);
    q->len = 8;
    q->gate = 80;
    q->rate = 1;
    q->lock = 1;
    for (i = 0; i < 8u; i++) {
        q->step[i].note[0] = N[i];
        q->step[i].vel = V[i];
    }
}
static float key_curve(uint32_t v) { return fm_exp2f(((float)v - 64.0f) * (1.5f / 64.0f)); }     /* 64: as it comes; less: light keys count for more */
static void keys_apply(void)
{
    eng_ext.curve = key_curve(set.xcurve);
    eng_ext.range = (float)set.xrange;
    eng_ext.lean = set.xlean;
}
static void keys_default(void)
{
    set.pads = 64;
    set.xcurve = 56;
    set.xrange = 26;
    set.xlean = XL_TOUCH;
    set.tempo = PD[P_TEMPO].def;
}
void app_init(void)
{
    uint32_t i;
    eng_init();
    int n = plat_store_load(OBJ_SETTINGS, &set, sizeof set);
    if (n == (int)sizeof(settings3_t) && set.magic == SET_MAGIC3) {
        for (i = 0; i < NSTEP; i++)
            set.seq.step[i].vel &= 0x7Fu;
        set.magic = SET_MAGIC;
        keys_default();
        n = (int)sizeof set;
    }
    if (n == (int)sizeof(settings2_t) && (set.magic == SET_MAGIC1 || set.magic == SET_MAGIC2)) {
        static settings2_t o;
        uint32_t was = set.magic == SET_MAGIC1 ? 16u : 24u;      /* factory sounds then; yours come after them */
        memcpy(&o, &set, sizeof o);
        memset(&set, 0, sizeof set);
        set.magic = SET_MAGIC;
        keys_default();
        set.octave = o.octave;
        set.preset = (uint8_t)(o.preset >= was ? o.preset - was + NFACTORY : 0u);
        memcpy(set.seq.step, o.step, sizeof o.step);
        for (i = 0; i < NSTEP; i++)
            set.seq.step[i].vel &= 0x7Fu;
        set.seq.len = o.len;
        set.seq.gate = o.gate;
        set.seq.rate = 3;
        set.seq.lock = 1;
        for (i = 0; i < NSTEP && !set.seq.step[i].note[0]; i++) {}
        if (i == NSTEP)
            first_phrase(&set.seq);          /* nothing was in it */
        n = (int)sizeof set;
    }
    if (n != (int)sizeof set || set.magic != SET_MAGIC || set.octave < -2
        || set.octave > 2 || set.preset >= NFACTORY + NUSER || set.seq.len < 1u || set.seq.len > NSTEP) {
        memset(&set, 0, sizeof set);
        set.magic = SET_MAGIC;
        keys_default();
        first_phrase(&set.seq);
    }
    n = plat_store_load(OBJ_BANK, &bank, sizeof bank);
    {                                        /* sounds saved by an earlier version: fewer parameters each */
        uint32_t was = bank.magic == BANK_MAGIC1 ? P_HAND : bank.magic == BANK_MAGIC2 ? P_FAN : bank.magic == BANK_MAGIC3 ? P_NSTR : 0u, k;
        if (was && n == (int)(4u + NUSER * (was + 1u))) {
            uint8_t *b = (uint8_t *)bank.u;
            for (i = NUSER; i-- > 0u;) {     /* spread out from the last, what is new at rest */
                for (k = was + 1u; k-- > 0u;)
                    b[i * sizeof(patch_t) + k] = b[i * (was + 1u) + k];
                for (k = was; k < P_N; k++)
                    bank.u[i].p[k] = PD[k].def;
                if (was <= P_FAN && bank.u[i].p[P_AMODE]) {  /* it had the old arpeggiator on: open strokes, up or down */
                    bank.u[i].p[P_FAN] = bank.u[i].p[P_AMODE] == 2u ? 0 : 127;
                    bank.u[i].p[P_AMODE] = 1;
                }
            }
            bank.magic = BANK_MAGIC;
            n = (int)sizeof bank;
        }
    }
    if (n != (int)sizeof bank || bank.magic != BANK_MAGIC) {
        memset(&bank, 0, sizeof bank);
        bank.magic = BANK_MAGIC;
    }
    set.pads = set.pads > 127u ? 64u : set.pads;
    set.xcurve = set.xcurve > 127u ? 56u : set.xcurve;
    set.xrange = set.xrange > 48u ? 26u : set.xrange;
    set.xlean %= XL_N;
    keys_apply();
    eng_seq = set.seq;
    eng_p[P_TEMPO] = set.tempo > PD[P_TEMPO].max ? PD[P_TEMPO].def : set.tempo;
    preset_load(set.preset);
}

/* --------------------------------------------------------------- audio --- */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port))
        eng_midi((pkt >> 8) & 0xFFu, (pkt >> 16) & 0x7Fu, (pkt >> 24) & 0x7Fu);
    eng_render(lr, n, master_q12);
}
void app_panic(void) { eng_panic(); }
void app_overload(void) { eng_shed(); }

/* ---------------------------------------------------------------- text --- */
static char *put(char *d, const char *s)
{
    while (*s)
        *d++ = *s++;
    *d = 0;
    return d;
}
static char *put_int(char *d, int32_t v)
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    if (v < 0)
        *d++ = '-';
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    while (n)
        *d++ = t[--n];
    *d = 0;
    return d;
}
static char *put_1(char *d, float v)         /* one decimal under 10 */
{
    int32_t t = (int32_t)(v * 10.0f + 0.5f);
    d = put_int(d, t / 10);
    if (t < 100) {
        *d++ = '.';
        d = put_int(d, t % 10);
    }
    return d;
}
static void put_time(char *d, float s) { if (s < 0.9995f) put(put_int(d, (int32_t)(s * 1000.0f + 0.5f)), "ms"); else put(put_1(d, s), "s"); }
static void put_hz(char *d, float f) { if (f < 1000.0f) put_int(d, (int32_t)(f + 0.5f)); else put(put_1(d, f / 1000.0f), "k"); }
static void put_signed(char *d, int32_t v)
{
    if (v > 0)
        *d++ = '+';
    put_int(d, v);
}

static void value_text(uint32_t p, uint32_t v, char *d)
{
    float f = (float)v;
    int32_t pct = (int32_t)(f * 100.0f / 127.0f + 0.5f);
    *d = 0;
    switch (PD[p].fmt) {
    case F_PCT: put(put_int(d, pct), "%"); break;
    case F_BIP: put_signed(d, ((int32_t)v - 64) * 100 / 63); break;
    case F_BLEND: if (v == 0) put(d, "CLICK"); else if (v == 127) put(d, "NOISE"); else put(put_int(d, pct), "% N"); break;
    case F_CUT: put_hz(d, map_cut(f)); break;
    case F_LOCUT: put_hz(d, map_locut(f)); break;
    case F_POS: put(put_int(d, (int32_t)(map_pos(f) * 100.0f + 0.5f)), "%"); break;
    case F_DECAY: put_time(d, map_decay(f)); break;
    case F_PHASE: put(d, v ? "-" : "+"); break;
    case F_RATIO: put(d, N_RATIO[v % NRATIO]); break;
    case F_TIME: if (p == P_GLIDE && !v) put(d, "OFF"); else put_time(d, map_time(f)); break;
    case F_LFO: put(put_1(d, map_lfo(f)), "Hz"); break;
    case F_SHAPE: put(d, N_SHAPE[v % LFO_N]); break;
    case F_SRC: put(d, N_SRC[v % SRC_N]); break;
    case F_DST: put(d, N_DST[v % DST_N]); break;
    case F_BODY: put(d, N_BODY[v % NBODY]); break;
    case F_SIZE: put(put_int(d, (int32_t)(100.0f / map_size(f) + 0.5f)), "%"); break;
    case F_RESF: put_hz(d, map_resf(f)); break;
    case F_DTIME: put_time(d, map_dtime(f)); break;
    case F_SYNC: put(d, v ? N_DIV[(v - 1u) % NDIV] : "FREE"); break;
    case F_NSTR: if (v >= FREE_STR) put(d, "FREE"); else put_int(d, (int32_t)v + 1); break;
    case F_ONOFF: put(d, v ? "ON" : "OFF"); break;
    case F_FAN: put(d, v < 24 ? "WHIP DN" : v < 61 ? "ROLL DN" : v < 68 ? "BLOCK" : v < 105 ? "ROLL UP" : "WHIP UP"); break;
    case F_ANCHOR: put(d, v < 32 ? "PEDAL" : v < 61 ? "LOW" : v < 68 ? "FREE" : v < 97 ? "HIGH" : "DRONE"); break;
    case F_WEAVE: put(d, v < 5 ? "ONE" : v < 43 ? "HOCKET" : v < 71 ? "3:2" : v < 99 ? "4:3" : "5:4"); break;
    case F_RING: put(d, v < 30 ? "CHOKED" : v < 61 ? "DAMPED" : v < 68 ? "OPEN" : v < 98 ? "RINGING" : "WASH"); break;
    case F_CELL: {
        uint32_t len, slip;
        eng_cell_of(v, NSTEP, &len, &slip);
        d = len > 7u ? put(d, "WHOLE") : put_int(d, (int32_t)len);
        if (slip)
            put_int(put(d, " +"), (int32_t)slip);
        break;
    }
    case F_DRIFT: put(d, v < 3 ? "FIXED" : v < 44 ? "STRAY" : v < 88 ? "ROAM" : "WILD"); break;
    case F_PULL: put(d, v < 3 ? "LOOSE" : v < 44 ? "TUG" : v < 88 ? "HOME" : "ROOTED"); break;
    case F_RATCHET: put(d, v < 7 ? "SINGLE" : v < 44 ? "FLAM" : v < 88 ? "ROLL" : "TREMOLO"); break;
    case F_DIV: put(d, N_DIV[v % NDIV]); break;
    case F_OCT: put_int(d, (int32_t)v + 1); break;
    case F_BPM: put_int(d, (int32_t)v + 40); break;
    case F_TRANS: put_signed(d, (int32_t)v - 36); break;
    case F_TUNE: put(d, ""); put_signed(d, (int32_t)v - 50); break;
    case F_DET: put_signed(d, ((int32_t)v - 64) * 50 / 64); break;       /* cents */
    case F_MIX:
        if (v >= 62u && v < 66u)
            put(d, "BOTH");
        else
            put(put_int(put(d, v < 62u ? "1 " : "2 "), v < 62u ? 100 - (int32_t)v * 100 / 64 : ((int32_t)v - 64) * 100 / 63), "%");
        break;
    case F_HAND: put(d, v < 10 ? "PLUCK" : v < 56 ? "BRUSH" : v < 100 ? "BOW" : "BREATH"); break;
    case F_MATTER: put(d, v < 26 ? "MOSS" : v < 52 ? "WOOD" : v < 78 ? "SILK" : v < 104 ? "GLASS" : "ICE"); break;
    case F_WIND: put(d, v < 6 ? "STILL" : v < 44 ? "BREEZE" : v < 88 ? "GUSTY" : "STORM"); break;
    case F_FRAY: put(d, v < 6 ? "WHOLE" : v < 44 ? "WORN" : v < 88 ? "TORN" : "DUST"); break;
    default: put_int(d, (int32_t)v); break;
    }
}

static void preset_name(uint32_t i, char *d)
{
    if (i < NFACTORY)
        put(d, FACTORY[i].name);
    else {
        d = put_int(put(d, "MINE "), (int32_t)(i - NFACTORY) + 1);
        if (!bank.u[i - NFACTORY].used)
            put(d, " (EMPTY)");
    }
}

void app_say(const char *a, const char *b)
{
    char t[50];
    uint32_t i;
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1200u;
    if (ann_on()) {
        put(put(put(t, ui.msg[0]), " "), ui.msg[1]);
        ann_say(t, 0, ANN_NOW);
    }
}

/* ------------------------------------------------------- the four knobs --- */
static int32_t knob_get(uint32_t k, int32_t *max, const char **label, char *txt)   /* -1: nothing on this knob */
{
    int32_t v;
    switch (k) {
    case V_NONE: *label = ""; *txt = 0; *max = 1; return -1;
    case V_DEC12: k = P_DEC1; *label = "DECAY"; break;
    case V_DMP12: k = P_DMP1; *label = "DAMP"; break;
    case V_SLOT: *label = "SLOT"; *max = 3; put_int(txt, ui.slot + 1); return ui.slot;
    case V_SRC: k = P_MSRC0 + ui.slot; *label = PD[k].label; break;
    case V_AMT: k = P_MAMT0 + ui.slot; *label = PD[k].label; break;
    case V_DST: k = P_MDST0 + ui.slot; *label = PD[k].label; break;
    case V_RES: *label = "BLOSSOM"; *max = NRES - 1; put_int(txt, ui.res + 1); return ui.res;
    case V_RF: k = P_RF0 + ui.res; *label = PD[k].label; break;
    case V_RG: k = P_RG0 + ui.res; *label = PD[k].label; break;
    case V_STEP: *label = "BEAD"; *max = eng_seq.len > 1u ? eng_seq.len - 1 : 1; put_int(txt, ui.step + 1); return ui.step;
    case V_LOCK: *label = "LOCK"; *max = 1; v = eng_seq.lock >> ui.step & 1; put(txt, v ? "LOCKED" : "FREE"); return v;
    case V_SRATE: *label = "STEP IS"; *max = NDIV - 1; put(txt, N_DIV[eng_seq.rate % NDIV]); return eng_seq.rate % NDIV;
    case V_PADS: case V_XCURVE:
        *label = k == V_PADS ? "PADS" : "MIDI KEYS";
        *max = 127;
        v = k == V_PADS ? set.pads : set.xcurve;
        if (v == 64)
            put(txt, "EVEN");
        else
            put_int(put(txt, v < 64 ? "LIGHT " : "FIRM "), v < 64 ? (64 - v) * 9 / 64 + 1 : (v - 64) * 9 / 63 + 1);
        return v;
    case V_XRANGE: *label = "RANGE"; *max = 48; put(put_int(txt, set.xrange), "dB"); return set.xrange;
    case V_XLEAN: *label = "LEAN BY"; *max = XL_N - 1; put(txt, N_LEAN[set.xlean % XL_N]); return set.xlean;
    case V_RL: k = P_RL0 + ui.res; *label = PD[k].label; break;
    case V_RLALL: k = P_RL0; *label = "BLOSSOMS"; break;
    default: *label = PD[k].label; break;
    }
    v = eng_p[k];
    *max = PD[k].max;
    value_text(k, (uint32_t)v, txt);
    return v;
}

/* 127 is a fence. A turn stops at it; wait a moment, turn on, and you are over it, by ones */
static int32_t fence(uint32_t p, int32_t v, int32_t e, uint32_t gap)
{
    int32_t was = eng_p[p];
    if (PD[p].max != PMAX || e <= 0 || v <= 127)
        return v;
    if (was < 127 || (was == 127 && gap < 300u))
        return 127;
    return was + 1;
}
static void p_set(uint32_t p, int32_t v)
{
    eng_p[p] = (uint8_t)clamp(v, 0, PD[p].max);
    ui.dirty = 1;
}

/* The gesture knobs glide: a detent gives a push, a flick a throw, friction brings it to rest, the ends give a little.
 * Turning back catches it. */
static int is_gesture(uint32_t k) { return k >= P_HAND && k <= P_RATCHET; }
static int has_middle(uint32_t k) { return PD[k].def == 64u || k == P_FAN; }
static void flow_push(uint32_t slot, int32_t e, uint32_t gap)          /* slot: P_HAND is 0 */
{
    float d = (float)e;
    if (gap > 300u || e < 0)
        ui.over[slot] = PD[P_HAND + slot].max == PMAX && ui.at[slot] > 126.0f && e > 0;
    if (ui.over[slot]) {                     /* over the fence: slowly */
        ui.v[slot] = 0.0f;
        ui.at[slot] = fm_minf((float)PMAX, ui.at[slot] + 1.0f);
        eng_p[P_HAND + slot] = (uint8_t)(ui.at[slot] + 0.5f);
        ui.dirty = 1;
        return;
    }
    if (ui.v[slot] * d < 0.0f)
        ui.v[slot] = 0.0f;
    ui.v[slot] += d * (11.0f + 0.10f * fm_fabsf(ui.v[slot]));
    ui.v[slot] = fm_clampf(ui.v[slot], -420.0f, 420.0f);
    ui.dirty = 1;
}
static void flow(uint32_t now)
{
    float dt = fm_minf((float)(now - ui.flow_t) * 0.001f, 0.05f);
    uint32_t i;
    if (now == ui.flow_t)
        return;
    ui.flow_t = now;
    for (i = 0; i < NFLOW; i++) {
        uint32_t p = P_HAND + i;
        float was;
        if ((uint8_t)(ui.at[i] + 0.5f) != eng_p[p]) {    /* moved by a sound or by MIDI: from there */
            ui.at[i] = (float)eng_p[p];
            ui.v[i] = 0.0f;
        }
        if (fm_fabsf(ui.v[i]) < 0.5f)
            continue;
        was = ui.at[i] - 64.0f;
        ui.at[i] += ui.v[i] * dt;
        if (has_middle(p) && fm_fabsf(ui.v[i]) < 70.0f && fm_fabsf(was) > 0.4f && was * (ui.at[i] - 64.0f) <= 0.0f) {
            ui.at[i] = 64.0f;                /* a dip in the middle: what rolls slowly comes to rest there */
            ui.v[i] = 0.0f;
        }
        ui.v[i] -= ui.v[i] * fm_minf(1.0f, dt * 3.6f);
        if (ui.at[i] < 0.0f || (ui.at[i] > 127.0f && ui.v[i] > 0.0f)) {
            ui.at[i] = fm_clampf(ui.at[i], 0.0f, 127.0f);
            ui.v[i] *= -0.22f;
        }
        eng_p[p] = (uint8_t)(ui.at[i] + 0.5f);
    }
}

/* HOME on the play page grows a variation: what makes the character of the sound strays a little, its pitch and level
 * do not. SEL held with HOME: back to the one before. */
static void grow(int back)
{
    static const uint8_t G[] = {P_BLEND, P_NRATE, P_HICUT, P_HRESO, P_LOCUT, P_POS, P_DEC1, P_DMP1, P_SHARP, P_DEC2, P_DMP2, P_PKPOS, P_PKLVL,
                                P_MIX, P_TD, P_SR, P_BSIZE, P_BRES, P_BMIX, P_CMIX, P_RMIX, P_HAND, P_MATTER, P_WIND, P_FRAY};
    uint32_t i, r;
    if (back) {
        if (!ui.grown) {
            app_say("NOTHING", "TO UNDO");
            return;
        }
        memcpy(eng_p, ui.before, P_N);
        ui.grown = 0;
        app_say("GROWN BACK", "");
        return;
    }
    memcpy(ui.before, eng_p, P_N);
    r = plat_ms() * 2654435761u ^ ui.seed;
    for (i = 0; i < sizeof G; i++) {
        int32_t a, b;
        r = r * 1664525u + 1013904223u;
        a = (int32_t)(r >> 27);
        b = (int32_t)(r >> 22 & 31u);
        a = eng_p[G[i]] + (a + b - 31) * 2 / 3;
        eng_p[G[i]] = (uint8_t)clamp(a, 0, PD[G[i]].max > 127u ? (eng_p[G[i]] > 127u ? eng_p[G[i]] : 127) : PD[G[i]].max);     /* mostly near, now and then far */
    }
    ui.seed = r;
    ui.grown = ui.dirty = 1;
    app_say("NEW", "GROWTH");
}

static void knob_turn(uint32_t slot, int32_t e)
{
    uint32_t now = plat_ms(), gap = now - ui.turn_t[slot];
    uint32_t k = PAGE[ui.page].k[slot];
    const char *label;
    char txt[24];
    int32_t max, o;
    int32_t fine = plat_buttons() >> B_SEL & 1u;    /* SEL held: single steps */
    ui.turn_t[slot] = now;
    ui.focus = (uint8_t)slot;
    ui.focus_t = now | 1u;
    ui.turned = 1;
    if (is_gesture(k) && !fine) {
        flow_push(k - P_HAND, e, gap);
        return;
    }
    if (k < P_N && PD[k].max > 40u) {        /* slowly by ones, quickly by more: near and far with the same hand */
        if (gap > 180u)
            fine = 1;
        else if (gap < 35u || e > 2 || e < -2)
            e *= 2;
    }
    switch (k) {
    case V_NONE: return;
    case V_DEC12: case V_DMP12:
        o = k == V_DEC12 ? P_DEC1 : P_DMP1;
        max = k == V_DEC12 ? P_DEC2 : P_DMP2;
        p_set((uint32_t)o, fence((uint32_t)o, eng_p[o] + e * (fine ? 1 : PD[o].step), e, gap));
        p_set((uint32_t)max, fence((uint32_t)max, eng_p[max] + e * (fine ? 1 : PD[max].step), e, gap));
        break;
    case V_SLOT: ui.slot = (uint8_t)clamp(ui.slot + e, 0, 3); break;
    case V_RES: ui.res = (uint8_t)clamp(ui.res + e, 0, NRES - 1); break;
    case V_STEP: ui.step = (uint8_t)clamp(ui.step + e, 0, (int32_t)eng_seq.len - 1); break;
    case V_LOCK: eng_seq.lock = (uint16_t)(e > 0 ? eng_seq.lock | 1u << ui.step : eng_seq.lock & ~(1u << ui.step)); break;
    case V_SRATE: eng_seq.rate = (uint8_t)clamp(eng_seq.rate % NDIV + e, 0, NDIV - 1); break;
    case V_PADS: set.pads = (uint8_t)clamp(set.pads + e * (fine ? 1 : 4), 0, 127); ui.edited = 1; break;
    case V_XCURVE: set.xcurve = (uint8_t)clamp(set.xcurve + e * (fine ? 1 : 4), 0, 127); keys_apply(); ui.edited = 1; break;
    case V_XRANGE: set.xrange = (uint8_t)clamp(set.xrange + e, 0, 48); keys_apply(); ui.edited = 1; break;
    case V_XLEAN: set.xlean = (uint8_t)clamp(set.xlean + e, 0, XL_N - 1); keys_apply(); ui.edited = 1; break;
    case V_RLALL:
        for (o = P_RL7; o >= P_RL0; o--)     /* all eight, each from where it is */
            p_set((uint32_t)o, eng_p[o] + e * (fine ? 1 : PD[o].step));
        break;
    default:
        if (k == V_SRC) k = P_MSRC0 + ui.slot;
        else if (k == V_AMT) k = P_MAMT0 + ui.slot;
        else if (k == V_DST) k = P_MDST0 + ui.slot;
        else if (k == V_RF) k = P_RF0 + ui.res;
        else if (k == V_RG) k = P_RG0 + ui.res;
        else if (k == V_RL) k = P_RL0 + ui.res;
        if (k == P_BMODEL) {
            eng_body_model((uint32_t)clamp(eng_p[k] + e, 0, NBODY - 1));
            ui.dirty = 1;
        } else
            p_set(k, fence(k, eng_p[k] + e * (fine ? 1 : PD[k].step), e, gap));
        break;
    }
    if (plat_buttons() >> B_SEL & 1u)
        ui.moved = 1;                       /* SEL was a modifier: its release turns no page */
    if (ann_on()) {
        char t[48];
        knob_get(PAGE[ui.page].k[slot], &max, &label, txt);
        put(put(put(t, label), " "), txt);
        ann_say(t, 0, ANN_NOW);
    }
}

/* --------------------------------------------------------------- input --- */
static void settings_save(void);
static void page_go(uint32_t p)
{
    if (ui.edited) {
        ui.edited = 0;
        settings_save();
    }
    ui.page = (uint8_t)(p % NPAGE);
    ui.focus_t = 0;
    if (ann_on())
        ann_say(PAGE[ui.page].name, 0, ANN_NOW);
}
static uint32_t page_of(uint32_t view)
{
    uint32_t i;
    for (i = 0; i < NPAGE && PAGE[i].view != view; i++) {}
    return i % NPAGE;
}
static void page_button(uint32_t b)          /* the button's first page, or its next */
{
    uint32_t i, at = ui.page;
    if (PAGE[at].btn == b)
        for (i = 1; i <= NPAGE; i++)
            if (PAGE[(at + i) % NPAGE].btn == b) {
                page_go(at + i);
                return;
            }
    for (i = 0; i < NPAGE; i++)
        if (PAGE[i].btn == b) {
            page_go(i);
            return;
        }
}

static void settings_save(void)
{
    set.seq = eng_seq;
    set.tempo = eng_p[P_TEMPO];
    (void)plat_store_save(OBJ_SETTINGS, &set, sizeof set);
}

static void save_button(void)
{
    char t[24];
    uint32_t i;
    if (!ui.saving) {                        /* first press: where to; PRESET turns through your 16 places */
        ui.saving = (uint8_t)(set.preset >= NFACTORY ? set.preset - NFACTORY + 1u : 1u);
        if (set.preset < NFACTORY)
            for (i = 0; i < NUSER; i++)
                if (!bank.u[i].used) {
                    ui.saving = (uint8_t)(i + 1u);
                    break;
                }
        return;
    }
    i = ui.saving - 1u;
    memcpy(bank.u[i].p, eng_p, P_N);
    bank.u[i].used = 1;
    set.preset = (uint8_t)(NFACTORY + i);
    ui.saving = 0;
    if (plat_store_save(OBJ_BANK, &bank, sizeof bank) == 0) {
        settings_save();
        ui.dirty = 0;
        preset_name(set.preset, t);
        app_say("SAVED", t);
    } else
        app_say("SAVE", "FAILED");
}

/* Recording. Every key counts, pads and outside keys alike, as the engine heard it and when. While nothing plays, each note
 * makes a step, however long the keys overlap; what is struck together is one chord. When you are done your own rhythm is
 * looked for in it (phrase_end). While the ostinato plays, a note falls into the step nearest to it. */
static struct { uint8_t n, cnt, rest, by_hand; uint32_t t[NSTEP]; } rec;
#define CTL_MS ((float)CTL * 1000.0f / ENG_FS)
static void rec_step(step_t *s, const eng_key_t *k)
{
    uint32_t i;
    for (i = 0; i < 3u && s->note[i] && s->note[i] != k->note; i++) {}
    s->note[i] = k->note;
    s->vel = (uint8_t)(k->vel | k->ext << 7);
}
static void rec_key(const eng_key_t *k)
{
    uint32_t at;
    if (!ui.armed)
        return;
    if (k->step >= 0) {
        rec_step(&eng_seq.step[k->step], k);
        eng_skip((uint32_t)k->step, k->note);           /* you have just played it: not twice */
        ui.step = (uint8_t)k->step;
        rec.n = 1;
        return;
    }
    if (eng_playing())
        return;
    if (ui.rec_new) {                        /* the first note after REC: a new phrase, as long as you play it */
        memset(eng_seq.step, 0, sizeof eng_seq.step);
        memset(&rec, 0, sizeof rec);
        eng_seq.lock = 1;
        ui.rec_new = 0;
    }
    if (rec.n && !rec.rest && rec.cnt < 4u && (float)(k->t - rec.t[rec.n - 1u]) * CTL_MS < 55.0f) {
        rec_step(&eng_seq.step[rec.n - 1u], k);         /* struck together: a chord */
        rec.cnt++;
        return;
    }
    at = rec.n + rec.rest;
    if (at >= NSTEP) {
        app_say("PHRASE", "IS FULL");
        return;
    }
    rec.by_hand |= rec.rest;
    rec.rest = 0;
    rec.cnt = 1;
    rec.t[at] = k->t;
    rec.n = (uint8_t)(at + 1u);
    rec_step(&eng_seq.step[at], k);
    eng_seq.len = rec.n;
    ui.step = (uint8_t)(at + 1u < NSTEP ? at + 1u : at);
}
/* The rhythm in it: the longest step that all of it fits on. A steady hand gets its own tempo, and rests where it waited;
 * who looks for the notes one by one gets them evenly, at the tempo that was set. 1: a rhythm was found */
static int rec_rhythm(uint32_t end)
{
    float t[NSTEP], u, least = 1e9f, err, a, b;
    uint32_t i, k, j, len, idx[NSTEP], n = rec.n;
    step_t s[NSTEP];
    int32_t bpm;
    static const uint8_t R[3] = {1, 3, 0};               /* a step is an eighth, a sixteenth, a quarter */
    if (n < 3u || rec.by_hand)
        return 0;
    for (i = 0; i < n; i++) {
        t[i] = (float)(rec.t[i] - rec.t[0]) * CTL_MS;
        if (i)
            least = fm_minf(least, t[i] - t[i - 1u]);
    }
    for (k = 1; k <= 4u; k++) {
        int ok = 1;
        u = least / (float)k;
        if (u < 62.0f)
            break;
        for (j = 0; j < 4u; j++) {
            for (a = b = 0.0f, i = 0; i < n; i++) {
                idx[i] = (uint32_t)(t[i] / u + 0.5f);
                a += (float)idx[i] * t[i];
                b += (float)(idx[i] * idx[i]);
            }
            u = b > 0.0f ? a / b : u;
        }
        for (err = 0.0f, i = 0; i < n; i++) {
            a = t[i] / u - (float)idx[i];
            err += a * a;
            ok &= !i || idx[i] > idx[i - 1u];
        }
        if (idx[n - 1u] >= NSTEP)
            break;
        if (ok && err < (k == 1u ? 0.030f : 0.012f) * (float)n)
            goto found;
    }
    return 0;
found:
    len = idx[n - 1u] + 1u;
    a = ((float)(end - rec.t[0]) * CTL_MS) / u;          /* you ended it here: the loop's own length, if it is near a round one */
    k = (uint32_t)(a + 0.5f);
    j = (k + 2u) / 4u * 4u;
    if (j >= len && j <= NSTEP && fm_fabsf(a - (float)j) < 1.3f)
        len = j;
    else if (k > len && k <= NSTEP && k < len + 3u)
        len = k;
    else if (len > n && (len + 3u) / 4u * 4u <= NSTEP)   /* with rests in it: to the end of its bar */
        len = (len + 3u) / 4u * 4u;
    memset(s, 0, sizeof s);
    for (i = 0; i < n; i++)
        s[idx[i]] = eng_seq.step[i];
    memcpy(eng_seq.step, s, sizeof s);
    eng_seq.len = (uint8_t)len;
    for (i = 0; i < 3u; i++) {
        bpm = (int32_t)(60000.0f / u * (float)DIV24[R[i]] / 24.0f + 0.5f);
        if (bpm >= 58 && bpm <= 176)
            break;
    }
    i = i < 3u ? i : 0u;
    eng_seq.rate = R[i];
    bpm = (int32_t)(60000.0f / u * (float)DIV24[R[i]] / 24.0f + 0.5f);
    eng_p[P_TEMPO] = (uint8_t)clamp(bpm - 40, 0, PD[P_TEMPO].max);
    return 1;
}
static void phrase_end(void)                 /* REC again, or PLAY: it is kept, and goes round at once */
{
    char t[24];
    uint32_t live = eng_playing() != 0, got = rec.n;
    ui.armed = 0;
    ui.step = 0;
    if (!got || ui.rec_new) {
        ui.rec_new = 0;
        app_say("NOTHING", "PLAYED");
        return;
    }
    if (live)
        app_say("PHRASE", "KEPT");
    else {
        if (rec_rhythm(eng_now())) {
            put_int(t, eng_p[P_TEMPO] + 40);
            app_say("YOUR TEMPO", t);
        } else
            app_say("PHRASE", "KEPT");
        eng_p[P_CELL] = eng_p[P_DRIFT] = eng_p[P_PULL] = eng_p[P_RATCHET] = 0;       /* first as you played it; then it is yours to bend */
        eng_play(1);
    }
    settings_save();
}

static void lights(uint32_t keys, uint32_t btn)
{
    uint32_t i, on = keys, mid = 0, dim = 0, b = btn | 1u << PAGE[ui.page].btn, ap;
    eng_view_t v;
    for (i = 0; i < NVOICE; i++) {           /* a key glows as long as its string rings, and fades with it */
        int32_t k;
        eng_view(i, &v);
        if (v.note < 0)
            continue;
        k = v.note - 53 - 12 * set.octave;
        if (k < 0 || k >= NKEYS)
            continue;
        if (v.lvl > 0.08f)
            on |= 1u << k;
        else if (v.lvl > 0.012f)
            mid |= 1u << k;
        else if (v.lvl > 0.0008f)
            dim |= 1u << k;
    }
    ap = eng_p[P_AMODE] != 0;
    if (ap)
        b |= 1u << B_ARP;
    if (ui.dirty || ui.saving)
        b |= 1u << B_SAVE;
    if (ui.armed)
        b |= 1u << B_REC;
    if (eng_playing())
        b |= LED_PLAY_GREEN;
    plat_lights(b, on, ((1u << NB) - 1u) & ~b, dim, 2);
    plat_lights_mid(0, mid & ~on);
}

static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k, now = plat_ms();
    int32_t e;
    char t[28];
    eng_key_t key;
    touch_poll();
    keys = touch_keys();
    for (k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k, v, o;
        if ((keys & bit) && !(ui.keys & bit)) {
            uint32_t n = (uint32_t)(53 + (int32_t)k + 12 * set.octave);
            v = touch_vel(k);
            if (!v)
                v = 100;
            ui.hit[0][0] = (uint8_t)v;
            ui.note[k] = (uint8_t)n;
            ui.prs[k] = 0;
            o = (uint32_t)clamp((int32_t)(127.0f * fm_powf((float)v / 127.0f, key_curve(set.pads)) + 0.5f), 1, 127);
            ui.hit[0][1] = (uint8_t)o;
            eng_note((int)n, (int)o);
            plat_midi_send(0x09u | 0x90u << 8 | n << 16 | v << 24, TO_USB);
        } else if (!(keys & bit) && (ui.keys & bit)) {
            eng_note(ui.note[k], 0);
            plat_midi_send(0x08u | 0x80u << 8 | (uint32_t)ui.note[k] << 16, TO_USB);
        } else if ((keys & bit) && touch_pressure(k) != ui.prs[k]) {
            ui.prs[k] = touch_pressure(k);
            eng_pressure(ui.note[k], ui.prs[k]);
            plat_midi_send(0x0Au | 0xA0u << 8 | (uint32_t)ui.note[k] << 16 | (uint32_t)ui.prs[k] << 24, TO_USB);
        }
    }
    while (eng_key_take(&key)) {             /* every key, as the engine heard it */
        if (key.ext) {
            ui.hit[1][0] = key.raw;
            ui.hit[1][1] = key.vel;
        }
        rec_key(&key);
    }
    for (k = 0; k < NB; k++) {
        uint32_t bit = 1u << k;
        if ((btn & bit) && !(ui.btn & bit)) {
            ui.back = ui.page;
            ui.held_t = now;
            ui.turned = 0;
            if (ui.saving && k != B_SAVE) {
                ui.saving = 0;               /* any other button: not saved after all */
                app_say("NOT SAVED", "");
                continue;
            }
            switch (k) {
            case B_OCTDN: case B_OCTUP:
                set.octave = (int8_t)clamp(set.octave + (k == B_OCTUP ? 1 : -1), -2, 2);
                put_signed(t, set.octave);
                app_say("OCTAVE", t);
                break;
            case B_SAVE: save_button(); break;
            case B_PLAY:                     /* on the hands' page it is theirs; everywhere else the ostinato's */
                if (ui.armed)
                    phrase_end();
                else if (PAGE[ui.page].btn == B_ARP) {
                    p_set(P_AMODE, !eng_p[P_AMODE]);
                    app_say("HANDS", eng_p[P_AMODE] ? "ON" : "OFF");
                } else {
                    eng_play(!eng_playing());
                    app_say("OSTINATO", eng_playing() ? "ON" : "OFF");
                }
                break;
            case B_REC: ui.rec_t = now | 1u; break;
            case B_HOME:
                if (ui.page == 0 || (btn >> B_SEL & 1u)) {
                    grow((int)(btn >> B_SEL & 1u));
                    ui.moved = 1;
                } else
                    page_button(k);
                break;
            case B_SEL: ui.moved = 0; break;            /* on release: SEL held is the fine turn */
            default: page_button(k); break;
            }
        } else if (!(btn & bit) && (ui.btn & bit)) {
            if (k == B_SEL && !ui.moved && !ui.saving)
                page_button(k);
            /* a button held while a knob was turned was only a look: back to where you were */
            if (k != B_SEL && PAGE[ui.page].btn == k && ui.turned && now - ui.held_t > 250u && ui.back != ui.page)
                page_go(ui.back);
            if (k == B_REC && ui.rec_t) {
                ui.rec_t = 0;
                if (ui.armed)
                    phrase_end();
                else {
                    memset(&rec, 0, sizeof rec);
                    ui.armed = 1;
                    ui.rec_new = !eng_playing();
                    page_go(page_of(G_SEQ));
                    app_say(ui.rec_new ? "PLAY YOUR" : "PLAY", ui.rec_new ? "PHRASE" : "ALONG");
                }
            }
        }
    }
    if (ui.rec_t && (int32_t)(now - ui.rec_t) > 1200) { /* REC held: an empty sequence. (rec_t may be 1 ms ahead: | 1u) */
        ui.rec_t = 0;
        eng_play(0);
        ui.armed = 0;
        memset(eng_seq.step, 0, sizeof eng_seq.step);
        ui.step = 0;
        app_say("PHRASE", "CLEARED");
    }
    for (k = 0; k < NE; k++) {
        if ((e = plat_enc((int)k)) == 0)
            continue;
        if (k == EN_SELECT) {
            if (ui.armed && PAGE[ui.page].view == G_SEQ) {  /* recording: SELECT moves on without a note, which is a rest */
                if (!ui.rec_new && !eng_playing()) {
                    rec.rest = (uint8_t)clamp(rec.rest + e, 0, (int32_t)NSTEP - rec.n);
                    rec.by_hand = 1;
                    ui.step = (uint8_t)clamp(rec.n + rec.rest, 0, NSTEP - 1);
                    eng_seq.len = (uint8_t)(rec.n + rec.rest);
                }
            } else
                page_go((uint32_t)((int32_t)ui.page + (int32_t)NPAGE * 8 + e));
        } else if (k == EN_ALGO) {
            eng_body_model((uint32_t)clamp(eng_p[P_BMODEL] + e, 0, NBODY - 1));
            ui.dirty = 1;
            app_say("BODY", N_BODY[eng_p[P_BMODEL]]);
        } else if (k == EN_PRESET) {
            if (ui.saving)
                ui.saving = (uint8_t)clamp(ui.saving + e, 1, (int32_t)NUSER);
            else {
                preset_load((uint32_t)clamp(set.preset + e, 0, (int32_t)(NFACTORY + NUSER) - 1));
                preset_name(set.preset, t);
                app_say("", t);
            }
        } else
            knob_turn(k - EN_K1, e);
    }
    flow(now);
    ui.keys = keys;
    ui.btn = btn;
    lights(keys, btn);
}
void app_input_only(void) { input(); }

#include "screen.inc"

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    eng_view_t v;
    int i;
    if (!strcmp(what, "oldstore") || !strcmp(what, "oldstore2") || !strcmp(what, "oldstore4")) {       /* leaves a memory as an earlier firmware did, before the gestures or before the hands */
        static uint8_t b[4u + NUSER * (P_NSTR + 1u)];
        static settings2_t o;
        uint32_t two = what[8] == '2', four = what[8] == '4', np = four ? P_NSTR : two ? P_FAN : P_HAND, m = four ? BANK_MAGIC3 : two ? BANK_MAGIC2 : BANK_MAGIC1;
        memset(&o, 0, sizeof o);
        o.len = 16;
        memset(b, 0, sizeof b);
        memcpy(b, &m, 4);
        for (i = 0; i <= (int)np; i++)       /* the third place: used, then a value for each parameter */
            b[4u + 2u * (np + 1u) + (uint32_t)i] = (uint8_t)(i ? (i * 5) % 60 : 1);
        if (two)
            b[4u + 2u * (np + 1u) + 1u + P_AMODE] = 2;                   /* its arpeggiator went down */
        if (four) {                          /* only the sounds had changed then */
            *got = plat_store_save(OBJ_BANK, b, 4u + NUSER * (np + 1u)) == 0;
            return 1;
        }
        o.magic = two ? SET_MAGIC2 : SET_MAGIC1;
        o.preset = two ? 26 : 18;
        *got = plat_store_save(OBJ_BANK, b, 4u + NUSER * (np + 1u)) == 0 && plat_store_save(OBJ_SETTINGS, &o, sizeof o) == 0;
        return 1;
    }
    if (!strcmp(what, "oldstore3")) {        /* the last one before Helm & Ito */
        static settings3_t o;
        o.magic = SET_MAGIC3;
        o.octave = 1;
        o.preset = 2;
        o.seq = eng_seq;
        o.seq.len = 7;
        *got = plat_store_save(OBJ_SETTINGS, &o, sizeof o) == 0;
        return 1;
    }
    if (!strncmp(what, "visit", 5)) {        /* visit0 the cats, visit1 the two of you, and so on: come, and is it here? */
        uint32_t k = (uint32_t)atoi(what + 5);
        invite(k);
        *got = k == VI_CATS ? cat[0].st : k == VI_PAIR ? pair[0].st : vi.on && vi.kind == k;
        return 1;
    }
    if (!strcmp(what, "moon")) {             /* ten minutes go by at once */
        pl.clock += 600.0f;
        *got = 1;
        return 1;
    }
    if (!strncmp(what, "set", 3) && strchr(what, '_')) {     /* set61_100: parameter 61 to 100 */
        i = atoi(what + 3);
        eng_p[i] = (uint8_t)atoi(strchr(what, '_') + 1);
        if (is_gesture((uint32_t)i))
            ui.at[i - P_HAND] = (float)eng_p[i];
        *got = eng_p[i];
        return 1;
    }
    if (!strcmp(what, "rate")) { *got = eng_seq.rate; return 1; }
    if (!strcmp(what, "bpm")) { *got = eng_p[P_TEMPO] + 40; return 1; }
    if (!strcmp(what, "armed")) { *got = ui.armed; return 1; }
    if (!strcmp(what, "beads")) { for (*got = 0, i = 0; i < NSTEP; i++) *got |= (eng_seq.step[i].note[0] != 0) << i; return 1; }      /* which steps have a note, a bit each */
    if (!strcmp(what, "len")) { *got = eng_seq.len; return 1; }
    if (!strcmp(what, "hands")) { int a; *got = (int)(eng_pluck(WHO_LOW, &a) + eng_pluck(WHO_HIGH, &a)); return 1; }
    if (!strcmp(what, "ost")) { int a; *got = (int)eng_pluck(WHO_OST, &a); return 1; }
    if (!strcmp(what, "grown")) { *got = ui.grown; return 1; }
    if (!strcmp(what, "tears")) { uint32_t n; eng_glitch(&n); *got = (int)n; return 1; }
    if (!strcmp(what, "used3")) { *got = bank.u[2].used + 2 * (bank.u[1].used || bank.u[3].used); return 1; }
    if (what[0] == 'p' && what[1] >= '0' && what[1] <= '9')
        *got = eng_p[atoi(what + 1) % P_N];
    else if (!strcmp(what, "page"))
        *got = ui.page;
    else if (!strcmp(what, "preset"))
        *got = set.preset;
    else if (!strcmp(what, "octave"))
        *got = set.octave;
    else if (!strcmp(what, "dirty"))
        *got = ui.dirty;
    else if (!strcmp(what, "step"))
        *got = eng_step();
    else if (!strcmp(what, "bow")) {        /* how hard the hardest bowed string is held, percent */
        for (*got = 0, i = 0; i < NVOICE; i++) {
            eng_view((uint32_t)i, &v);
            if ((int)(v.bow * 100.0f) > *got)
                *got = (int)(v.bow * 100.0f);
        }
    } else if (!strcmp(what, "petals"))
        *got = petals_live();
    else if (!strcmp(what, "poly"))
        *got = eng_poly();
    else if (!strcmp(what, "seq0"))
        *got = eng_seq.step[0].note[0];
    else if (!strcmp(what, "voices")) {
        for (*got = 0, i = 0; i < NVOICE; i++) {
            eng_view((uint32_t)i, &v);
            *got += v.note >= 0;
        }
    } else if (!strcmp(what, "held")) {      /* strings with a key on them */
        for (*got = 0, i = 0; i < NVOICE; i++) {
            eng_view((uint32_t)i, &v);
            *got += v.note >= 0 && v.gate;
        }
    } else if (!strcmp(what, "exc")) {       /* the touch's level, thousandths: the loudest voice's */
        for (*got = 0, i = 0; i < NVOICE; i++) {
            eng_view((uint32_t)i, &v);
            if ((int)(v.exc * 1000.0f) > *got)
                *got = (int)(v.exc * 1000.0f);
        }
    } else
        return 0;
    return 1;
}
#endif
