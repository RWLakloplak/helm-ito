/* The engine on its own: pitch, decay time, levels, stability. Prints FAIL lines; exit 1 if any.
 * cc -O2 -ffp-contract=off -DPLAT_HOST -Idsp -I../fm1-base/include tests/eng_test.c dsp/eng.c -lm */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "eng.h"
static int fails;
static float buf[44100 * 12];
static void base(void)
{
    memset(eng_p, 0, sizeof eng_p);
    eng_p[P_BLEND] = 0; eng_p[P_HICUT] = 110; eng_p[P_TLEVEL] = 100; eng_p[P_NRATE] = 127;
    eng_p[P_DEC1] = eng_p[P_DEC2] = 90; eng_p[P_RATIO] = 3; eng_p[P_DETUNE] = 64; eng_p[P_SPREAD] = 64; eng_p[P_LEVEL] = 100;
    eng_p[P_TD] = 46; eng_p[P_SD] = eng_p[P_SS] = 127; eng_p[P_SR] = 60; eng_p[P_TRANS] = 36; eng_p[P_TUNE] = 50;
    eng_p[P_BSIZE] = 64; eng_p[P_POS] = 30; eng_p[P_PKPOS] = 60; eng_p[P_TEMPO] = 70; eng_p[P_RDEC] = 64; eng_p[P_RCOL] = 80;
    for (int i = 0; i < 4; i++) eng_p[P_MAMT0 + i] = 64;
    eng_p[P_MATTER] = 64;
    eng_p[P_FAN] = eng_p[P_ANCHOR] = eng_p[P_RING] = eng_p[P_LS1] = eng_p[P_LS2] = 64;
    for (int i = 0; i < 8; i++) eng_p[P_RL0 + i] = 64;
    eng_p[P_NSTR] = FREE_STR; eng_p[P_SLIDE] = 62;
    eng_play(0);
    eng_body_model(1);
    eng_snap();
}
static void run(float *o, int n)               /* mono, 1.0 = full scale */
{
    int32_t lr[512];
    for (int i = 0; i < n; i += 256) {
        eng_render(lr, 256, 4096);
        for (int k = 0; k < 256; k++) if (o && i + k < n) o[i + k] = (lr[2 * k] + lr[2 * k + 1]) / 16777216.0f;
    }
}
static double mag(const float *x, int n, double f)
{
    double a = 0, b = 0;
    for (int i = 0; i < n; i++) { double w = 0.5 - 0.5 * cos(2 * M_PI * i / n), p = 2 * M_PI * f * i / 44100; a += w * x[i] * cos(p); b += w * x[i] * sin(p); }
    return sqrt(a * a + b * b) / n * 4;
}
static double pitch_cents(const float *x, int n, double f)     /* peak within +-60 cents of f */
{
    double best = 0, bc = 0;
    for (double c = -60; c <= 60; c += 2) { double m = mag(x, n, f * pow(2, c / 1200)); if (m > best) best = m, bc = c; }
    for (double c = bc - 2; c <= bc + 2; c += 0.25) { double m = mag(x, n, f * pow(2, c / 1200)); if (m > best) best = m, bc = c; }
    return bc;
}
static float peak(const float *x, int n) { float p = 0; for (int i = 0; i < n; i++) { if (!isfinite(x[i])) return 99; if (fabsf(x[i]) > p) p = fabsf(x[i]); } return p; }
static void check(int ok, const char *what) { if (!ok) { fails++; printf("FAIL %s\n", what); } }
int main(int argc, char **argv)
{
    static const int N[] = {29, 41, 53, 60, 72, 84, 91};
    int part = argc > 1 ? atoi(argv[1]) : 0;
    eng_init();
    if (part == 0 || part == 1)
        for (int m = 0; m < 4; m++)               /* damp low / high, phase + / - */
            for (unsigned i = 0; i < sizeof N / sizeof N[0]; i++) {
                double f = 440 * pow(2, (N[i] - 69) / 12.0), c;
                char w[80];
                base(); eng_p[P_MIX] = 0; eng_p[P_DMP1] = m & 1 ? 70 : 5; eng_p[P_PHS1] = m >> 1;
                eng_panic(); run(0, 512);
                eng_note(N[i], 100); run(buf, 4096); run(buf, 40000);
                c = pitch_cents(buf, 40000, f);
                printf("note %d damp %d phase %c: %+.2f cents, peak %.4f\n", N[i], eng_p[P_DMP1], m >> 1 ? '-' : '+', c, peak(buf, 40000));
                sprintf(w, "pitch of note %d (mode %d) %+.2f cents", N[i], m, c); check(fabs(c) < 3, w);
                eng_note(N[i], 0); run(0, 4096);
            }
    if (part == 0 || part == 2)
        for (int d = 40; d <= 100; d += 20) {     /* DECAY is the time to -60 dB */
            double f = 440 * pow(2, (57 - 69) / 12.0), a, b, t, want;
            char w[80];
            base(); eng_p[P_MIX] = 0; eng_p[P_DEC1] = (uint8_t)d;
            want = map_decay(d);
            int gap = (int)(want * 0.3 * 44100), len = 8192 < gap ? 8192 : gap / 2 + 1024;
            eng_panic(); run(0, 512); eng_note(57, 100); run(0, 2048);
            run(buf, gap + len);
            a = mag(buf, len, f); b = mag(buf + gap, len, f);
            t = 60.0 / (20 * log10(a / b)) * gap / 44100.0;
            printf("decay %d: wanted %.3f s, got %.3f s\n", d, want, t);
            sprintf(w, "decay %d: %.3f s for %.3f s", d, t, want); check(fabs(t / want - 1) < 0.08, w);
            eng_note(57, 0);
        }
    if (part == 0 || part == 3) {                 /* anything the panel can set: 250 random sounds, chords, never NaN, never stuck */
        srand(argc > 2 ? atoi(argv[2]) : 5);
        extern const char *RSEED; float worst = 0; int quiet = 0;
        for (int k = 0; k < (argc > 3 ? atoi(argv[3]) : 250); k++) {
            base();
            for (int i = 0; i < P_N; i++) if (i != P_TRANS && i != P_TUNE && i != P_TEMPO && i != P_RATIO && i != P_BMODEL && i != P_AMODE && !(i >= P_MSRC0 && i <= P_MDST3) && i != P_PHS1 && i != P_PHS2 && i != P_LSHAPE && i != P_ARATE && i != P_AOCT && i != P_DSYNC) eng_p[i] = rand() % 128;
            for (int i = 0; i < 4; i++) { eng_p[P_MSRC0 + i] = rand() % SRC_N; eng_p[P_MAMT0 + i] = rand() % 128; eng_p[P_MDST0 + i] = rand() % DST_N; }
            eng_p[P_PHS1] = rand() & 1; eng_p[P_PHS2] = rand() & 1; eng_p[P_RATIO] = rand() % NRATIO; eng_p[P_TRANS] = rand() % 73;
            eng_p[P_AMODE] = rand() % 4 == 0; eng_p[P_ALATCH] = rand() % 2; if (rand() % 4 == 0) { eng_seq.len = 1 + rand() % 16; eng_seq.rate = rand() % 6; eng_seq.gate = rand() % 128; for (int i = 0; i < 16; i++) { eng_seq.step[i].vel = 1 + rand() % 127; for (int q = 0; q < 4; q++) eng_seq.step[i].note[q] = rand() % 3 ? 0 : 30 + rand() % 60; } eng_play(1); } eng_p[P_DSYNC] = rand() % 7; eng_p[P_LSHAPE] = rand() % 5;
            for (int i = 0; i < 6; i++) { eng_note(29 + rand() % 76, 1 + rand() % 127); }
            run(buf, 22050);
            float p = peak(buf, 22050); if (p > worst) worst = p; quiet += p < 0.003f;
            check(p < 1.0f, "a random sound within full scale");
            eng_midi(0xB0, 123, 0);
            if (k % 10 == 9) { eng_panic(); run(buf, 1024); }
        }
        check(eng_heals() == 0, "every random sound stays a number");
        {
            extern void eng_poison(void);
            base(); eng_panic(); run(0, 512); eng_note(60, 100); run(0, 4096); eng_poison(); run(buf, 4096); eng_note(62, 100); run(buf, 8192);
            check(eng_heals() == 1 && peak(buf, 8192) > 0.02f && peak(buf, 8192) < 1.0f, "a poisoned engine heals and plays on");
        }
        printf("250 random sounds: loudest %.3f, %d under -50 dB\n", worst, quiet);
        eng_panic(); run(buf, 1024); run(buf, 4096); check(peak(buf, 4096) < 1e-3f, "silence after panic");
        base(); eng_note(60, 100); run(buf, 8192); check(peak(buf, 8192) > 0.02f, "a sound after 250 random ones");
        for (int i = 0; i < 9; i++) eng_shed();   /* a chip that falls behind loses voices, never below 4, and has them back after a rest */
        run(buf, 4096); check(eng_poly() == 4, "four voices left after overloads");
        eng_panic(); for (int i = 0; i < 8; i++) run(buf, 22050);
        check(eng_poly() == NVOICE, "every voice back after a rest");
    }
    if (part == 0 || part == 4) {                 /* the bow: in tune, sounding, let go of; the gestures turned while it plays: no clicks */
        static const int B[] = {41, 50, 60, 69, 79};
        for (int h = 72; h <= 127; h += 18)
            for (int i = 0; i < 5; i++) {
                double f = 440 * pow(2, (B[i] - 69) / 12.0), c, s = 0; char w[80];
                base(); eng_p[P_MIX] = 0; eng_p[P_DMP1] = 40; eng_p[P_HAND] = (uint8_t)h;
                eng_panic(); run(0, 512); eng_note(B[i], 100); run(0, 26000); run(buf, 32768);
                c = pitch_cents(buf, 32768, f); for (int k = 0; k < 32768; k++) s += buf[k] * buf[k];
                printf("bow %d note %d: %+.1f cents, %.1f dB\n", h, B[i], c, 10 * log10(s / 32768));
                sprintf(w, "bow %d note %d: %+.1f cents %.1f dB", h, B[i], c, 10 * log10(s / 32768)); check(fabs(c) < 15 && s / 32768 > 1e-4, w);
                eng_note(B[i], 0); for (int k = 0; k < 10; k++) run(buf, 44100);
                check(peak(buf, 44100) < 1e-3f, "silence after the bow is lifted");
            }
        for (int g = 0; g < 3; g++) {              /* HAND, MATTER, WIND each run up and down in a second */
            float still = 0, move = 0;
            base(); eng_p[P_MIX] = 40; eng_p[P_HAND] = 90; eng_panic(); run(0, 512); eng_note(57, 100); run(0, 40000); run(buf, 44100);
            for (int k = 1; k < 44100; k++) still = fmaxf(still, fabsf(buf[k] - buf[k - 1]));
            for (int k = 0; k < 44100; k += 256) { int t = k * 254 / 44100; eng_p[P_HAND + g] = (uint8_t)(t < 127 ? t : 254 - t); run(buf + k, 256); }
            for (int k = 1; k < 44000; k++) move = fmaxf(move, fabsf(buf[k] - buf[k - 1]));
            printf("gesture %d swept: steepest step %.3f, held still %.3f\n", g, move, still); check(move < 3 * still + 0.05f, "no clicks while a gesture turns");
        }
    }
    if (part == 0 || part == 5) {                 /* the hands and the ostinato: what is plucked, when */
        int nt, seen[16], ns = 0, when[64], what[64], n; uint32_t was, c;
#define WATCH(who, frames) for (was = eng_pluck(who, &nt), n = 0, c = 0; c < (uint32_t)(frames); c += 256) { run(0, 256); uint32_t q = eng_pluck(who, &nt); if (q != was && n < 64) { when[n] = (int)c; what[n++] = nt; was = q; } }
        base(); eng_panic(); run(0, 512); eng_p[P_ARATE] = 1; eng_p[P_TEMPO] = 80; eng_p[P_AMODE] = 1; eng_p[P_FAN] = 127; run(0, 16384);
        eng_note(60, 100); eng_note(64, 100); eng_note(67, 100);         /* an eighth at 120: 11025 frames */
        WATCH(WHO_LOW, 44100) printf("fan up: "); for (int i = 0; i < n; i++) printf("%d@%d ", what[i], when[i]); puts("");
        check(n >= 4 && what[0] == 60 && what[1] == 64 && what[2] == 67 && what[3] == 60, "FAN out: low to high, then again");
        check(n >= 4 && when[1] - when[0] > when[2] - when[1] && abs(when[3] - when[0] - 33075) < 600, "FAN hurries to its end, and stays in time");
        eng_p[P_FAN] = 0; run(0, 60000); WATCH(WHO_LOW, 80000) for (int i = 0; i + 1 < n; i++) if (what[i] == 67) check(what[i + 1] == 64, "FAN the other way: high to low");
        eng_p[P_FAN] = 127; eng_p[P_ANCHOR] = 0; run(0, 60000); WATCH(WHO_DRONE, 90000) printf("anchor low: %d plucks of %d\n", n, n ? what[0] : 0); check(n >= 6 && what[0] == 48, "ANCHOR low: the octave under the lowest");
        eng_p[P_ANCHOR] = 127; run(0, 60000); WATCH(WHO_DRONE, 90000) check(n >= 6 && what[0] == 79, "ANCHOR high: a fifth over them all");
        eng_p[P_ANCHOR] = 64; eng_p[P_FAN] = 64; eng_p[P_WEAVE] = 60; run(0, 60000);
        { int a; uint32_t l0 = eng_pluck(WHO_LOW, &a), h0 = eng_pluck(WHO_HIGH, &a); run(0, 44100 * 6); uint32_t l1 = eng_pluck(WHO_LOW, &a) - l0, h1 = eng_pluck(WHO_HIGH, &a) - h0;
          printf("weave 3:2: left %u plucks (2 strings), right %u (1 string)\n", l1, h1); check(abs((int)(h1 * 4) - (int)(l1 * 3)) <= 12, "WEAVE: three against two"); }
        eng_note(60, 0); eng_note(64, 0); eng_note(67, 0); run(0, 44100); WATCH(WHO_LOW, 22050) check(n == 0, "no keys, no hands");
        eng_p[P_ALATCH] = 1; eng_note(62, 90); run(0, 4096); eng_note(62, 0); run(0, 4096); WATCH(WHO_LOW, 44100) check(n > 2, "held for you");
        eng_p[P_AMODE] = 0; run(0, 44100 * 9); check(peak((run(buf, 4096), buf), 4096) < 1e-3f, "the hands lift");
        /* the ostinato */
        base(); eng_panic(); run(0, 512); memset(&eng_seq, 0, sizeof eng_seq); eng_seq.len = 8; eng_seq.rate = 3; eng_seq.gate = 60; eng_seq.lock = 1; eng_p[P_TEMPO] = 80;
        for (int i = 0; i < 8; i++) { static const int S[] = {57, 64, 65, 64, 59, 60, 64, 52}; eng_seq.step[i].note[0] = (uint8_t)S[i]; eng_seq.step[i].vel = 90; }
        eng_play(1); WATCH(WHO_OST, 5512 * 17) printf("whole: "); for (int i = 0; i < n; i++) printf("%d ", what[i]); puts("");
        check(n >= 16 && what[0] == 57 && what[1] == 64 && what[4] == 59 && what[8] == 57, "the phrase as it was played");
        eng_play(0); run(0, 4096); eng_p[P_CELL] = 127; run(0, 4096); eng_play(1); WATCH(WHO_OST, 5512 * 9) check(n >= 9 && what[0] == 57 && what[3] == 65 && what[6] == 59, "CELL of three, slipping by two");
        eng_play(0); eng_p[P_CELL] = 0; eng_p[P_DRIFT] = 127; run(0, 8192); eng_play(1);
        for (int r = 0; r < 12; r++) { WATCH(WHO_OST, 5512 * 8) for (int i = 0; i < 8; i++) { nt = eng_mut((uint32_t)i); if (nt && ns < 16) seen[ns++] = i; } }
        for (int i = 0; i < ns; i++) check(seen[i] != 0, "a locked step stays"); check(ns > 8, "DRIFT wanders"); printf("drift: %d steps found moved\n", ns);
        eng_play(0); eng_p[P_DRIFT] = 0; eng_p[P_PULL] = 127; run(0, 8192); eng_play(1); run(0, 5512 * 7); WATCH(WHO_OST, 5000) check(n && (what[n - 1] % 12) == 9, "PULL: the turn goes home");
        eng_play(0); eng_p[P_PULL] = 0; run(0, 8192); eng_play(1); { int a; uint32_t p0 = eng_pluck(WHO_OST, &a), p1; run(0, 5512 * 16); p1 = eng_pluck(WHO_OST, &a) - p0; eng_play(0); eng_p[P_RATCHET] = 127; run(0, 8192); eng_play(1); p0 = eng_pluck(WHO_OST, &a); run(0, 5512 * 16); p0 = eng_pluck(WHO_OST, &a) - p0; printf("ratchet: %u plucks become %u\n", p1, p0); check(p0 > p1 + 8, "RATCHET rolls"); }
        eng_play(0); eng_p[P_RATCHET] = 0; run(0, 44100 * 9); check(peak((run(buf, 4096), buf), 4096) < 1e-3f, "the ostinato ends");
        /* the LFO on one string leaves the other alone; on one resonator, the others */
        for (int g = 0; g < 2; g++) { base(); eng_p[P_LRATE] = 85; eng_p[P_LS1 + g] = 127; eng_p[P_MIX] = 0; eng_panic(); run(0, 512); eng_note(57, 100); run(0, 4096); run(buf, 44100); float a = peak(buf, 44100); 
            base(); eng_p[P_LRATE] = 85; eng_p[P_MIX] = 0; eng_panic(); run(0, 512); eng_note(57, 100); run(0, 4096); static float b2[44100]; run(b2, 44100); double df = 0; for (int i = 0; i < 44100; i++) df += fabs(buf[i] - b2[i]); printf("LFO on string %d, string 1 heard: %.4f different\n", g + 1, df / 44100 / a); check(g ? df / 44100 / a < 0.02 : df / 44100 / a > 0.02, "each string its own LFO"); }
        base(); eng_p[P_RL0 + 3] = 127; eng_p[P_LRATE] = 100; run(0, 512); { float lo = 1e9, hi = 0, l2 = 1e9, h2 = 0; for (int i = 0; i < 300; i++) { run(0, 256); float f = eng_res_hz(3), g = eng_res_hz(2); lo = fminf(lo, f); hi = fmaxf(hi, f); l2 = fminf(l2, g); h2 = fmaxf(h2, g); } printf("blossom 4 moves %.0f..%.0f Hz, blossom 3 %.0f..%.0f\n", lo, hi, l2, h2); check(hi > 1.5f * lo && h2 < 1.001f * l2, "each resonator its own LFO"); }
    }
    if (part == 0 || part == 6) {                 /* outside keys: a range you can hear, plucked and bowed; the pads as they were; past safe: loud, never stuck */
        for (int h = 0; h < 2; h++) {
            float q[4], r[4]; static const int V[4] = {20, 50, 90, 127};
            for (int i = 0; i < 4; i++) for (int x = 0; x < 2; x++) {
                base(); eng_p[P_VELS] = 80; eng_p[P_HAND] = h ? 90 : 0; eng_panic(); run(0, 512);
                if (x) eng_midi(0x90, 57, (uint32_t)V[i]); else eng_note(57, V[i]);
                run(0, h ? 40000 : 0); run(buf, 22050); double e = 0; for (int k = 0; k < 22050; k++) e += buf[k] * buf[k];
                (x ? r : q)[i] = (float)(10 * log10(e / 22050 + 1e-12));
                if (x) eng_midi(0x80, 57, 0); else eng_note(57, 0);
            }
            printf("%s: velocity 20 50 90 127: pads %.1f %.1f %.1f %.1f dB, outside %.1f %.1f %.1f %.1f dB\n", h ? "bowed" : "plucked", q[0], q[1], q[2], q[3], r[0], r[1], r[2], r[3]);
            check(r[3] - r[0] > 14 && r[1] > r[0] + 2 && r[2] > r[1] + 2 && r[3] > r[2] + 1, "outside keys: from soft to loud, step by step");
        }
        { float f[2]; for (int x = 0; x < 2; x++) { base(); eng_p[P_PRESS] = 127; eng_p[P_TS] = 0; eng_panic(); run(0, 512); eng_midi(0x90, 57, 90); if (x) eng_midi(0xD0, 120, 0); run(0, 60000); eng_view_t v; f[x] = 0; for (int i = 0; i < NVOICE; i++) { eng_view((uint32_t)i, &v); f[x] = fmaxf(f[x], v.bow); } eng_midi(0x80, 57, 0); eng_midi(0xD0, 0, 0); } printf("aftertouch from outside: bow %.2f -> %.2f\n", f[0], f[1]); check(f[1] > 0.5f && f[0] < 0.01f, "aftertouch from outside bows"); }
        static const int OV[] = {P_HRESO, P_DRIVE, P_TLEVEL, P_SAT, P_LEVEL, P_PRESS, P_LRATE, P_VIB, P_BRES, P_BMIX, P_CDEPTH, P_CMIX, P_DFB, P_DMIX, P_RDEC, P_RMIX, P_WIND, P_FRAY, P_DEC1, P_DEC2};
        uint32_t h0 = eng_heals();
        srand(9);
        for (int k = 0; k < 120; k++) {           /* each alone, then many at once */
            base(); eng_p[P_RMIX] = eng_p[P_DMIX] = 60;
            for (unsigned i = 0; i < sizeof OV / sizeof OV[0]; i++) if (k < 20 ? (int)i == k : rand() % 2) eng_p[OV[i]] = PMAX;
            if (k >= 20) { eng_p[P_HAND] = rand() % 128; eng_p[P_MATTER] = rand() % 128; for (int i = 0; i < 8; i++) eng_p[P_RG0 + i] = PMAX; }
            for (int i = 0; i < 5; i++) eng_note(35 + rand() % 60, 40 + rand() % 88);
            run(buf, 88200); check(peak(buf, 88200) <= 1.0f && peak(buf, 88200) > 1e-4f, "past safe: sounding, within full scale");
            eng_midi(0xB0, 123, 0); base(); run(0, 44100);
            if (k % 8 == 7) { for (int i = 0; i < 10; i++) run(buf, 44100); if (peak(buf, 44100) >= 2e-3f) printf("round %d: %.4f left\n", k, peak(buf, 44100)); check(peak(buf, 44100) < 2e-3f, "back at safe: it falls silent again"); }
        }
        check(eng_heals() == h0, "past safe it stays a number");
        base(); eng_p[P_DFB] = PMAX; eng_p[P_DMIX] = 100; eng_p[P_BMIX] = 0; eng_panic(); run(0, 512); eng_note(60, 110); run(0, 8000); eng_note(60, 0); run(0, 44100 * 4); run(buf, 44100); { float a = peak(buf, 44100); run(0, 44100 * 5); run(buf, 44100); printf("echo past safe: %.3f, 5 s later %.3f\n", a, peak(buf, 44100)); check(peak(buf, 44100) > 0.1f, "FEEDBK past safe does not end"); }
        base(); eng_p[P_RDEC] = PMAX; eng_p[P_RMIX] = 100; eng_panic(); run(0, 512); eng_note(60, 110); run(0, 8000); eng_note(60, 0); run(0, 44100 * 12); run(buf, 44100); printf("reverb past safe, 12 s on: %.3f\n", peak(buf, 44100)); check(peak(buf, 44100) > 0.01f, "DECAY past safe does not end");
    }
    if (part == 0 || part == 7) {                 /* the neck: a key too many bends the nearest string, and it comes back */
        eng_view_t v; uint32_t tr; double c;
#define UP(n) do { eng_note(n, 0); run(0, 512); } while (0)
#define DN(n) do { eng_note(n, 100); run(0, 512); } while (0)
        for (int h = 0; h < 2; h++) {             /* one string, plucked and bowed */
            base(); eng_p[P_MIX] = 0; eng_p[P_DEC1] = 110; eng_p[P_NSTR] = 0; eng_p[P_HAND] = h ? 90 : 0; eng_panic(); run(0, 512);
            DN(60); run(0, 20000); eng_view(0, &v); tr = v.trig;
            DN(64); run(0, 8000); run(buf, 40000); c = pitch_cents(buf, 40000, 440 * pow(2, (64 - 69) / 12.0)); eng_view(0, &v);
            printf("%s: bent 60 -> 64: %+.2f cents, peak %.3f, root %d\n", h ? "bowed" : "plucked", c, peak(buf, 40000), v.root);
            check(fabs(c) < 5 && v.trig == tr && v.root == 60 && v.note == 64 && v.nk == 2, "a bend: in tune, not plucked again");
            UP(64); run(0, 8000); run(buf, 40000); c = pitch_cents(buf, 40000, 440 * pow(2, (60 - 69) / 12.0)); eng_view(0, &v);
            printf("   and back: %+.2f cents\n", c); check(fabs(c) < 5 && v.gate && v.nk == 1, "let go: it bends back");
            UP(60); eng_view(0, &v); check(!v.gate, "the last key lets it go");
        }
        base(); eng_p[P_NSTR] = 3; eng_p[P_DEC1] = 110; eng_panic(); run(0, 512);       /* four strings, a chord of five: the nearest one bends */
        DN(48); DN(55); DN(62); DN(69); DN(64);
        { int n = 0, at = -1; for (int i = 0; i < NVOICE; i++) { eng_view((uint32_t)i, &v); n += v.note >= 0; if (v.note == 64) at = v.root; } check(n == 4 && at == 62, "four strings, five keys: 62 goes to 64"); }
        UP(62); { int ok = 0; for (int i = 0; i < NVOICE; i++) { eng_view((uint32_t)i, &v); ok |= v.note == 64 && v.gate && v.nk == 1; } check(ok, "the first key may go, the bend stays"); }
        eng_p[P_HAMMER] = 100; eng_view(0, &v); tr = v.trig; DN(50); { int ok = 0; for (int i = 0; i < NVOICE; i++) { eng_view((uint32_t)i, &v); ok |= v.note == 50 && v.trig > tr; } check(ok, "HAMMER: the finger is heard"); }
        eng_midi(0xB0, 123, 0); run(0, 44100 * 2);
        for (int f = 0; f < 5; f += 4) {          /* no click where a bend begins or ends: no jump larger than the note's own */
            float a = 0, b = 0; base(); eng_p[P_MIX] = 0; eng_p[P_DEC1] = 110; eng_p[P_NSTR] = 0; eng_p[P_DMP1] = 70; eng_p[P_SLIDE] = 40; eng_panic(); run(0, 512); DN(48); run(0, 22050); run(buf, 22050);
            for (int i = 1; i < 22050; i++) a = fmaxf(a, fabsf(buf[i] - buf[i - 1]));
            eng_note(55 + f, 100); run(buf, 22050); for (int i = 1; i < 22050; i++) b = fmaxf(b, fabsf(buf[i] - buf[i - 1]));
            printf("steepest step before %.4f, in the bend %.4f\n", a, b); check(b < a * 4.0f, "a bend does not click");
        }
        srand(5); uint32_t h1 = eng_heals();
        for (int k = 0; k < 60; k++) {            /* any number of strings, keys at random, the hands and the ostinato too */
            int down[40] = {0}, n = 1 + k % 7; base(); eng_p[P_NSTR] = (uint8_t)(n - 1); eng_p[P_SLIDE] = rand() % 128; eng_p[P_HAMMER] = rand() % 128; eng_p[P_HAND] = rand() % 128; eng_p[P_SR] = 40;
            eng_panic(); run(0, 512); eng_play(k % 3 == 0);
            for (int j = 0; j < 160; j++) { int q = rand() % 40, a = 0; down[q] ^= 1; eng_note(40 + q, down[q] ? 1 + rand() % 127 : 0); if (j == 80) { eng_midi(0xB0, 64, 127); } if (j == 110) eng_midi(0xB0, 64, 0);
                run(buf, 256 + rand() % 2048); check(peak(buf, 256) <= 1.0f, "the neck: within full scale"); for (int i = 0; i < NVOICE; i++) { eng_view((uint32_t)i, &v); a += v.note >= 0; } check(a <= n, "never more voices than strings"); }
            eng_play(0); for (int q = 0; q < 40; q++) if (down[q]) eng_note(40 + q, 0);
            run(0, 512); { int a = 0; for (int i = 0; i < NVOICE; i++) { eng_view((uint32_t)i, &v); a += v.gate && v.note >= 0 && v.nk; } check(!a, "every key up: no string held"); }
            run(0, 44100 * 3); { int a = 0; for (int i = 0; i < NVOICE; i++) { eng_view((uint32_t)i, &v); a += v.note >= 0; } check(!a, "no stuck string"); }
        }
        check(eng_heals() == h1, "the neck: a number all the way");
    }
    puts(fails ? "ENGINE: FAILED" : "ENGINE: all passed");
    return fails != 0;
}
const char *RSEED = "";
