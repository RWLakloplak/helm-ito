/* Helm & Ito's screen, 240 x 240: the four knobs on top, right beside the real ones; the picture (140 high); below it where
 * you are (the name, the map) and one line that says what you are touching, in plain words.
 *
 * The picture is 120 x 70 fat pixels in few tones, dithered between them as old machines did, but by void-and-cluster
 * (dither.inc) and not by Bayer's crosses. It is a place: hills, a low sun, a lake, a tree, grass. The seed (which sound,
 * how often it has grown) lays it out; MATTER is its season.
 * What moves in it is the engine: a stem is a string, standing at its key, bent as the wave in its delay line; the sun is
 * the output, the tree's blossoms are the eight body resonators, the lake's ripples the chorus, fog is the reverb,
 * fireflies the echo, the wind that bends it all is the wind that bends the sound, and when FRAY tears the sound the
 * picture tears with it.
 *
 * The colours: sky and land have a ramp each, of opposite temper (warm sky, cool land), so near things part from far ones
 * by hue and not only by light. The shadows lean to blue, the lights to yellow. The one colour opposite to the season's
 * own, K_ACC, is kept for small things that matter: seen seldom, it is seen at once. */
#include "dither.inc"
#include "hand.inc"
#define VW 240
#define VH 140
#define VY 46                                /* the picture's top; the knobs' values are above it */
#define FY 186                               /* the foot's */
#define LW 120
#define LH 70
#define WW 176                               /* the place is wider than the picture: to the right of it one may look */

#define K_GOLD RGB(255, 206, 110)
#define K_BLUE RGB(122, 196, 255)
#define K_ROSE RGB(224, 78, 120)
#define K_LEAF RGB(150, 200, 110)
#define K_BERRY RGB(255, 140, 38)            /* sea buckthorn, duindoorn */
#define K_HELM RGB(206, 200, 132)            /* marram, helm: straw with green in it */
static uint16_t ramp[6], land[6];            /* dark to light, by season: the sky and all text; the ground */
static uint16_t rampf[11], landf[11], hillf[11], sandf[11], dunef[11], woodf[11], beachf[11];         /* with a tone between each two, to dither with: finer grain. hill: between both */
static uint16_t K_ACC, K_SUN;                /* the season's opposite; its light */
#define K_NIGHT ramp[0]
#define K_FAINT ramp[1]
#define K_MID ramp[2]
#define K_PALE ramp[5]
#define K_TEXT ramp[4]

static uint16_t lx[LH][LW];

static uint16_t mix16(uint16_t a, uint16_t b, float t)      /* a .. b */
{
    int32_t k = (int32_t)(fm_clampf(t, 0.0f, 1.0f) * 32.0f), ar = a >> 11, ag = (a >> 5) & 63, ab = a & 31;
    ar += (((int32_t)(b >> 11)) - ar) * k / 32;
    ag += (((int32_t)((b >> 5) & 63)) - ag) * k / 32;
    ab += (((int32_t)(b & 31)) - ab) * k / 32;
    return (uint16_t)(ar << 11 | ag << 5 | ab);
}
static float bright(float lvl)               /* a level as the eye takes it: -60 dB dark, 0 dB full */
{
    if (lvl < 0.001f)
        return 0.0f;
    return fm_clampf(1.0f + fm_log2f(lvl) * 0.1003f, 0.0f, 1.0f);
}
static uint32_t ui_rng = 77u;
static float urnd(void)
{
    ui_rng = ui_rng * 1664525u + 1013904223u;
    return (float)(ui_rng >> 8) * (1.0f / 16777216.0f);
}
static uint32_t hash(uint32_t a)
{
    a = (a ^ a >> 15) * 0x2C1B3C6Du;
    a = (a ^ a >> 12) * 0x297A2D39u;
    return a ^ a >> 15;
}

/* ---------------------------------------------------------- fat pixels --- */
static inline void lp(int32_t x, int32_t y, uint16_t c)
{
    if ((uint32_t)x < LW && (uint32_t)y < LH)
        lx[y][x] = c;
}
static inline int32_t vc(int32_t x, int32_t y) { return VC[y & 63][x & 63]; }
static inline void lpd(int32_t x, int32_t y, uint16_t c, int32_t a)     /* a of 16 of them: how a thing is faint here */
{
    if ((uint32_t)x < LW && (uint32_t)y < LH && a * 16 > vc(x + 37, y + 23))        /* the map elsewhere: not the sky's own dots */
        lx[y][x] = c;
}
/* A shade 0 .. 1280, 128 to a tone. The threshold is spread over a tone and a half: where a shade meets a tone exactly, its
 * two neighbours still mix in, and no plain stripe is left there to be seen as a band. */
static inline uint16_t tone(const uint16_t *r, int32_t v, int32_t x, int32_t y)
{
    int32_t n = vc(x, y);
    v = v < 0 ? 0 : v > 1279 ? 2558 : 2 * v;
    v = (v >= 128 && v < 2432 ? v + n + (n >> 1) - 64 : v + n) >> 8;
    return r[v > 10 ? 10 : v];
}
static uint16_t shade(const uint16_t *r, float v)       /* the same scale 0 .. 5, mixed: for thin lines, which dither would break */
{
    int32_t i = (int32_t)fm_clampf(v, 0.0f, 4.99f);
    return mix16(r[i], r[i + 1], v - (float)i);
}
static uint16_t flat(float v) { return shade(ramp, v); }
static void lline(float x0, float y0, float x1, float y1, uint16_t c)
{
    float dx = x1 - x0, dy = y1 - y0, m = fm_maxf(fm_fabsf(dx), fm_fabsf(dy));
    int32_t n = (int32_t)m + 1, i;
    if (n > 200)
        return;
    dx /= (float)n;
    dy /= (float)n;
    for (i = 0; i <= n; i++, x0 += dx, y0 += dy)
        lp((int32_t)(x0 + 0.5f), (int32_t)(y0 + 0.5f), c);
}
static void lrect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    int32_t i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            lp(x + i, y + j, c);
}
static void lline_v(int32_t x, int32_t y0, int32_t y1, uint16_t c) { for (; y0 <= y1; y0++) lp(x, y0, c); }
static void bloom(int32_t x, int32_t y, float s, uint16_t c, uint16_t eye)      /* a bud, a flower, a full one: s 0 .. 4 */
{
    static const int8_t P[20][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}, {1, -1}, {1, 1}, {-1, 1}, {-1, -1}, {0, -2}, {2, 0}, {0, 2},
                                    {-2, 0}, {1, -2}, {2, -1}, {2, 1}, {1, 2}, {-1, 2}, {-2, 1}, {-2, -1}, {-1, -2}};
    int32_t n = s < 0.6f ? 0 : s < 1.4f ? 4 : s < 2.4f ? 8 : s < 3.2f ? 12 : 20, i;
    for (i = 0; i < n; i++)
        lp(x + P[i][0], y + P[i][1], c);
    lp(x, y, n ? eye : c);
}

/* ------------------------------------------------------------ the place --- */
static struct {
    uint32_t seed, tears;
    uint8_t far[LW], back[LW], near[LW], ns[128];            /* three ridges as they are seen now; a strip of soft noise that closes on itself */
    int8_t blade[LW];
    int32_t sx, sy, hz, tide;                    /* tide: fat pixels the sea stands over the low sand, 0 .. 3 */
    float tide_f, storm, flash, pond;        /* storm: how much weather there is; pond: how full the pool in the dunes is */
    float deep, swell, chop, hand, mist, clock, night;       /* the waves: how high, where, how short; HAND; the reverb; the hour, 0 sun .. 1 moon */
    float drift, season, stroke, grow[NVOICE], ripple;
    float out, fog, res[NRES], lfo_in;       /* the meters, eased: quick to rise, slow to fall */
    float lastx;
    float wind, wind_v, bend, bend_v, whip, whip_v;     /* stems and grass; the tree's trunk; its crown, which follows the trunk */
} pl = {.hz = 47, .chop = 1.0f};
static struct { float t, v; uint8_t on, id; } glim[4];       /* the last four strikes: the delay answers them */
static uint32_t glim_i;

/* A thing with weight, on a spring: w how quick (radians a second), z how soon it rests (1: without swinging back) */
static void spring(float *x, float *v, float to, float w, float z, float dt)
{
    *v += ((to - *x) * w * w - 2.0f * z * w * *v) * dt;
    *x += *v * dt;
}
/* From where it is to a fat pixel. It moves on only when well past the half, so what comes to rest does not flicker */
static int8_t settle(int32_t was, float to)
{
    return fm_fabsf(to - (float)was) > 0.8f ? (int8_t)fm_floorf(to + 0.5f) : (int8_t)was;
}
static void ease(float *x, float to, float dt) { *x += (to - *x) * fm_minf(1.0f, dt * (to > *x ? 24.0f : 3.5f)); }

static float soft(uint32_t seed, float x)    /* noise with round hills, 0 .. 1 */
{
    float s = 0.0f, a = 0.5f, f, u, v;
    int32_t o, i;
    for (o = 0; o < 4; o++, a *= 0.5f, x = x * 2.0f + 7.3f) {
        i = (int32_t)x;
        f = x - (float)i;
        f = f * f * (3.0f - 2.0f * f);
        u = (float)(hash(seed + (uint32_t)i * 131u + (uint32_t)o * 7919u) & 255u);
        v = (float)(hash(seed + ((uint32_t)i + 1u) * 131u + (uint32_t)o * 7919u) & 255u);
        s += a * (u + (v - u) * f) * (1.0f / 255.0f);
    }
    return s;
}
static float rise(float t) { t = fm_clampf(t, 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }
static struct { uint8_t far[WW], near[WW], back[WW]; int32_t sx, sy; } wd;       /* the place itself, before the camera and the settings */
static void place(uint32_t seed)
{
    uint32_t i;
    pl.seed = seed;
    wd.sx = 20 + (int32_t)(hash(seed) % 40u);
    wd.sy = 25 + (int32_t)(hash(seed + 1u) % 13u);
    for (i = 0; i < WW; i++) {               /* a low horizon and a big sky, as the painters of this coast had it */
        float right = rise(((float)i - (float)wd.sx - 5.0f) / 42.0f), left = 0.5f * rise(((float)wd.sx - 12.0f - (float)i) / 26.0f), n = soft(seed, (float)i * 0.055f);
        wd.far[i] = (uint8_t)(47.6f - (4.0f + 24.0f * n) * fm_maxf(right, left));
        wd.near[i] = (uint8_t)(66.0f - 9.0f * soft(seed ^ 0x55u, (float)i * 0.035f) - 6.0f * right);
        wd.back[i] = (uint8_t)(14.0f * soft(seed ^ 0x3Au, (float)i * 0.045f) * rise(((float)i - (float)wd.sx + 4.0f) / 30.0f));         /* how high */
    }
    for (i = 0; i < 128u; i++) {
        float t = (float)i / 128.0f;
        pl.ns[i] = (uint8_t)(255.0f * (soft(seed ^ 0x99u, (float)i * 0.09f) * (1.0f - t) + soft(seed ^ 0x99u, (float)i * 0.09f + 11.52f) * t));
    }
}
static void seasons(void)
{
    static const uint8_t S[3][6][3] = {
        {{10, 18, 16}, {24, 46, 38}, {52, 88, 56}, {118, 138, 70}, {208, 188, 108}, {248, 236, 190}},       /* moss */
        {{14, 10, 26}, {46, 28, 66}, {100, 48, 98}, {184, 82, 124}, {244, 156, 152}, {255, 230, 204}},      /* blossom */
        {{6, 12, 28}, {18, 38, 76}, {40, 82, 130}, {90, 142, 184}, {168, 210, 222}, {244, 252, 255}}};      /* ice */
    static const uint8_t L[3][6][3] = {      /* the land: cool where the sky is warm */
        {{6, 12, 20}, {12, 32, 40}, {26, 62, 54}, {74, 110, 56}, {164, 168, 80}, {244, 234, 160}},
        {{8, 10, 28}, {20, 28, 62}, {28, 62, 92}, {62, 114, 122}, {160, 186, 150}, {255, 222, 172}},
        {{10, 8, 28}, {32, 26, 70}, {66, 58, 118}, {116, 112, 170}, {198, 180, 214}, {255, 236, 222}}};
    static const uint8_t A[3][3] = {{255, 104, 110}, {84, 226, 208}, {255, 160, 72}};       /* coral on green, jade on rose, amber on ice */
    static const uint8_t U[3][3] = {{255, 236, 150}, {255, 206, 134}, {255, 240, 214}};
    static const uint8_t NS[6][3] = {{5, 7, 20}, {17, 21, 50}, {36, 46, 94}, {84, 98, 152}, {176, 190, 222}, {238, 243, 255}}, NL[6][3] = {{5, 7, 20}, {12, 20, 42}, {22, 42, 74}, {58, 84, 118}, {146, 166, 186}, {226, 232, 240}};
    float t = pl.season * (2.0f / 127.0f), dark = rise(pl.night);
    uint32_t a = t < 1.0f ? 0u : 1u, i;
    t -= (float)a;
#define MIX3(X) mix16(RGB((X)[a][0], (X)[a][1], (X)[a][2]), RGB((X)[a + 1u][0], (X)[a + 1u][1], (X)[a + 1u][2]), t)
    for (i = 0; i < 6u; i++) {
        ramp[i] = mix16(RGB(S[a][i][0], S[a][i][1], S[a][i][2]), RGB(S[a + 1u][i][0], S[a + 1u][i][1], S[a + 1u][i][2]), t);
        land[i] = mix16(RGB(L[a][i][0], L[a][i][1], L[a][i][2]), RGB(L[a + 1u][i][0], L[a + 1u][i][1], L[a + 1u][i][2]), t);
        if (dark > 0.0f) {                   /* by moonlight: blue over all, with something left of the season */
            ramp[i] = mix16(ramp[i], RGB(NS[i][0], NS[i][1], NS[i][2]), 0.74f * dark);
            land[i] = mix16(land[i], RGB(NL[i][0], NL[i][1], NL[i][2]), 0.55f * dark);
        }
    }
    for (i = 0; i < 11u; i++) {
        rampf[i] = i & 1u ? mix16(ramp[i / 2u], ramp[i / 2u + 1u], 0.5f) : ramp[i / 2u];
        landf[i] = i & 1u ? mix16(land[i / 2u], land[i / 2u + 1u], 0.5f) : land[i / 2u];
        hillf[i] = mix16(rampf[i], landf[i], 0.55f);
        sandf[i] = mix16(landf[i], RGB(44u + 19u * i, 32u + 17u * i, 40u + 11u * i), 0.62f - 0.32f * dark);       /* sand, in the season's light */
        dunef[i] = mix16(hillf[i], sandf[i], 0.5f);
        woodf[i] = mix16(landf[i], RGB(34u + 21u * i, 16u + 15u * i, 18u + 10u * i), 0.85f - 0.40f * dark);     /* what is close to you has more of its own colour */
        beachf[i] = mix16(landf[i], RGB(50u + 20u * i, 36u + 19u * i, 42u + 14u * i), 0.80f - 0.40f * dark);
    }
    K_ACC = MIX3(A);
    K_SUN = mix16(MIX3(U), RGB(232, 240, 255), dark);
}

/* One place, and a camera in it. HOME is the whole of it; the page of a setting looks at the part of HOME which that setting
 * shapes, from nearer by. So nothing on a page is made up for the page: turn something there, go HOME, and it is there too.
 *   hz    the row the horizon is on          bank  how far the dune in front sinks (or, below 0, rises: you look down)
 *   pan   how far you look to the right      sea   how near the waves are        near  how near the tree is
 *   e     how far a hill has become the envelope it is made after: 0 the bank (touch), 1 the hill (string), 2 the far one (free) */
static struct { float hz, bank, pan, sea, near, e[3]; int32_t p; } cam = {.hz = 47.0f};
static uint8_t env_raw[3][LW], env_soft[3][LW];          /* the three envelopes as hills, 0 .. 255 high */
static void env_hill(uint32_t k)
{
    static uint32_t was[3];
    uint32_t p = k == 0u ? P_TA : k == 1u ? P_SA : P_FA, key = 1u + (eng_p[p] | (uint32_t)eng_p[p + 1u] << 8 | (uint32_t)eng_p[p + 2u] << 16 | (k ? (uint32_t)eng_p[p + 3u] << 24 : 0u));
    float s = (float)eng_p[p + 2u] / 127.0f, wa = 2.0f + 25.0f * (float)eng_p[p] / 127.0f, wd_ = 4.0f + 31.0f * (float)eng_p[p + 1u] / 127.0f,
          wr = k ? 4.0f + 31.0f * (float)eng_p[p + 3u] / 127.0f : 6.0f, a = 0.0f, b = 0.0f;
    int32_t x, xs = 109 - (int32_t)wr;
    if (was[k] == key)
        return;
    was[k] = key;
    for (x = 0; x < LW; x++) {
        float t = (float)clamp(x - 6, 0, 103), e = x < 6 ? 0.0f : t < wa ? t / wa : s + (1.0f - s) * fm_expf(-4.0f * (t - wa) / wd_);
        if (x > xs)
            e *= fm_expf(-4.0f * (t + 6.0f - (float)xs) / wr);
        a += (e - a) * 0.75f;                /* near by: hardly rounded */
        b += (e - b) * 0.16f;                /* from HOME: as wind leaves a dune */
        env_raw[k][x] = (uint8_t)(255.0f * a);
        env_soft[k][x] = (uint8_t)(255.0f * b);
    }
    for (a = b = 0.0f, x = LW - 1; x >= 0; x--) {            /* and back, so no side is the steeper */
        a += ((float)env_raw[k][x] - a) * 0.75f;
        b += ((float)env_soft[k][x] - b) * 0.16f;
        env_raw[k][x] = (uint8_t)a;
        env_soft[k][x] = (uint8_t)b;
    }
}
#ifndef HILL_FOOT                            /* how much of the envelope the far hill takes where it is h high (hanami-vibe: it runs out softly) */
#define HILL_FOOT(h) 1.0f
#endif
static void glide_to(float *v, float to, float dt) { *v += (to - *v) * fm_minf(1.0f, dt * 6.0f); if (fm_fabsf(to - *v) < 0.03f) *v = to; }
static void look(float dt)
{
    float hz = 47.0f, bank = 0.0f, pan = 0.0f, sea = 0.0f, nr = 0.0f, e[3] = {0.0f, 0.0f, 0.0f}, sink;
    int32_t x, i;
    switch (PAGE[ui.page].view) {
    case G_TOUCH: hz = 14.0f; bank = -40.0f; break;                          /* down, at the sand by your feet */
    case G_STRING: hz = 50.0f; bank = 5.0f; pan = 8.0f; break;               /* low in the grass, the stems right before you */
    case G_ENV: if (PAGE[ui.page].k[0] == P_TA) { e[0] = 1.0f; hz = 44.0f; } else { e[1] = 1.0f; hz = 61.0f; bank = 5.0f; } break;
    case G_FREE: e[2] = 1.0f; hz = 61.0f; bank = 5.0f; break;
    case G_LFO: hz = 24.0f; bank = 26.0f; sea = 1.0f; break;
    case G_SPLIT: hz = 24.0f; bank = 26.0f; sea = 0.7f; break;
    case G_CHORUS: hz = 27.0f; bank = 13.0f; break;
    case G_DELAY: hz = 24.0f; bank = 13.0f; break;
    case G_REVERB: hz = 45.0f; pan = 24.0f; break;
    case G_BODY: pan = 34.0f; nr = PAGE[ui.page].k[0] == V_RES ? 0.0f : 1.0f; hz = 50.0f; bank = 3.0f; break;
    default: break;
    }
    glide_to(&cam.hz, hz, dt); glide_to(&cam.bank, bank, dt); glide_to(&cam.pan, pan, dt); glide_to(&cam.sea, sea, dt); glide_to(&cam.near, nr, dt);
    for (i = 0; i < 3; i++) {
        glide_to(&cam.e[i], e[i], dt);
        env_hill((uint32_t)i);
    }
    sink = 36.0f * rise(1.0f - fm_fabsf(2.0f * pl.night - 1.0f));            /* the sun goes under, the moon comes up */
    pl.hz = (int32_t)(cam.hz + 0.5f);
    cam.p = (int32_t)(cam.pan + 0.5f);
    pl.sx = wd.sx - cam.p;
    pl.sy = wd.sy + pl.hz - 47 + (int32_t)(sink + 0.5f);
    if (pl.night >= 0.5f) {
        pl.sx += 8;
        pl.sy -= 6;
    }
    for (x = 0; x < LW; x++) {
        int32_t w = x + cam.p, q1 = clamp(6 + (w - 46) * 104 / 72, 0, LW - 1), q0 = clamp(6 + (w - 30) * 104 / 92, 0, LW - 1), q2 = clamp(6 + (w - 22) * 104 / 74, 0, LW - 1);
        float h1 = 0.62f * (float)(47 - wd.far[w]), h2 = 0.5f * (float)wd.back[w], n0, up = 44.0f * (1.0f / 255.0f), y;
        if (h1 > 0.0f)
            h1 += (float)env_soft[1][q1] * (11.0f / 255.0f) * HILL_FOOT(h1);
        h2 += (float)env_soft[2][q2] * (9.0f / 255.0f);
        h1 += ((float)env_raw[1][x] * up - h1) * cam.e[1];
        h1 *= 1.0f - 0.8f * cam.e[2];
        h2 += ((float)env_raw[2][x] * up - h2) * cam.e[2];
        h2 *= 1.0f - 0.8f * cam.e[1];
        n0 = (float)wd.near[w] - (float)env_soft[0][q0] * (4.0f / 255.0f);
        y = 65.0f - (float)env_raw[0][x] * (46.0f / 255.0f);
        n0 += (y - n0) * cam.e[0] + cam.bank;
        pl.far[x] = (uint8_t)clamp((int32_t)((float)pl.hz + 0.6f - h1), 0, 200);
        pl.back[x] = (uint8_t)clamp((int32_t)((float)pl.hz + 0.6f - h2), 0, 200);
        pl.near[x] = (uint8_t)clamp((int32_t)n0, 0, 200);
    }
}
/* what the scene is told by the settings themselves, sounding or not */
static float amt(uint32_t p) { return fm_minf(1.0f, (float)eng_p[p] * (1.0f / 127.0f)); }
static void weather_live(float dt)
{
    static float ph_was;
    float d = amt(P_VIB), ph = eng_lfo_phase(), step = ph - ph_was, hz = map_lfo((float)eng_p[P_LRATE]), k = fm_minf(1.0f, dt * 5.0f);
    uint32_t i;
    for (i = 0; i < 10u; i++)                /* how much the LFO does, wherever it does it: the height of the swell */
        d = fm_maxf(d, fm_fabsf((float)eng_p[i < 2u ? P_LS1 + i : P_RL0 + i - 2u] - 64.0f) * (1.0f / 63.0f));
    for (i = 0; i < 4u; i++)
        if (eng_p[P_MSRC0 + i] == SRC_LFO && eng_p[P_MDST0 + i])
            d = fm_maxf(d, fm_fabsf((float)eng_p[P_MAMT0 + i] - 64.0f) * (1.0f / 63.0f));
    pl.deep += (0.30f + 0.70f * d - pl.deep) * k;
    ph_was = ph;
    if (step < -0.5f)
        step += 1.0f;
    if (step > 0.0f && step < 0.6f)          /* the waves come in as the LFO goes round. A fast one makes short waves, one round in so many, or they would flicker */
        pl.swell += step / fm_floorf(1.0f + hz * 1.2f);
    if (pl.swell >= 64.0f)
        pl.swell -= 64.0f;
    pl.chop += (1.0f / (1.0f + 0.16f * hz) - pl.chop) * k;
    pl.hand += (fm_sqrtf(amt(P_HAND)) * (0.6f + 0.4f * amt(P_HAND)) - pl.hand) * k;
    pl.mist += (amt(P_RMIX) * (0.62f + 0.38f * pl.fog) - pl.mist) * k;
    pl.clock += dt;
    if (pl.clock >= 1200.0f)
        pl.clock -= 1200.0f;
    {                                        /* ten minutes of sun, ten of moon; a minute's half to change over */
        float to = pl.clock >= 600.0f ? 1.0f : 0.0f, q = dt * (1.0f / 28.0f);
        pl.night = pl.night < to ? fm_minf(to, pl.night + q) : fm_maxf(to, pl.night - q);
    }
    for (i = 0; i < 4u; i++)
        if (glim[i].on && (glim[i].t += dt) > 9.0f)
            glim[i].on = 0;
}
#define SHORE pl.hz
static void stars(void);
static float crest(float u);
static void tufts(void);
static void coast(void)                      /* what stands small in the distance: a flat-bottomed boat on the wind, posts in the surf, helm on the ridges */
{
    int32_t x, k, i, bx = (int32_t)(hash(pl.seed + 5u) % 160u) + (int32_t)(pl.drift * 0.05f), by = SHORE - 1 + (crest(pl.swell + 0.4f) * pl.deep > 0.35f);
    uint16_t sail = mix16(mix16(K_ROSE, K_GOLD, 0.35f), ramp[1], 0.42f), hull = land[0];
    for (x = 0; x < LW; x++)
        if (pl.far[x] < SHORE - 2 && (hash(pl.seed + (uint32_t)x * 71u) & 3u) == 0u) {
            lp(x, pl.far[x] - 1, dunef[4]);
            if (x & 1)
                lp(x + (pl.wind > 0.8f ? 1 : pl.wind < -0.8f ? -1 : 0), pl.far[x] - 2, dunef[4]);
        }
    bx = cam.sea > 0.3f ? -40 : bx % 160 - 20 - cam.p;
#define FARSEA(x) ((uint32_t)(x) < LW && pl.far[x] >= SHORE - 1 && pl.back[x] >= SHORE - 1)
    for (k = 0; k < 7; k++)
        for (i = 0; i < 1 + (6 - k) * 5 / 6; i++)
            if (FARSEA(bx + i))
                lp(bx + i, by - 2 - k, i == 0 ? hull : sail);
    for (i = -2; i < 6; i++)
        if (FARSEA(bx + i)) {
            lp(bx + i, by - 1, hull);
            if (i > -2 && i < 5)
                lp(bx + i, by, hull);
            lpd(bx + i, by + 2, hull, 8);
        }
    for (i = 0; i < 6; i++) {                /* a row of posts, out into the surf */
        x = pl.sx - 14 - i * 3 + (int32_t)(hash(pl.seed + 9u) % 5u);
        k = SHORE + 13 - i * 2;
        if (x < 0 || x >= LW || k >= pl.near[x])
            continue;
        lline_v(x, k - 4 + i / 2, k, land[0]);
        lp(x, k - 5 + i / 2, rampf[6]);
        lpd(x, k + 1, land[0], 9);
    }
}
static void sky(int full)                    /* full: the landscape. else dusk alone, behind the pages of numbers */
{
    float rf = 9.0f + 4.0f * pl.out;
    int32_t x, y, r2 = (int32_t)(rf * rf), glow = 170 + (int32_t)(420.0f * pl.out), dr = (int32_t)pl.drift + cam.p, off = pl.hz - 47;
    int32_t streak = 256 - (int32_t)(150.0f * pl.hand), flat_ = (int32_t)(34.0f * pl.hand), torn = (int32_t)(amt(P_FRAY) * 9.0f), copies = eng_p[P_CMIX] > 3u ? 5 + (int32_t)(9.0f * amt(P_CDEPTH)) : 0;
    if (pl.night >= 0.5f)
        r2 = 52 + (int32_t)(20.0f * pl.out);
    uint16_t low = mix16(ramp[3], K_SUN, 0.55f);
    int32_t flash = (int32_t)(520.0f * pl.flash);
    if (!full) {
        static float gx = 60.0f;             /* the light behind the pages stands where the last note was */
        gx += (pl.lastx - gx) * 0.06f;
        for (y = 0; y < LH; y++) {
            int32_t dy = (y - 62) * 2, m = y > 40 ? (int32_t)(260.0f * pl.fog) * (y - 40) / 30 : 0;
            for (x = 0; x < LW; x++) {
                int32_t dx = x - (int32_t)gx, d2 = dx * dx + dy * dy, v = y * 330 / LH, hill = 65 + (pl.near[x] - 60) / 2, far = 57 + (pl.far[x] - 36) / 2;
                if (y >= hill) {
                    lx[y][x] = tone(y < hill + 2 ? sandf : landf, 170 + (y - hill) * 14 + (y == hill ? (int32_t)(200.0f * pl.out) : 0), x, y);
                    continue;
                }
                if (y >= far) {
                    lx[y][x] = tone(hillf, 215 + (y - far) * 9 + (y == far ? (int32_t)(260.0f * pl.out) : 0) + (d2 < 3600 ? (int32_t)(120.0f * pl.out) : 0) + (m * pl.ns[(x + dr + y * 3) & 127] >> 8), x, y);
                    continue;
                }
                if (d2 < 3600)
                    v += (int32_t)(330.0f * pl.out) * ((3600 - d2) >> 4) / 225;
                if (m)
                    v += m * pl.ns[(x + dr + y * 3) & 127] >> 8;
                lx[y][x] = tone(rampf, v, x, y);
            }
        }
        stars();
        tufts();
        return;
    }
    for (y = 0; y < LH; y++) {
        int32_t base = (y - off < 0 ? 0 : y - off) * (608 - (int32_t)(230.0f * pl.storm)) / 50 + flash, wash = 0, breaker = 0, sway_x = 0, src = 0;
        if (y >= SHORE) {                    /* the lake: what stands above it, upside down and pressed flat, in ripples */
            src = clamp(SHORE - 1 - (y - SHORE) * (SHORE - 1) / (LH - SHORE), 0, LH - 1);
            sway_x = (int32_t)(fm_sin_turns((float)y * 0.23f + pl.ripple + 8.0f) * (0.8f + 0.12f * (float)(y - SHORE)) * (0.6f + 1.4f * pl.out + 3.0f * amt(P_CMIX) * (0.3f + amt(P_CDEPTH))) + 64.5f) - 64;
            wash = 40 + (y - SHORE) * 140 / (LH - SHORE) + (int32_t)(150.0f * (pl.deep - 0.3f));        /* a high sea mirrors less */
            {                                /* breakers, coming in with the ripple: close together far out, wide apart near you */
                float z = 14.0f / ((float)(y - SHORE) * 23.0f / (float)(LH - SHORE) + 3.0f) + pl.ripple;
                z -= fm_floorf(z);
                breaker = y > SHORE + 1 && cam.sea < 0.3f && pl.deep < 0.75f && z < 0.24f ? 105 + (int32_t)(120.0f * pl.out) - (int32_t)(z * 300.0f) : 0;
            }
        }
        for (x = 0; x < LW; x++) {
            int32_t shore_ = pl.near[x] + (pl.near[x] > 58 ? pl.tide : 0), v = base, dx = x - pl.sx;
            if (y >= shore_) {           /* the bank we stand on, lit along its edge and towards the sun */
                int32_t d = y - shore_, ax = dx < 0 ? -dx : dx, lit = ax < 60 ? (60 - ax) * glow / 200 : 0;
                lx[y][x] = tone(d < 2 + (pl.ns[(x * 2 + 31) & 127] >> 5) ? sandf : landf, 190 + d * 8 + (d == 0 ? 130 + lit : d < 5 ? lit / (d + 1) : 0) + (d < 4 ? (vc(x * 5, y * 3) - 128) * eng_p[P_BLEND] >> 8 : 0), x, y);     /* sand on top, green under it */
                continue;
            }
            if (y >= SHORE) {
                int32_t w = 2 + (y - SHORE) / 3, k = dx + sway_x * 2;
                uint16_t c = lx[src][(uint32_t)(x + sway_x + LW) % LW];
                if (y == SHORE && pl.ns[(x * 3) & 127] > 120)
                    c = shade(ramp, 1.7f);   /* here and there a light shore */
                else if (vc(x, y) < wash)
                    c = landf[2 + (vc(x, y) & 1)];
                if (k >= -w && k <= w && (y & 1) && vc(x + 9, y) < 70 + (int32_t)(170.0f * pl.out))
                    c = K_SUN;               /* the sun's path; the chorus lays copies beside it */
                else if (copies && (y & 1) && ((k > copies - 3 && k < copies + 3) || (k > -copies - 3 && k < 3 - copies)) && vc(x + 9, y) < (int32_t)eng_p[P_CMIX])
                    c = mix16(K_SUN, K_BLUE, 0.35f);
                {
                    int32_t edge = shore_ - y, f = breaker > 0 ? breaker * pl.ns[(x * 2 + y * 29) & 127] >> 7 : 0;
                    if (edge < 3)            /* where it runs out on the sand */
                        f += (3 - edge) * 50 + (int32_t)(26.0f * fm_sin_turns(pl.ripple + (float)(x & 63) * 0.03125f));
                    if (f > 60 && f - 60 > vc(x + 11, y + 5))
                        c = rampf[8];
                }
                lx[y][x] = c;
                continue;
            }
            if (y >= pl.far[x]) {            /* far hills take the sky's colour; their edge takes the sun's */
                int32_t ax = dx < 0 ? -dx : dx, d = y - pl.far[x];
                v = 215 + d * 9;             /* dark at the ridge, paler to the foot, where the air is thick */
                if (d < 2 && ax < 50)
                    v += (50 - ax) * glow / (d ? 130 : 50);
                lx[y][x] = tone(d < 3 + (pl.ns[(x * 3 + 7) & 127] >> 5) ? dunef : hillf, v, x, y);
                continue;
            } else if (y >= pl.back[x]) {    /* one more row of dunes, further: paler, more of the air */
                int32_t ax = dx < 0 ? -dx : dx, d = y - pl.back[x];
                lx[y][x] = tone(hillf, 330 + d * 11 + (d < 2 && ax < 50 ? (50 - ax) * glow / 90 : 0), x, y);
                continue;
            } else {
                int32_t dy = y - pl.sy, d2 = dx * dx + dy * dy;
                if (torn && dy > -5) {       /* FRAY: its bars slip */
                    uint32_t h = hash((uint32_t)(dy + 40) / 2u * 77u + pl.seed);
                    if ((h & 15u) < (uint32_t)torn + 2u) {
                        int32_t q = dx + (int32_t)(h >> 8 & 15u) * torn / 9 - torn * 7 / 9;
                        d2 = q * q + dy * dy;
                    }
                }
                if (d2 <= r2 && pl.night >= 0.5f) {              /* the moon, with its seas */
                    static const int8_t M[5][3] = {{-3, -2, 5}, {2, -3, 3}, {1, 2, 6}, {-3, 3, 2}, {4, 1, 2}};
                    int32_t q, in_ = 0;
                    for (q = 0; q < 5; q++)
                        in_ |= (dx - M[q][0]) * (dx - M[q][0]) + (dy - M[q][1]) * (dy - M[q][1]) < M[q][2];
                    lx[y][x] = in_ ? mix16(K_SUN, ramp[3], 0.38f) : K_SUN;
                    continue;
                }
                if (d2 <= r2 && !(dy > 1 && (dy & 3) == 0)) {       /* the sun, barred by haze: light above, the warm tone below */
                    lx[y][x] = dy * 30 + 70 > vc(x, y) + (int32_t)(90.0f * pl.out) ? low : K_SUN;
                    continue;
                }
                if (d2 < 2304) {             /* its glow falls off softly at the rim: squared, there is no edge */
                    int32_t g = (2304 - d2) >> 3;
                    v += (glow * ((g * g) >> 8) >> 8) * 256 / 324;
                }
                if (y < 34 + off) {                /* the clouds of a flat country: heaped up, flat below, rank behind rank; the sun lights their heads */
                    static const uint8_t BASE[3] = {11, 21, 31}, TALL[3] = {13, 11, 7};
                    int32_t q, near_sun = d2 < 6400 ? (6400 - d2) / 100 : 0;
                    for (q = 0; q < 3; q++) {
                        int32_t up = BASE[q] + off - y, top, tall = TALL[q] * (256 + streak) / 512;
                        if (up < 0 || up > tall)
                            continue;
                        top = pl.ns[((x * (q + 1) * streak >> 8) + dr / (4 - q) + q * 43) & 127] + pl.ns[((x * 5 * streak >> 8) + dr / (4 - q) + q * 71) & 127] / 4 - 138 + flat_;      /* HAND: heaped for a pluck, drawn out for a bow, a veil for breath */
                        top = top * tall / 120 - up;
                        if (top < 0)
                            continue;
                        v += (top < 3 ? 95 + near_sun * 2 : 38 + near_sun / 2) + (int32_t)(60.0f * pl.out) - (up < 2 ? 26 : 0);
                        break;
                    }
                }
            }
            lx[y][x] = tone(rampf, v, x, y);
        }
    }
}
/* The swell is the LFO: its form is the form of the waves, its rate how fast and how close they come, its depth how high they
 * are. Three ranks, each before the last. On HOME they are far; the page of the LFO goes down to them */
static float crest(float u)
{
    float f = u - fm_floorf(u);
    switch (eng_p[P_LSHAPE] % LFO_N) {
    case LFO_SINE: return fm_sin_turns(f);
    case LFO_TRI: return f < 0.5f ? 4.0f * f - 1.0f : 3.0f - 4.0f * f;
    case LFO_SAW: return f < 0.86f ? 1.0f - 2.0f * f * (1.0f / 0.86f) : -1.0f + 2.0f * (f - 0.86f) * (1.0f / 0.14f);
    case LFO_SQR: return fm_clampf(3.2f * fm_sin_turns(f), -1.0f, 1.0f);
    default: {                               /* by chance: each wave its own height */
        uint32_t k = (uint32_t)fm_floorf(u);
        float a = (float)(hash(k) & 255u) * (1.0f / 127.5f) - 1.0f, b = (float)(hash(k + 1u) & 255u) * (1.0f / 127.5f) - 1.0f;
        return a + (b - a) * rise(f * 1.8f - 0.4f);
    }
    }
}
static float mixf(float a, float b, float t) { return a + (b - a) * t; }
static float swell_y(int32_t r, float x)
{
    static const float Y[3] = {4.0f, 8.0f, 13.5f}, YN[3] = {8.0f, 17.0f, 30.0f}, A[3] = {1.2f, 2.4f, 4.0f}, AN[3] = {2.2f, 5.0f, 12.0f}, L[3] = {15.0f, 22.0f, 31.0f}, LN[3] = {40.0f, 62.0f, 96.0f};
    float u = pl.swell + 32.0f + (x + (float)cam.p - 60.0f) / (mixf(L[r], LN[r], cam.sea) * pl.chop) + (float)(2 - r) * 0.31f;
    return (float)pl.hz + mixf(Y[r], YN[r], cam.sea) - mixf(A[r], AN[r], cam.sea) * pl.deep * crest(u);
}
static void swells(void)
{
    int32_t r, x, y;
    if (cam.bank < -20.0f)
        return;
    for (r = 0; r < 3; r++) {
        int32_t deep = 4 + (int32_t)(5.0f * pl.deep) + (int32_t)(38.0f * cam.sea), dr = (int32_t)(pl.swell * 128.0f);
        for (x = 0; x < LW; x++) {
            float n = (float)pl.ns[(x * 3 + r * 41 + (dr >> 2)) & 127] - 128.0f;
            int32_t y0 = (int32_t)(swell_y(r, (float)x) + n * 0.007f + 0.5f), end = y0 + deep, dx = x - pl.sx, ax = dx < 0 ? -dx : dx, lit = ax < 44 ? (44 - ax) * (2 + (int32_t)(4.0f * pl.out)) : 0;
            if (y0 <= pl.hz)
                y0 = pl.hz + 1;
            if (end > pl.near[x])
                end = pl.near[x];
            if (end > LH)
                end = LH;
            for (y = y0; y < end; y++) {
                int32_t d = y - y0, w;
                if (cam.sea < 0.3f && d && 290 - 24 * d - (int32_t)(150.0f * (1.0f - pl.deep)) < vc(x + 37, y + 23))
                    continue;
                if (d == 0 && vc(x + 11, y + 5) < 20 + (int32_t)(230.0f * pl.deep) + (int32_t)n / 2 + lit / 3) {          /* light on the crest, foam where it is rough */
                    lx[y][x] = rampf[7 + (ax < 26)];
                    continue;
                }
                w = pl.ns[(x * 2 + d * 23 - dr + r * 57) & 127] - 128;           /* streaks that go with the wave */
                w = 330 + lit - (cam.sea > 0.3f ? d * 9 : (int32_t)((float)d * (18.0f + 34.0f * pl.deep))) + w * 3 / 4;
                if (ax < 3 + (y - pl.hz) / 4 && pl.ns[((uint32_t)(x * 9 - dr) + hash((uint32_t)y * 31u)) & 127u] > 168 - (int32_t)(60.0f * pl.out) + (cam.sea < 0.3f && d > 2 ? 40 : 0)) {
                    lx[y][x] = K_SUN;
                    continue;
                }
                lx[y][x] = tone(d < 7 ? hillf : landf, w < 120 ? 120 : w, x, y);
            }
        }
    }
}
/* The delay is light on the water: a note strikes a glint far out below the sun, and every echo is one nearer to you, as long
 * after it as DELAY's time, as bright as the echo is loud */
static float echo_t(void)
{
    return eng_p[P_DSYNC] ? 60.0f / (float)(40 + eng_p[P_TEMPO]) * (float)DIV24[eng_p[P_DSYNC] - 1u] / 24.0f : map_dtime(eng_p[P_DTIME]);
}
static void glint(int32_t x, int32_t y, float s, uint32_t id, uint16_t c)
{
    int32_t i, w = 3 + (y - pl.hz) * 2 / 3, n = 4 + (int32_t)(16.0f * s);
    for (i = 0; i < n; i++) {
        uint32_t h = hash(id * 97u + (uint32_t)i * 7u);
        int32_t gx = x + (int32_t)(h % (uint32_t)(2 * w + 1)) - w, gy = y + (int32_t)(h >> 9 & 1u);
        if ((uint32_t)gx >= LW || gy <= pl.hz || gy >= pl.near[gx])
            continue;
        lpd(gx, gy, c, 4 + (int32_t)(16.0f * s));
        lpd(gx + 1, gy, c, (int32_t)(14.0f * s));
        if (s > 0.25f && i < 7) {            /* the brightest ones have rays */
            lp(gx, gy, K_PALE);
            lpd(gx - 1, gy, K_PALE, 14); lpd(gx + 2, gy, c, 10);
            lpd(gx, gy - 1, K_PALE, 4 + (int32_t)(16.0f * s)); lpd(gx, gy + 1, K_PALE, (int32_t)(16.0f * s));
            if (s > 0.6f && i < 2) {
                lpd(gx - 2, gy, K_PALE, 10); lpd(gx, gy - 2, K_PALE, 12);
            }
        }
    }
}
static void shimmer(void)
{
    float t = fm_maxf(echo_t(), 0.03f), mix = amt(P_DMIX), o = over_of(eng_p[P_DFB]), fb = amt(P_DFB) * 0.92f + 0.22f * o, high = (float)(clamp(pl.near[clamp(pl.sx, 0, LW - 1)], 0, LH) - pl.hz - 2), a, y;
    uint32_t i, k;
    uint16_t c = o > 0.0f ? K_ACC : mix16(K_SUN, K_PALE, 0.5f);
    int close = PAGE[ui.page].view == G_DELAY;
    if (mix < 0.02f || high < 4.0f)
        return;
    mix = fm_minf(1.0f, 0.35f + 1.1f * mix);
    for (k = 1, a = 1.0f; k < 40u && a > 0.05f; k++, a = fm_minf(1.0f, a * fb)) {
        y = (float)pl.hz + 2.0f + high * t * (float)k * 0.45f;               /* two seconds and a bit, from the horizon to your feet */
        if (y > (float)pl.hz + 1.0f + high)
            break;
        glint(pl.sx, (int32_t)y, (close ? 0.24f : 0.14f) * a * mix, k, c);   /* where they will come */
    }
    for (i = 0; i < 4u; i++)
        if (glim[i].on)
            for (k = 1, a = 1.0f; k < 40u && a > 0.05f; k++, a = fm_minf(1.0f, a * fb)) {
                float age = glim[i].t - t * (float)k, s;
                y = (float)pl.hz + 2.0f + high * t * (float)k * 0.45f;
                if (age < 0.0f || y > (float)pl.hz + 1.0f + high)
                    break;
                s = 1.0f - age * 1.5f;
                if (s > 0.0f)
                    glint(pl.sx, (int32_t)y, s * mix * a * (0.5f + 0.5f * glim[i].v), k + glim[i].id * 41u + (uint32_t)(age * 9.0f) * 13u, c);
            }
}
/* The reverb is mist: as much as MIX, as high up the hills as DECAY is long, dark or light by COLOR. It thickens as it sounds */
static void mist(int32_t down)
{
    int32_t x, y, dr = (int32_t)pl.drift, high = 5 + (int32_t)(30.0f * amt(P_RDEC)), mid = pl.hz + 3, m = (int32_t)(300.0f * pl.mist), y1 = clamp(mid + down, 0, LH);
    uint16_t a, b;
    float col = amt(P_RCOL);
    if (m < 8)
        return;
    a = mix16(shade(ramp, 1.7f + 1.5f * col + 0.7f * pl.out), hillf[5], 0.35f);
    b = mix16(shade(ramp, 2.3f + 1.7f * col + 0.9f * pl.out), hillf[7], 0.35f);
    for (y = clamp(mid - high, 0, LH); y < y1; y++) {
        int32_t f = y < mid ? 256 - (mid - y) * 256 / high : 256 - (y - mid) * 256 / down, q = m * f >> 8;
        for (x = 0; x < LW; x++) {
            int32_t n = pl.ns[(x + cam.p + dr + y * 3) & 127] + pl.ns[(2 * (x + cam.p) - dr / 2 + y * 7 + 64) & 127] / 2 - 40, d = q * n >> 7;
            uint16_t c, o;
            if (d <= 0)
                continue;
            d = ((d > 255 ? 255 : d) * 4 + vc(x + 37, y + 23)) >> 8;         /* none, a quarter, half .. all of it, dithered between */
            if (!d)
                continue;
            o = lx[y][x];
            c = d > 3 ? b : a;
#define HALF(A, B) (uint16_t)(((A) >> 1 & 0x7BEFu) + ((B) >> 1 & 0x7BEFu))
            lx[y][x] = d == 1 ? HALF(o, HALF(o, c)) : d == 2 ? HALF(o, c) : d == 3 ? HALF(c, HALF(o, c)) : c;
        }
    }
}

static void stars(void)                      /* out when it is quiet */
{
    uint32_t i;
    float a = 1.0f - 1.6f * pl.out * (1.0f - 0.6f * pl.night);
    if (a <= 0.0f)
        return;
    for (i = 0; i < 26u; i++) {
        uint32_t h = hash(pl.seed ^ (i * 7793u + 3u));
        int32_t x = (int32_t)(h % LW), y = (int32_t)(h >> 9 & 31u) * 22 / 31, dx = x - pl.sx, dy = y - pl.sy;
        if (dx * dx + dy * dy < 400 || y >= pl.far[x] || y >= pl.back[x])
            continue;
        lp(x, y, flat((h >> 16 & 7u) == 0u ? 1.0f + 4.0f * a : 1.0f + 2.0f * a));
        if ((h >> 16 & 15u) == 0u) {         /* a few bright ones have rays */
            lp(x - 1, y, flat(1.0f + 1.2f * a)); lp(x + 1, y, flat(1.0f + 1.2f * a));
            lp(x, y - 1, flat(1.0f + 1.2f * a)); lp(x, y + 1, flat(1.0f + 1.2f * a));
        }
    }
}
/* Helm: marram, the grass that holds a dune together. Clumps of long blades that arch over and go with the wind as one; how
 * far, is settled for a whole clump at a time, so what comes to rest rests */
static void helm(int32_t x, int32_t y, uint32_t id, float len, float lum)
{
    static int8_t tip[16];
    uint32_t i, h = hash(pl.seed ^ (id * 409u + 77u)), n = (len > 12.0f ? 6u : 4u) + (h & 1u);
    float gust = 1.0f + 1.6f * (float)pl.ns[(x * 2 - (int32_t)(pl.drift * 1.7f)) & 127] * (1.0f / 255.0f);
    tip[id & 15u] = settle(tip[id & 15u], fm_clampf(pl.wind * gust * len * 0.10f, -len * 0.7f, len * 0.7f));
    for (i = 0; i < n; i++) {
        uint32_t q = hash(h + i * 53u);
        float l = len * (0.62f + (float)(q & 31u) * 0.0125f), out = ((float)i - 0.5f * (float)(n - 1u)) * len * 0.17f, t, x0 = (float)x + ((float)i - 0.5f * (float)n) * 0.6f,
              tx = out + (float)tip[id & 15u] * l / len, px = x0, py = (float)y, droop = 0.30f * fm_fabsf(tx);
        uint16_t c = mix16(shade(land, 1.0f + 0.4f * (float)(q >> 6 & 3u)), K_HELM, lum * (0.35f + 0.05f * (float)(q >> 8 & 7u)));
        for (t = 0.25f; t < 1.01f; t += 0.25f) {
            float bx = x0 + tx * t * t, by = (float)y - l * t + droop * t * t * t;
            lline(px, py, bx, by, t > 0.6f ? c : mix16(c, land[1], 0.45f));
            px = bx;
            py = by;
        }
        if ((q >> 12 & 3u) == 0u) {          /* a ripe ear on a few of them; it catches the sun */
            uint16_t e = mix16(K_HELM, K_SUN, 0.25f + 0.6f * pl.out);
            lp((int32_t)(px + 0.5f), (int32_t)(py + 0.5f) - 1, e);
            lp((int32_t)(px + 0.5f), (int32_t)(py + 0.5f) - 2, e);
            lp((int32_t)(px + 0.5f), (int32_t)(py + 0.5f), e);
        }
    }
}
/* Sea buckthorn. Eight twigs, and there are eight strings to sound at once: each one's berries light up while it does */
static void buckthorn(int32_t x, int32_t y)
{
    static int8_t lean;
    uint32_t i, k;
    lean = settle(lean, pl.wind * 0.9f);
    for (i = 0; i < NVOICE; i++) {
        uint32_t h = hash(pl.seed ^ (i * 911u + 5u));
        float a = ((float)i - 3.5f) * 0.042f + (float)(h & 15u) * 0.002f, l = 11.0f + (float)(h >> 4 & 7u) * 0.9f, g = fm_clampf(pl.grow[i], 0.0f, 1.0f),
              x1 = (float)x + l * fm_sin_turns(a + 1.0f) + (float)lean, y1 = (float)y - l * fm_sin_turns(a + 1.25f);
        lline((float)x, (float)y - (float)(i * 5u & 7u) * 0.7f, x1, y1, mix16(land[1], land[3], 0.35f));      /* they fork off a short trunk, not all from one point */
        for (k = 1; k < 5u; k++) {
            float t = 0.12f + 0.22f * (float)k;
            int32_t bx = (int32_t)((float)x + (x1 - (float)x) * t + 0.5f), by = (int32_t)((float)y + (y1 - (float)y) * t + 0.5f), d = (k + i) & 1u ? 1 : -1;
            lp(bx - d, by, mix16(land[3], K_PALE, 0.22f));       /* narrow leaves, silver under the wind */
            lp(bx - 2 * d, by - 1, mix16(land[3], K_PALE, 0.10f));
            if ((h >> (10u + k) & 1u) || k == 3u) {
                lp(bx + d, by, mix16(mix16(K_BERRY, land[1], 0.42f), K_BERRY, 1.3f * g));
                if (g > 0.55f)
                    lp(bx + d, by - 1, mix16(K_BERRY, K_SUN, g - 0.4f));
            }
        }
    }
}
static void tufts(void)                      /* behind the pages of numbers: only at the edges, out of the way */
{
    helm(4, 69, 12u, 12.0f, 0.55f);
    helm(12, 70, 13u, 8.0f, 0.40f);
    helm(116, 69, 14u, 13.0f, 0.55f);
    helm(108, 70, 15u, 8.0f, 0.40f);
}
static void grass(void)
{
    uint32_t i;
    int32_t x;
    float dr = pl.drift * 1.7f;
    for (x = 0; x < LW; x += 2) {            /* the low growth between */
        uint32_t h0 = hash(pl.seed + (uint32_t)x * 17u);
        float h = (1.5f + (float)(h0 & 7u) * 0.45f) * (1.0f + 2.8f * pl.hand * (1.25f - 0.25f * pl.hand)), u = (float)(x * 2) - dr + 32768.0f, f, w, l;
        int32_t k = (int32_t)u, ax = x > pl.sx ? x - pl.sx : pl.sx - x, tx;
        f = u - (float)k;                    /* the gusts run through it: between two steps of the noise too */
        w = pl.wind * (0.6f + 2.0f * ((float)pl.ns[k & 127] * (1.0f - f) + (float)pl.ns[(k + 1) & 127] * f) * (1.0f / 255.0f));
        pl.blade[x] = settle(pl.blade[x], fm_clampf(w, -4.0f, 4.0f));
        l = 0.9f + (float)(h0 >> 8 & 7u) * 0.2f + (ax < 50 ? (float)(50 - ax) * 0.02f * (0.4f + 1.2f * pl.out) : 0.0f);
        tx = x + pl.blade[x] + (int32_t)(9.0f * pl.hand * (1.0f - 0.45f * pl.hand) * (0.5f + (float)(h0 >> 16 & 7u) * 0.14f));       /* long, it bows over */
        {
            uint16_t c = mix16(shade(land, l), K_HELM, 0.42f * pl.hand);
            if (pl.hand > 0.15f) {
                lline((float)x, 69.0f, (float)x + (float)(tx - x) * 0.3f, 69.0f - h * 0.65f, c);
                lline((float)x + (float)(tx - x) * 0.3f, 69.0f - h * 0.65f, (float)tx, 69.0f - h, c);
                if ((h0 >> 20 & 3u) == 0u)   /* brushed: plumes */
                    lp(tx, 68 - (int32_t)h, mix16(K_HELM, K_SUN, 0.3f + 0.4f * pl.out));
            } else
                lline((float)x, 69.0f, (float)tx, 69.0f - h, c);
        }
        if ((float)(h0 >> 12 & 15u) < 3.6f - 3.0f * pl.hand)           /* small flowers, in the one opposite colour */
            lp(tx, 68 - (int32_t)h, mix16(land[2], K_ACC, 0.45f + 0.55f * pl.out));
    }
    for (i = 0; i < 10u; i++) {              /* tall at the sides, low where the strings stand */
        uint32_t h = hash(pl.seed ^ (i * 3571u + 11u));
        x = (int32_t)(i * 13u) + (int32_t)(h % 9u) - 3;
        if (x < 100)                         /* the buckthorn has that corner */
            helm(x, 70, i, ((x < 22 ? 16.0f : 7.5f) + (float)(h >> 8 & 3u)) * (1.0f + 0.7f * pl.hand), x < 22 ? 0.95f : 0.6f);
    }
}

/* The tree forks five times, by the seed; its ends flower in eight groups, each as its body resonator rings. It is grown
 * once, into a list of pixels, and the wind then moves whole rows of it: every twig keeps its form, where twigs that each
 * found their own way to the fat pixels would twitch one after the other. */
#define TPX 900
#define TEND 60
static struct {
    uint32_t key, n, ends;
    int32_t y0, high;
    struct { int8_t x, y; uint8_t k; } p[TPX];           /* k: 0 wood, 1 its dark side, 2 its light side, 3 twig */
    struct { int8_t x, y; uint8_t id, r; } e[TEND];
    int8_t row[72];
} tr;
static void tline(float x0, float y0, float x1, float y1, uint8_t k)
{
    float dx = x1 - x0, dy = y1 - y0;
    int32_t n = (int32_t)fm_maxf(fm_fabsf(dx), fm_fabsf(dy)) + 1, i;
    for (i = 0; i <= n && tr.n < TPX; i++, tr.n++) {
        tr.p[tr.n].x = (int8_t)fm_floorf(x0 + dx * (float)i / (float)n + 0.5f);
        tr.p[tr.n].y = (int8_t)fm_floorf(y0 + dy * (float)i / (float)n + 0.5f);
        tr.p[tr.n].k = k;
    }
}
/* BODY plants another tree: each instrument has its own wood. spread: how wide it forks, keep: how long its branches stay,
 * up: how they strive upward, droop: how they hang, flat: how low its crown lies */
static const struct { float trunk, spread, keep, up, droop, flat; } KIND[NBODY] = {
    {1.15f, 0.80f, -0.02f, 0.30f, 0.0f, 1.0f},       /* FLAT: a young birch */
    {0.85f, 1.30f, 0.00f, 0.00f, 0.0f, 0.95f},       /* GUITAR: an apple tree, round */
    {0.95f, 2.10f, 0.03f, 0.05f, 0.0f, 0.42f},       /* KOTO: a pine from a print, in layers */
    {1.05f, 0.70f, 0.13f, 0.50f, 0.0f, 1.0f},        /* VIOLIN: a poplar */
    {0.80f, 1.60f, 0.07f, 0.00f, 0.0f, 0.85f},       /* CELLO: an oak */
    {1.05f, 1.25f, 0.05f, 0.00f, 0.105f, 0.9f},      /* HARP: a weeping willow */
    {1.45f, 2.30f, -0.20f, 0.10f, 0.0f, 1.0f},       /* BANJO: a pollard, a knotwilg */
    {1.10f, 1.05f, -0.03f, 0.00f, 0.06f, 1.0f},      /* BELL: a bell of branches */
};
static uint32_t tkind;
static void twig(float x, float y, float a, float len, uint32_t d, uint32_t id)
{
    uint32_t h = hash(pl.seed ^ id * 2654435761u);
    float r = (float)(h & 255u) * (1.0f / 255.0f), q = (float)(h >> 8 & 255u) * (1.0f / 255.0f), x1, y1;
    x1 = x + len * fm_sin_turns(a + 1.0f);
    y1 = y - len * fm_sin_turns(a + 1.25f) * (d < 4u ? KIND[tkind].flat : 1.0f);
    if (d >= 4u) {
        tline(x + 1.0f, y, x1 + 1.0f, y1, 1);
        tline(x, y, x1, y1, 0);
        tline(x - (d == 5u ? 1.0f : 0.0f), y, x1 - (d == 5u ? 1.0f : 0.0f), y1, 2);
    } else
        tline(x, y, x1, y1, d == 3u ? 0 : 3);
    if (d <= 2u && tr.ends < TEND) {         /* leaves and flowers at the ends and along the last forks, so the crown is full */
        tr.e[tr.ends].x = (int8_t)fm_floorf(x1 + 0.5f);
        tr.e[tr.ends].y = (int8_t)fm_floorf(y1 + 0.5f);
        tr.e[tr.ends].id = (uint8_t)(id & 7u);
        tr.e[tr.ends++].r = (uint8_t)(h & 255u);
    }
    if (d == 0u)
        return;
    {
        float sp = KIND[tkind].spread, k = d == 5u ? 1.0f / KIND[tkind].trunk : 1.0f, a0 = (a - (0.035f + 0.055f * r) * sp) * (1.0f - KIND[tkind].up), a1 = (a + (0.035f + 0.055f * q) * sp) * (1.0f - KIND[tkind].up);
        if (d < 4u) {                        /* what hangs, hangs more the thinner it is */
            a0 += a0 < 0.0f ? -KIND[tkind].droop : KIND[tkind].droop;
            a1 += a1 < 0.0f ? -KIND[tkind].droop : KIND[tkind].droop;
        }
        twig(x1, y1, fm_clampf(a0, -0.46f, 0.46f), len * k * (0.62f + 0.26f * q + KIND[tkind].keep), d - 1u, id * 2u);
        twig(x1, y1, fm_clampf(a1, -0.46f, 0.46f), len * k * (0.62f + 0.26f * r + KIND[tkind].keep), d - 1u, id * 2u + 1u);
    }
}
/* What the FX pages set is this tree: BODY which, SIZE how big, RING its leaves, BODY MIX its flowers. And they open as each resonator rings */
static void tree(int32_t x, int32_t y, float z, float wood)
{
    float len = fm_minf(17.0f, 10.0f * (0.58f + 0.84f * amt(P_BSIZE)) * z), ring = amt(P_BRES);
    float m = fm_clampf(((float)eng_p[P_BMIX] - 0.35f * ((float)eng_p[P_MATTER] - 64.0f)) * (1.25f / 127.0f), 0.0f, 1.0f);
    uint32_t i, j, kind = eng_p[P_BMODEL] % NBODY, key = hash(pl.seed ^ (uint32_t)(x * 977 + y * 31 + (int32_t)(len * 8.0f) * 7919) ^ kind << 28) | 1u;
    uint16_t c[4];
    int32_t was = 0, k;
    if (tr.key != key) {
        tr.key = key;
        tr.n = tr.ends = 0;
        tr.y0 = y;
        tr.high = (int32_t)(len * 3.6f);
        tkind = kind;
        memset(tr.row, 0, sizeof tr.row);
        twig((float)x, (float)y, 0.0f, len * KIND[kind].trunk, 5u, 1u);
    }
    for (k = 0; k < 72 && k <= y; k++) {     /* from the root up: the higher the further, and no row more than one from the last */
        float h = fm_minf((float)k / (float)tr.high, 1.3f), b = pl.bend + (pl.whip - pl.bend) * fm_minf(h, 1.0f);
        int32_t to = settle(tr.row[k], b * 1.5f * h * h * (len * 0.1f));
        tr.row[k] = (int8_t)clamp(to, was - 1, was + 1);
        was = tr.row[k];
    }
    c[0] = shade(land, wood);
    c[1] = shade(land, wood - 0.6f);
    c[2] = mix16(shade(land, wood + 0.7f), K_SUN, 0.12f + 0.5f * pl.out);        /* the side to the sun */
    c[3] = shade(land, wood + 0.35f);
    for (i = 0; i < tr.n; i++) {
        k = tr.y0 - tr.p[i].y;
        lp(tr.p[i].x + tr.row[k < 0 ? 0 : k > 71 ? 71 : k], tr.p[i].y, c[tr.p[i].k]);
    }
    for (i = 0; i < tr.ends; i++) {
        uint32_t h = hash(pl.seed ^ (i * 401u + 3u)), n = (uint32_t)(ring * (6.0f + (float)(h & 7u)) * (0.75f + 0.45f * cam.near));
        for (j = 0; j < n; j++) {            /* leaves: as many as the wood rings long */
            uint32_t q = hash(h + j * 13u);
            int32_t lx_ = (int32_t)(q % 7u) - 3, ly = (int32_t)(q >> 4 & 3u) - 1 + (kind == 5u ? (int32_t)(q >> 8 & 3u) : 0);
            k = clamp(tr.y0 - tr.e[i].y - ly, 0, 71);
            lp(tr.e[i].x + lx_ + tr.row[k], tr.e[i].y + ly, mix16(K_LEAF, land[(q >> 12 & 1u) + 1u], fm_clampf(0.62f + 0.10f * (float)lx_ - 0.25f * pl.out + 0.2f * pl.night, 0.15f, 0.92f)));
        }
        if (m < 0.03f || (float)tr.e[i].r > 255.0f * (0.25f + 1.1f * m))
            continue;
        float s = (0.26f + 0.74f * pl.res[tr.e[i].id]) * m * (0.55f + 0.45f * (float)tr.e[i].r * (1.0f / 255.0f));
        k = tr.y0 - tr.e[i].y;
        bloom(tr.e[i].x + tr.row[k < 0 ? 0 : k > 71 ? 71 : k], tr.e[i].y, 3.6f * s,
              s > 0.03f ? mix16(flat(2.9f + 2.1f * s), K_ROSE, (tr.e[i].r & 3u) == 0u ? 0.35f : 0.0f) : flat(2.0f), s > 0.55f ? K_ACC : K_GOLD);
    }
}

/* a strike hard enough puts up the birds; they ride the same wind */
static struct { float x, y, t; } birds;
static void birds_draw(void)
{
    uint32_t i;
    if (birds.t <= 0.0f)
        return;
    for (i = 0; i < 6u; i++) {
        uint32_t h = hash(pl.seed + i * 577u);
        float age = 5.0f - birds.t - (float)i * 0.11f, f;
        int32_t x, y;
        if (age < 0.0f)
            continue;
        f = age * (3.2f + (float)(h & 3u) * 0.25f) + (float)(h >> 4 & 15u) * 0.06f;
        f -= fm_floorf(f);
        x = (int32_t)(birds.x - age * (15.0f + (float)(h >> 8 & 7u)) + 0.0f) + (int32_t)(h >> 12 & 7u);
        y = (int32_t)(birds.y - 13.0f * age + 1.6f * age * age + (float)(h >> 16 & 7u));
        lp(x, y, land[0]);
        lp(x - 1, y + (f < 0.5f ? -1 : 0), land[0]);     /* wings up, wings out */
        lp(x + 1, y + (f < 0.5f ? -1 : 0), land[0]);
    }
}

/* --------------------------------------------------------------- petals --- */
#define NPETAL 56
typedef struct { float x, y, vx, vy, life, max, turn; uint16_t c; } petal_t;
static petal_t pet[NPETAL];
static uint32_t pet_i;
#ifdef PLAT_HOST
static int petals_live(void)
{
    int i, n = 0;
    for (i = 0; i < NPETAL; i++)
        n += pet[i].life > 0.0f;
    return n;
}
#endif
static void petal_new(float x, float y, float force, uint16_t c, float life)
{
    petal_t *p = &pet[pet_i++ % NPETAL];
    p->x = x;
    p->y = y;
    p->vx = (urnd() - 0.5f) * 40.0f * force;
    p->vy = -(0.3f + urnd()) * 34.0f * force;
    p->life = p->max = life * (0.6f + 0.4f * urnd());
    p->turn = urnd();
    p->c = c;
}
/* Where a note stands. The keys you have under your fingers stand in front. What is played beyond them, from a full
 * piano, stands further back, row behind row: across the bank, in the shallows, on the far shore; the lower to the left,
 * the higher to the right, each row set between the one before */
typedef struct { float x, y, h, s; uint32_t row; } spot_t;
static spot_t spot(int note)
{
    static const float Y[5] = {65.0f, 60.0f, 54.0f, 49.0f, 46.5f}, S[5] = {1.0f, 0.70f, 0.50f, 0.36f, 0.27f};
    int rel = note - (53 + 12 * set.octave), k = rel < 0 ? -rel - 1 : rel - 27;
    spot_t o;
    o.row = 0;
    if (rel >= 0 && rel < 27)
        o.x = 5.0f + 4.1f * (float)rel;
    else {
        o.row = 1u + (uint32_t)k / 13u;
        o.row = o.row > 4u ? 4u : o.row;
        o.x = (float)(k % 13) * 4.2f + (o.row & 1u ? 0.0f : 2.0f);
        o.x = rel < 0 ? 57.0f - o.x : 63.0f + o.x;
    }
    o.y = Y[o.row];
    o.s = S[o.row];
    o.h = (rel < 0 ? 50.0f : rel > 26 ? 33.0f : 50.0f - 0.65f * (float)rel) * o.s;
    return o;
}

#include "visitors.inc"

/* what the hands and the ostinato have just plucked */
static struct { float x, y, t; uint16_t c; } rip[10];
static uint32_t rip_i, pluck_was[WHO_N];
static struct { float x, y, vx, vy, tx, ty, flap; } fly[2];      /* two butterflies, the two hands */
static float pad_r[NSTEP], pulse, drone_lit;
static void ripple(float x, float y, uint16_t c)
{
    rip[rip_i % 10u].x = x;
    rip[rip_i % 10u].y = y;
    rip[rip_i % 10u].t = 0.001f;
    rip[rip_i++ % 10u].c = c;
}
static void pad_at(uint32_t i, float *x, float *y)
{
    float a = 0.75f + (float)i / (float)(eng_seq.len ? eng_seq.len : 1u);
    *x = 60.0f + 47.0f * pad_r[i] * fm_sin_turns(a + 0.25f);
    *y = 36.0f + 25.0f * pad_r[i] * fm_sin_turns(a);
}
/* the harp the hands play: string i of n, its foot and its head. FAN opens it to one side */
static void harp(float i, float n, float *x0, float *x1, float *y1)
{
    float f = (ui.at[P_FAN - P_HAND] - 64.0f) / 63.0f, af = fm_fabsf(f), sp = fm_minf(9.0f, 80.0f / fm_maxf(n, 1.0f)), k = i - 0.5f * (n - 1.0f);
    *x0 = 60.0f + k * sp * (1.0f - 0.72f * af) - 10.0f * f;
    *x1 = 60.0f + k * sp * (1.0f + 0.45f * af) + 9.0f * f;
    *y1 = 10.0f + 9.0f * (n > 1.0f ? i / (n - 1.0f) : 0.5f) + 0.10f * af * k * k * sp * 0.2f;
}
static uint32_t harp_notes(uint8_t *t)       /* the strings on it: the keys held, over the octaves of SPAN */
{
    uint8_t h[16];
    uint32_t n = eng_held(h), o = 1u + eng_p[P_AOCT] % 4u, i, m = 0;
    for (i = 0; i < n * o && m < 12u; i++)
        t[m++] = (uint8_t)(h[i % n] + 12u * (i / n));
    return m;
}

static float hand_boil, hand_swell;
static void hand_live(float dt)              /* the handwriting: it moves only as the sound does */
{
    uint32_t n;
    float g = eng_glitch(&n);
    static uint32_t page_was = 99u, sheet;
    if (ui.page != page_was) {               /* each time a page is opened its words are written anew */
        page_was = ui.page;
        sheet = sheet * 1664525u + 1013904223u + plat_ms();
    }
    hand_boil += dt * (2.5f + 4.0f * pl.out);            /* a soft wobble, as in a drawn film; livelier while it sounds */
    if (hand_boil >= 256.0f)
        hand_boil -= 256.0f;
    hand_swell -= hand_swell * fm_minf(1.0f, dt * 6.0f);
    hw.seed = pl.seed ^ sheet;
    hw.boil = (uint8_t)(uint32_t)hand_boil;
    hw.swell = (uint8_t)(hand_swell * 9.0f);
    hw.sway = (int8_t)(3 * settle(hw.sway / 3, fm_clampf(pl.wind * 3.0f, -13.0f, 13.0f)));
    hw.wild = (uint8_t)(23.0f + (float)eng_p[P_FRAY] * 0.05f + 10.0f * g);
}
static float over_page(void)                 /* how far past safe the furthest of this page's four is */
{
    uint32_t i;
    float o = 0.0f;
    for (i = 0; i < 4u; i++) {
        uint32_t k = PAGE[ui.page].k[i];
        k = k == V_RG ? (uint32_t)P_RG0 + ui.res : k == V_DEC12 ? (uint32_t)P_DEC1 : k;
        if (k < P_N && PD[k].max == PMAX)
            o = fm_maxf(o, over_of(eng_p[k]));
    }
    return o;
}
static float focus(uint32_t now)             /* the light on the knob you turned: 2.2 s, then it fades out over 1.2 */
{
    uint32_t a = now - ui.focus_t;
    return !ui.focus_t || a > 3400u ? 0.0f : a < 2200u ? 1.0f : (float)(3400u - a) * (1.0f / 1200.0f);
}

static float harp_n = 7.0f;                  /* the strings on the harp, eased: it makes room for a new one */
static float sway_h[NRES][16];               /* what the LFO did to each blossom, the last 16 pictures: it runs up the stem as a wave */
static uint32_t sway_i;
static void live(float dt)                   /* everything that moves, moved by what the engine reports */
{
    uint32_t i, k;
    eng_view_t v;
    float ch = eng_meter(M_CHORUS) * 90.0f, noise = fm_minf(1.0f, ((float)eng_p[P_BLEND] + 0.7f * (float)eng_p[P_HAND]) / 127.0f);
    uint32_t seed = hash(set.preset * 77u + 5u) ^ ui.seed;
    uint16_t c = mix16(ramp[5], K_ROSE, noise);          /* click pale, noise deep */
    if (pl.seed != seed)
        place(seed);
    weather_live(dt);
    look(dt);
    pl.season += ((float)eng_p[P_MATTER] - pl.season) * fm_minf(1.0f, dt * 5.0f);
    seasons();
    {
        uint8_t t[12];
        uint32_t m = harp_notes(t);
        if (m)
            harp_n += ((float)m - harp_n) * fm_minf(1.0f, dt * 7.0f);
    }
    pl.tide_f += (1.5f + 1.9f * eng_lfo() * pl.lfo_in - pl.tide_f) * fm_minf(1.0f, dt * 1.4f);          /* the LFO is the tide; a fast one only stirs it */
    pl.tide = clamp(settle(pl.tide, pl.tide_f), 0, 3);
    pl.storm += (fm_clampf(((float)eng_p[P_WIND] - 80.0f) * (1.0f / 47.0f), 0.0f, 1.0f) - pl.storm) * fm_minf(1.0f, dt * 1.5f);
    {
        uint32_t n;
        float g = eng_glitch(&n);
        pl.flash = pl.storm > 0.2f && g > 0.8f ? pl.storm : fm_maxf(0.0f, pl.flash - dt * 5.0f);       /* what tears in a storm is lightning */
    }
    pl.pond += ((eng_playing() ? 1.0f : 0.0f) - pl.pond) * fm_minf(1.0f, dt * (eng_playing() ? 1.6f : 0.7f));
    visits(dt);
    sway_i++;
    for (i = 0; i < NRES; i++)
        sway_h[i][sway_i & 15u] = eng_lfo_of(2u + i) * ((float)eng_p[P_RL0 + i] - 64.0f) * (1.0f / 63.0f);
    ease(&pl.out, bright(eng_meter(M_OUT)), dt);
    ease(&pl.fog, bright(eng_meter(M_REVERB) * 1.5f), dt);
    for (i = 0; i < NRES; i++)
        ease(&pl.res[i], bright(eng_res_level(i) * 2.0f), dt);
    pl.lfo_in += ((eng_meter(M_OUT) > 0.002f ? 1.0f : 0.0f) - pl.lfo_in) * fm_minf(1.0f, dt * 1.6f);      /* it lets go slowly */
    {
        float to = 3.4f * eng_wind() + eng_lfo() * (0.2f + (float)eng_p[P_VIB] * 0.008f) * pl.lfo_in;
        spring(&pl.wind, &pl.wind_v, to, 5.5f, 0.55f, dt);           /* grass and stems: light */
        spring(&pl.bend, &pl.bend_v, to, 2.6f, 0.60f, dt);           /* the trunk: heavy */
        spring(&pl.whip, &pl.whip_v, pl.bend, 4.2f, 0.45f, dt);      /* the crown goes after it, and a little past */
    }
    pl.ripple += dt * (0.5f * pl.out + 1.6f * bright(eng_meter(M_CHORUS) * 4.0f) + 0.10f * fm_fabsf(pl.wind));
    pl.ripple -= fm_floorf(pl.ripple);
    birds.t = fm_maxf(0.0f, birds.t - dt);
    pl.drift += dt * 9.0f * (pl.wind + fm_minf(1.0f, eng_meter(M_REVERB) * 8.0f));
    if (pl.drift > 12800.0f || pl.drift < 0.0f)
        pl.drift = pl.drift < 0.0f ? pl.drift + 12800.0f : pl.drift - 12800.0f;
    for (i = 0; i < NVOICE; i++) {
        float x, y, to, life;
        spot_t o;
        eng_view(i, &v);
        to = v.note < 0 ? 0.0f : 0.25f + 0.75f * bright(v.lvl);
        pl.grow[i] += (to - pl.grow[i]) * fm_minf(1.0f, dt * (to > pl.grow[i] ? 22.0f : 5.0f));     /* up at a touch; it sinks as it fades */
        if (v.note < 0)
            continue;
        o = spot(v.root);
        x = o.x;
        y = o.y - o.h * map_pos(eng_p[P_POS]);
        life = 0.5f + fm_minf(3.0f, 0.4f * map_decay(eng_p[P_DEC1]));
        if (v.trig != ui.last_trig[i]) {     /* struck: as many as the velocity */
            ui.last_trig[i] = v.trig;
            hand_swell = fm_maxf(hand_swell, (float)v.vel / 127.0f);
            pl.lastx = x;
            visit_stroke((float)v.vel / 127.0f);
            glim[glim_i & 3u].t = 0.0f;
            glim[glim_i & 3u].v = (float)v.vel / 127.0f;
            glim[glim_i & 3u].id = (uint8_t)glim_i;
            glim[glim_i++ & 3u].on = 1;
            ui_rng ^= plat_ms() * 40503u;                    /* no two evenings the same */
            if (v.vel >= 105 && birds.t <= 0.0f) {
                birds.x = 98.0f;
                birds.y = 34.0f;
                birds.t = 5.0f;
            }
            for (k = 0; k < 1u + (uint32_t)(o.s * (float)(1u + v.vel / 12u)); k++)
                petal_new(x, y, (0.35f + (float)v.vel / 127.0f) * (0.3f + 0.7f * o.s), c, life * (0.4f + 0.6f * o.s));
        }
        if (v.exc > 0.002f && (v.tenv > 0.02f || v.bow > 0.01f) && urnd() < bright(v.exc) * dt * 18.0f * noise)
            petal_new(x, y, 0.4f + bright(v.exc) * 0.4f, c, life);       /* bowed: a stream, as strong as the bow */
        pl.stroke += dt * v.bow * 0.35f;
    }
    pl.stroke -= fm_floorf(pl.stroke);
    for (i = 0; i < 10u; i++)
        if (rip[i].t > 0.0f && (rip[i].t += dt) > 1.1f)
            rip[i].t = 0.0f;
    pulse = fm_maxf(0.0f, pulse - dt * 2.2f);
    drone_lit = fm_maxf(0.0f, drone_lit - dt * 1.6f);
    for (i = 0; i < NSTEP; i++) {            /* what has drifted floats out or in */
        float to = 1.0f + fm_clampf((float)eng_mut(i) * 0.03f, -0.22f, 0.22f);
        pad_r[i] += (to - pad_r[i]) * fm_minf(1.0f, dt * 2.5f);
    }
    for (i = 0; i < WHO_N; i++) {
        int note;
        uint32_t n = eng_pluck(i, &note);
        float x0, x1, y1;
        if (n == pluck_was[i])
            continue;
        pluck_was[i] = n;
        if (i == WHO_OST && eng_step() >= 0) {
            pad_at((uint32_t)eng_step(), &x0, &y1);
            ripple(x0, y1, note % 12 == eng_root() % 12 ? K_GOLD : ramp[5]);
            fly[0].tx = x0;
            fly[0].ty = y1 - 7.0f;
            if (note % 12 == eng_root() % 12)
                pulse = 1.0f;
        } else if (i == WHO_DRONE)
            drone_lit = 1.0f;
        else if (i < 2u) {
            uint8_t t[12];
            uint32_t m = harp_notes(t);
            for (k = 0; k + 1u < m && t[k] < note; k++) {}
            harp((float)k, harp_n, &x0, &x1, &y1);
            x0 += (x1 - x0) * (i ? 0.62f : 0.38f);
            y1 = 64.0f - (64.0f - y1) * (i ? 0.62f : 0.38f);
            if (rip[(rip_i + 9u) % 10u].t == 0.0f || rip[(rip_i + 9u) % 10u].t > 0.07f)      /* a quick stroke is one movement, not five */
                ripple(x0, y1, i ? K_ACC : K_GOLD);
            fly[i].tx += (x0 - fly[i].tx) * 0.7f;
            fly[i].ty += (y1 - 1.0f - fly[i].ty) * 0.7f;
        }
    }
    for (i = 0; i < 2u; i++) {
        spring(&fly[i].x, &fly[i].vx, fly[i].tx, 6.5f, 0.90f, dt * 0.5f);
        spring(&fly[i].x, &fly[i].vx, fly[i].tx, 6.5f, 0.90f, dt * 0.5f);
        spring(&fly[i].y, &fly[i].vy, fly[i].ty, 6.5f, 0.90f, dt * 0.5f);
        spring(&fly[i].y, &fly[i].vy, fly[i].ty, 6.5f, 0.90f, dt * 0.5f);
        fly[i].flap += dt * (0.4f + 0.10f * (fm_fabsf(fly[i].vx) + fm_fabsf(fly[i].vy)));        /* it beats its wings to get there */
        fly[i].flap -= fm_floorf(fly[i].flap);
    }
    for (i = 0; i < NPETAL; i++) {
        petal_t *p = &pet[i];
        if (p->life <= 0.0f)
            continue;
        p->life -= dt;
        p->vy += (9.0f - p->vy) * fm_minf(1.0f, 2.2f * dt);
        p->vx += (pl.wind * 9.0f + (urnd() - 0.5f) * ch - p->vx) * fm_minf(1.0f, 2.0f * dt);
        p->x += p->vx * dt;
        p->y += p->vy * dt;
        p->turn += dt * (0.6f + fm_fabsf(p->vx) * 0.04f);
        if (p->turn >= 1.0f)
            p->turn -= fm_floorf(p->turn);
        if (p->y > (float)LH || p->x < -3.0f || p->x > (float)LW)
            p->life = 0.0f;
    }
}
static void rings_draw(float flatness)
{
    uint32_t i, k;
    for (i = 0; i < 10u; i++)
        if (rip[i].t > 0.0f) {
            float r = 2.0f + 15.0f * rip[i].t;
            int32_t a = (int32_t)(9.0f * (1.0f - rip[i].t / 1.1f));
            for (k = 0; k < 40u; k++)
                lpd((int32_t)(rip[i].x + r * fm_sin_turns((float)k * 0.025f) + 0.5f), (int32_t)(rip[i].y + r * flatness * fm_sin_turns((float)k * 0.025f + 0.25f) + 0.5f), rip[i].c, a);
        }
}
static void butterfly(uint32_t i, uint16_t c)
{
    static const int8_t OPEN[8][2] = {{1, 0}, {1, -1}, {2, -1}, {2, -2}, {3, -2}, {3, -1}, {1, 1}, {2, 1}}, SHUT[6][2] = {{1, -1}, {1, -2}, {1, -3}, {2, -2}, {2, -3}, {1, 0}};
    int32_t x = (int32_t)(fly[i].x + 0.5f), y = (int32_t)(fly[i].y + 0.5f), k;
    uint16_t e = mix16(c, K_PALE, 0.6f);
    if (fly[i].flap < 0.5f)
        for (k = 0; k < 8; k++) {
            lp(x + OPEN[k][0], y + OPEN[k][1], k > 2 && k < 6 ? e : c);
            lp(x - OPEN[k][0], y + OPEN[k][1], k > 2 && k < 6 ? e : c);
        }
    else
        for (k = 0; k < 6; k++)
            lp(x + SHUT[k][0], y + SHUT[k][1], k > 2 ? e : c);
    lp(x, y - 1, land[0]);
    lp(x, y, land[0]);
    lp(x, y + 1, land[0]);
}
static void petals_draw(void)
{
    uint32_t i;
    for (i = 0; i < NPETAL; i++)
        if (pet[i].life > 0.0f) {
            const petal_t *p = &pet[i];
            int32_t x = (int32_t)p->x, y = (int32_t)p->y, a = 2 + (int32_t)(24.0f * p->life / p->max);
            lpd(x, y, p->c, a);
            if ((int32_t)(p->turn * 4.0f) & 1)
                lpd(x + 1, y, p->c, a);
            else
                lpd(x, y + 1, p->c, a);
        }
}
/* ------------------------------------------------------------- strings --- */
#define SPTS 61u
static float shape[SPTS];
static float shape_get(uint32_t v, uint32_t s, uint32_t n, float h)  /* its form now, and the scale that shows quiet ones too */
{
    float pk = 0.0f, a;
    uint32_t i;
    eng_shape(v, s, shape, n);
    for (i = 0; i < n; i++)
        pk = fm_maxf(pk, fm_fabsf(shape[i]));
    if (pk <= 1e-5f)
        return 0.0f;
    a = h * bright(pk * 0.7f);
    return a * a / (a + 1.2f) / pk;          /* what is under a fat pixel lies still, it would only flicker */
}
static float pk_last;
static void string_draw(uint32_t v, uint32_t s, float y, float h, uint16_t c)       /* lying, over the page */
{
    float g = shape_get(v, s, SPTS, h), py = 0.0f;
    uint32_t i;
    pk_last = g;
    for (i = 0; i < SPTS; i++) {
        float yy = y - shape[i] * g;
        if (i)
            lline(3.0f + 1.9f * (float)i, py, 4.9f + 1.9f * (float)i, yy, c);
        py = yy;
    }
}
static uint32_t loudest(eng_view_t *o)       /* the voice to look at: the newest one still held, else the loudest */
{
    uint32_t i, best = 0;
    float q = -1.0f;
    eng_view_t v;
    for (i = 0; i < NVOICE; i++) {
        float s;
        eng_view(i, &v);
        if (v.note < 0)
            continue;
        s = v.lvl + (v.gate ? 10.0f + (float)(v.trig & 0xFFFFu) : 0.0f);
        if (s > q) {
            q = s;
            best = i;
        }
    }
    eng_view(best, o);
    return best;
}


#define STN 27u
static void stem(uint32_t i, const eng_view_t *v)        /* a string standing at its key: rooted, leaning in the wind */
{
    static const float AIR[5] = {0.0f, 0.22f, 0.38f, 0.50f, 0.60f};      /* the further, the more of the air's own colour */
    spot_t o = spot(v->root);                /* rooted where it was plucked; bent to another note, its head goes there */
    float over = fm_clampf(((float)v->pitch - (float)v->root) * 4.1f, -46.0f, 46.0f) * o.s, x0 = o.x, H = o.h * pl.grow[i] - fm_fabsf(over) * 0.22f, air = AIR[o.row], m = (float)eng_p[P_MIX] / 127.0f, l = bright(v->lvl);
    float lean = o.s * (pl.wind * 2.2f + ((float)(hash(pl.seed + (uint32_t)v->note) & 255u) - 128.0f) * 0.035f), px = 0, py = 0, x = 0, y = 0;
    static float form[NVOICE][2][STN];       /* half the last picture's form, so the eye can follow it */
    uint32_t s, j, at = (uint32_t)(map_pos(eng_p[P_POS]) * (float)(STN - 1u) + 0.5f);
    for (s = 2; s-- > 0u;) {
        float w = s ? fm_minf(1.0f, 2.0f * m) : fm_minf(1.0f, 2.0f - 2.0f * m), g;
        uint16_t c = s ? mix16(flat(1.4f), K_BLUE, (0.25f + 0.75f * l) * w) : mix16(flat(1.6f), v->torn ? K_ROSE : ramp[5], (0.3f + 0.7f * l));
        if ((w < 0.04f || o.row > 2u) && s)
            continue;
        if (o.row)
            c = mix16(c, hillf[4], air);
        g = shape_get(i, s, STN, 7.0f * w * o.s);
        for (j = 0; j < STN; j++) {
            float t = (float)j / (float)(STN - 1u);
            form[i][s][j] += (shape[j] * g - form[i][s][j]) * 0.6f;
            x = x0 + lean * t * t + over * t * t * (1.6f - 0.6f * t) + form[i][s][j];
            y = o.y - H * t;
            if (j)
                lline(px, py, x, y, c);
            if (!s && !o.row && (j == 8u || j == 14u || j == 19u) && H > 14.0f) {      /* leaves */
                int32_t d = j == 14u ? -1 : 1;
                lp((int32_t)x + d, (int32_t)y, K_LEAF);
                lp((int32_t)x + 2 * d, (int32_t)y - 1, K_LEAF);
                lp((int32_t)x + 3 * d, (int32_t)y - 1, shade(land, 3.0f));
            }
            if (!s && j == at && v->bow > 0.01f) {       /* the bow, drawn over it to and fro as it plays */
                float q = pl.stroke < 0.5f ? 4.0f * pl.stroke - 1.0f : 3.0f - 4.0f * pl.stroke, b = (5.0f + 9.0f * v->bow) * o.s;
                lline(x - b + q * b * 0.7f, y + o.s, x + b + q * b * 0.7f, y - o.s, mix16(K_GOLD, hillf[4], air));
            }
            px = x;
            py = y;
        }
    }
    bloom((int32_t)(x + 0.5f), (int32_t)(y + 0.5f), (0.7f + 3.2f * l * l) * o.s, mix16(v->torn ? K_ROSE : flat(3.2f + 1.8f * l), hillf[4], air * 0.6f), l > 0.7f ? K_ACC : K_GOLD);
    if (o.row > 1u && o.row < 4u)            /* it stands in the lake: its light under it */
        for (j = 1; j < 6u; j++)
            lpd((int32_t)(x0 + 0.5f) + (j & 1u ? 0 : (int32_t)(fm_sin_turns(pl.ripple + (float)j * 0.3f) * 1.5f)), (int32_t)o.y + (int32_t)j, flat(3.5f), (int32_t)(12.0f * l) - (int32_t)j);
}
static void glow_under(const eng_view_t *v)              /* its light on the ground */
{
    spot_t o = spot(v->root);
    int32_t x0 = (int32_t)o.x, l = (int32_t)(15.0f * bright(v->lvl)), x, y;
    if (o.row > 1u)
        return;
    for (y = -2; y <= 3; y++)
        for (x = -9; x <= 9; x++)
            lpd(x0 + x, (int32_t)o.y + y, mix16(land[2], K_ACC, 0.45f), l - (x < 0 ? -x : x) - 3 * (y < 0 ? -y : y));
}

/* ---------------------------------------------------------------- views --- */
static void pool(void)                       /* the ostinato's pond as it lies in the dunes: it fills when the phrase begins */
{
    int32_t x, y, cx = 36, cy = 62;
    float p = pl.pond, px, py, rx = 27.0f * p, ry = 5.2f * p;
    uint32_t i, n = eng_seq.len, start, len;
    int st = eng_step(), root = eng_root();
    if (p < 0.06f)
        return;
    n = n < 1u || n > NSTEP ? NSTEP : n;
    eng_cell(&start, &len);
    for (y = cy - 7; y < LH; y++)
        for (x = cx - 32; x <= cx + 32; x++) {
            float dx = (float)(x - cx) / (rx + 3.0f), dy = (float)(y - cy) / (ry + 1.3f), q = dx * dx + dy * dy, w;
            if (q >= 1.0f || (uint32_t)x >= LW)
                continue;
            dx = (float)(x - cx) / rx;
            dy = (float)(y - cy) / ry;
            w = dx * dx + dy * dy;
            if (w >= 1.0f) {                 /* its sandy rim */
                lx[y][x] = tone(beachf, y < cy ? 380 : 560, x, y);
                continue;
            }
            lx[y][x] = tone(hillf, 235 + (int32_t)((200.0f + 160.0f * pl.out) * (1.0f - w * 0.6f)) + (pl.ns[(x * 2 + (int32_t)pl.drift + y * 23) & 127] >> 1), x, y);      /* the evening lies in it */
            if (x > pl.sx - 5 && x < pl.sx + 5 && (y & 1) && vc(x, y) < 90 + (int32_t)(120.0f * pl.out))
                lx[y][x] = K_SUN;
        }
    if (p < 0.7f)
        return;
    for (i = 0; i < 2u; i++) {               /* the koi */
        static float at;
        float a = at + (float)i * 0.45f;
        at += st >= 0 ? 0.0022f : 0.0006f;
        at -= fm_floorf(at);
        for (x = 0; x < 4; x++)
            lp(cx + (int32_t)(rx * 0.5f * fm_sin_turns(a - (float)x * 0.012f + 0.25f + 1.0f)), cy + (int32_t)(ry * 0.45f * fm_sin_turns(a - (float)x * 0.012f + 1.0f) + 0.5f), x == 1 ? K_PALE : mix16(K_GOLD, K_ROSE, 0.45f));
    }
    for (i = 0; i < n; i++) {
        const step_t *s = &eng_seq.step[i];
        int here = (int)i == st, in = (i + n - start) % n < len;
        uint16_t c = mix16(K_LEAF, land[2], here ? 0.0f : in ? 0.35f : 0.75f);
        pad_at(i, &px, &py);
        x = cx + (int32_t)((px - 60.0f) * 0.47f);
        y = cy + (int32_t)((py - 36.0f) * 0.155f + 0.5f);
        lrect(x - 1, y, 4, 1, c);
        if (!s->note[0])
            continue;
        c = mix16(K_ROSE, ramp[5], fm_clampf((float)(s->note[0] - root + 4) / 28.0f, 0.0f, 1.0f));
        if (here) {
            bloom(x, y - 2, 1.6f + 1.4f * (float)s->vel / 127.0f, c, K_GOLD);
            for (int32_t k = -5; k <= 5; k++)
                lpd(x + k, y + 1, ramp[5], 9 - (k < 0 ? -k : k));
        } else
            lp(x, y - 1, in ? c : mix16(c, land[2], 0.5f));
    }
}
static void weather(void)                    /* WIND: from GUSTY on it carries sand, in a STORM rain */
{
    uint32_t i, n = (uint32_t)(fm_clampf(((float)eng_p[P_WIND] - 50.0f) * 0.4f, 0.0f, 22.0f) * (0.4f + 0.6f * fm_minf(1.0f, fm_fabsf(pl.wind))));
    static float fall;
    int32_t x, y, k, d = pl.wind < 0.0f ? -1 : 1;
    for (i = 0; i < n; i++) {
        uint32_t h = hash(i * 1231u + 7u);
        x = (int32_t)((h & 127u) + 1280u + (uint32_t)(pl.drift * (5.0f + (float)(h >> 7 & 3u)))) % 128;
        y = 52 + (int32_t)(h >> 10 & 15u);
        for (k = 0; k < 4; k++)
            lpd(x - d * k, y, sandf[8], 9 - 2 * k);
    }
    if (pl.storm < 0.08f)
        return;
    fall += 0.075f;
    fall -= fm_floorf(fall);
    for (i = 0; i < (uint32_t)(54.0f * pl.storm); i++) {
        uint32_t h = hash(i * 7919u + 3u);
        float q = (float)(h >> 8 & 255u) * (1.0f / 256.0f) + fall * (float)(1u + (h & 1u)), slant = pl.wind * 0.35f + 0.4f;
        q -= fm_floorf(q);
        y = (int32_t)(q * 74.0f) - 3;
        x = (int32_t)((float)(h >> 16 & 127u) + slant * (float)y);
        for (k = 0; k < 4; k++)
            lpd(x + (int32_t)(slant * (float)k), y + k, ramp[4], 8);
    }
    if (pl.flash > 0.25f) {                  /* and what FRAY tears is lightning */
        uint32_t t;
        float bx, by = 0.0f;
        eng_glitch(&t);
        bx = 30.0f + (float)(hash(t) % 70u);
        for (i = 0; i < 9u; i++) {
            uint32_t h = hash(t * 31u + i);
            float nx = bx + (float)(h & 7u) - 3.5f;
            lline(bx, by, nx, by + 5.0f, K_PALE);
            if ((h >> 5 & 3u) == 0u)
                lline(nx, by + 5.0f, nx + (h & 1u ? 6.0f : -6.0f), by + 9.0f, ramp[4]);
            bx = nx;
            by += 5.0f;
        }
    }
}
/* the strings that are free, when there are only so many: bare stalks between the ones that sound */
static void stalks(void)
{
    uint32_t i, n = eng_p[P_NSTR] >= FREE_STR ? 0u : eng_p[P_NSTR] + 1u, j;
    eng_view_t v;
    for (i = 0; i < n; i++) {
        float x = 60.0f + ((float)i - 0.5f * (float)(n - 1u)) * fm_minf(16.0f, 84.0f / (float)n), px = x, py = 66.0f, h = 34.0f + (float)(hash(pl.seed + i * 91u) & 7u);
        eng_view(i, &v);
        if (v.note >= 0) {
            for (j = 0; j + 1u < v.nk; j++) {                /* fingers still down behind the one that sounds: a bud waits there */
                spot_t o = spot(v.hk[j]);
                bloom((int32_t)o.x, (int32_t)o.y - 2, 0.9f, K_LEAF, K_ACC);
            }
            continue;
        }
        for (j = 1; j < 9u; j++) {
            float t = (float)j / 8.0f, nx = x + (pl.wind * 2.2f + ((float)(i & 1u) - 0.5f) * 3.0f) * t * t, ny = 66.0f - h * t;
            lline(px, py, nx, ny, mix16(shade(land, 2.6f), K_HELM, 0.5f * t));
            px = nx;
            py = ny;
        }
        lp((int32_t)(px + 0.5f), (int32_t)py - 1, K_HELM);
        lp((int32_t)(px + 0.5f), (int32_t)py - 2, mix16(K_HELM, K_ROSE, 0.5f));
    }
}
static void strokes(void)                    /* HAND at BOW: long strokes of light drawn over the sky */
{
    int32_t i, x;
    float b = fm_clampf(1.0f - fm_fabsf(pl.hand - 0.70f) * 3.6f, 0.0f, 1.0f);
    for (i = 0; b > 0.05f && i < 5; i++) {
        uint32_t h = hash(pl.seed + (uint32_t)i * 59u);
        int32_t x0 = (int32_t)(h & 63u) - 10, len = 46 + (int32_t)(h >> 6 & 31u);
        for (x = 0; x < len; x++) {
            float t = (float)x / (float)len;
            int32_t y = pl.hz - 41 + i * 6 + (int32_t)(3.0f * fm_sin_turns(0.5f * t + (float)(h >> 12 & 3u) * 0.05f) + pl.wind * 0.6f * t), X = x0 + x - cam.p;
            if ((uint32_t)X < LW && y < pl.far[X] && y < pl.back[X])
                lpd(X, y, mix16(ramp[4], K_SUN, 0.5f), (int32_t)(b * (6.0f + 8.0f * pl.out) * 4.0f * t * (1.0f - t)));
        }
    }
}
static void seeds(void)                      /* HAND at BREATH: down of thistles and dandelions on the air */
{
    uint32_t i, n = (uint32_t)(30.0f * fm_clampf((pl.hand - 0.80f) * 5.0f, 0.0f, 1.0f));
    for (i = 0; i < n; i++) {
        uint32_t h = hash(pl.seed ^ (i * 1733u + 1u));
        float t = pl.clock * (0.020f + (float)(h & 7u) * 0.004f) + (float)(h >> 3 & 255u) * (1.0f / 256.0f);
        int32_t x, y;
        t -= fm_floorf(t);
        x = (int32_t)(t * 136.0f) - 8;
        y = 14 + (int32_t)(h >> 12 & 31u) + (int32_t)(5.0f * fm_sin_turns(t * 2.0f + (float)(h >> 18 & 7u) * 0.125f) - 8.0f * t * pl.out);
        lp(x, y, K_PALE);
        lpd(x - 1, y - 1, K_PALE, 9); lpd(x + 1, y - 1, K_PALE, 9); lpd(x, y - 2, K_PALE, 6);
        lp(x, y + 1, mix16(K_HELM, land[2], 0.5f));
    }
}
static void dusk(void)                       /* the same place with the light turned down, behind words */
{
    int32_t x, y;
    uint16_t n = (uint16_t)(K_NIGHT >> 1 & 0x7BEFu);
    for (y = 0; y < LH; y++)
        for (x = 0; x < LW; x++)
            lx[y][x] = (uint16_t)((lx[y][x] >> 2 & 0x39E7u) + n);
}
#define TREE_X 94
static void the_tree(void) { tree(TREE_X - cam.p, clamp(pl.near[clamp(TREE_X - cam.p, 0, LW - 1)] + 1, 0, 69), 1.0f + 0.42f * cam.near, 0.9f + 1.3f * cam.near); }
static void scene(int whole)                 /* whole: with all that stands in front, which only HOME has room for */
{
    uint32_t i, r;
    uint8_t held_now[16];
    eng_view_t v;
    int home = whole && fm_fabsf(cam.pan) + fm_fabsf(cam.hz - 47.0f) + fm_fabsf(cam.bank) < 6.0f;
    sky(1);
    swells();
    coast();
    stars();
    strokes();
    birds_draw();
    shimmer();
    visitors_far();
    if (home)
        for (r = 4; r > 0u; r--)             /* the far ones first */
            for (i = 0; i < NVOICE; i++) {
                eng_view(i, &v);
                if (v.note >= 0 && spot(v.root).row == r)
                    stem(i, &v);
            }
    mist(10);                                /* behind the tree, */
    if (cam.bank < 7.0f && cam.bank > -6.0f && cam.e[0] < 0.5f && PAGE[ui.page].k[0] != V_RES)
        the_tree();
    if (pl.mist > 0.35f)
        mist(5);                             /* and when there is much, before it too */
    if (!whole)
        return;
    if (home) {
        pool();
        visitors_near();
        stalks();
        for (i = 0; i < NVOICE; i++) {
            eng_view(i, &v);
            if (v.note >= 0)
                glow_under(&v);
        }
        for (i = 0; i < NVOICE; i++) {
            eng_view(i, &v);
            if (v.note >= 0 && !spot(v.root).row)
                stem(i, &v);
        }
    }
    grass();
    buckthorn(107 + (int32_t)(hash(pl.seed + 21u) % 5u) - cam.p, 69);
    if (home && eng_p[P_AMODE] && eng_held(held_now)) {      /* the hands are at it: their butterflies are here too */
        butterfly(0, K_GOLD);
        if (eng_p[P_WEAVE] >= 5u)
            butterfly(1, K_ACC);
    }
    seeds();
    weather();
}
static void view_play(void) { scene(1); }

/* ---- nearer by */
static void sanderling(int32_t x, int32_t y, int run)       /* a small wader; it runs ahead of every wave */
{
    static const int8_t B[13][2] = {{-2, -4}, {-1, -5}, {0, -5}, {-1, -4}, {0, -4}, {1, -4}, {0, -3}, {1, -3}, {2, -3}, {3, -3}, {1, -2}, {2, -2}, {0, -2}};
    int32_t i;
    for (i = 0; i < 13; i++)
        lp(x + B[i][0], y + B[i][1], i > 9 ? K_PALE : i == 0 ? land[0] : mix16(beachf[2], land[0], 0.5f));
    lp(x - 3, y - 4, land[0]);
    lp(x + (run ? 0 : 1), y - 1, land[0]);
    lp(x + (run ? 2 : 1), y - 1, land[0]);
    lp(x + (run ? -1 : 1), y, land[0]);
    lp(x + (run ? 3 : 1), y, land[0]);
}
static void ladybird(int32_t x, int32_t y)
{
    lrect(x - 1, y - 1, 3, 2, K_ROSE);
    lp(x, y - 2, K_ROSE);
    lp(x - 2, y, land[0]);
    lp(x, y - 1, land[0]);
    lp(x + 1, y, mix16(K_ROSE, land[0], 0.5f));
}
static int32_t glow_at(int32_t x, int32_t y)             /* the low sun over what is near you: from its own side, and as loud as you are */
{
    int32_t dx = x - pl.sx, d = (dx * dx + 3 * y * y) >> 4;
    return d > 520 ? 0 : (520 - d) * (70 + (int32_t)(230.0f * pl.out)) / 520;
}
/* The sand of HOME's beach, at your feet. The last touch lies in it as wind ripples: no line is drawn, the ripples bend */
static void view_touch(void)
{
    static float sm[LW], bird = 12.0f;
    uint32_t i, n = eng_touch_n < TOUCH_CAP ? eng_touch_n : TOUCH_CAP;
    float pk = 0.0f, g, noise = amt(P_BLEND), lvl;
    int32_t x, y, size = 1 + (127 - eng_p[P_NRATE]) / 40, finger = PAGE[ui.page].k[0] == P_LOCUT;
    eng_view_t v;
    loudest(&v);
    lvl = bright(v.note < 0 ? 0.0f : v.exc);
    scene(0);
    for (i = 0; i < n; i++)
        pk = fm_maxf(pk, fm_fabsf(eng_touch[i]));
    g = pk > 1e-4f ? (0.35f + 0.65f * bright(pk)) / pk : 0.0f;
    for (x = 0; x < LW; x++) {
        i = (uint32_t)(x * x) * n / (LW * LW);           /* its beginning, where most happens, takes the most room */
        pk = i < n ? eng_touch[i] * g : 0.0f;
        sm[x] += ((pk < 0.0f ? -fm_sqrtf(-pk) : fm_sqrtf(pk)) - sm[x]) * 0.4f;         /* the wind needs a moment to lay them anew */
    }
    for (y = 14; y < LH; y++) {
        float z = (float)(y - 13) * (1.0f / 57.0f), row = 13.0f * fm_sqrtf(z) + 8.0f, push = 0.5f + 2.2f * z;
        for (x = 0; x < LW; x++) {
            int32_t d = y - pl.near[x], v_, gr;
            float r;
            if (d < 0)
                continue;
            r = fm_sin_turns(row - sm[x] * push - (float)pl.ns[(x + (y >> 1)) & 127] * (0.55f / 255.0f) - (float)pl.ns[(2 * x + y * 3 + 50) & 127] * (0.12f / 255.0f));
            gr = (int32_t)(hash((uint32_t)(x / size) * 131u + (uint32_t)(y / size) * 7919u) & 127u) - 64;
            v_ = 345 + glow_at(x, y) + (int32_t)((r > 0.0f ? 165.0f * r : 115.0f) * r * (0.45f + 0.55f * z)) + (int32_t)((float)gr * (0.15f + 0.85f * noise));
            if (d < 5)                       /* wet along the water */
                v_ -= 90 - d * 14;
            lx[y][x] = tone(beachf, v_, x, y);
        }
    }
    for (x = 0; x < LW; x++) {               /* the last of a wave, running out */
        y = pl.near[x];
        lpd(x, y, rampf[9], 13);
        lpd(x, y - 1, rampf[7], 9);
    }
    if (finger) {                            /* a long blade of helm, held down where it is touched, as far as FORCE bends it; a feather lies there */
        float at = 8.0f + 104.0f * map_pos(eng_p[P_POS]), dip = 3.0f + 11.0f * amt(P_TLEVEL), px = 4.0f, py = 47.0f, yy = 0.0f;
        for (x = 6; x <= 116; x += 2) {
            float t = (float)(x - 4) / 112.0f, q = fm_fabsf((float)x - at) * (1.0f / 30.0f);
            yy = 47.0f - 44.0f * t * (1.0f - t) - 6.0f * t + dip * fm_expf(-q * q) + sm[x] * 1.5f;
            lline(px, py + 1.0f, (float)x, yy + 1.0f, mix16(land[2], K_HELM, 0.35f));
            lline(px, py, (float)x, yy, t < 0.93f ? K_HELM : mix16(K_HELM, K_SUN, 0.6f));
            px = (float)x;
            py = yy;
        }
        {
            float t = (at - 4.0f) / 112.0f;
            y = (int32_t)(46.0f - 44.0f * t * (1.0f - t) - 6.0f * t + dip);
        }
        for (i = 0; i < 12u; i++) {
            x = (int32_t)at + (int32_t)i;
            lp(x, y - (int32_t)i, K_PALE);
            if (i > 2u) {
                lp(x + 1, y - (int32_t)i, mix16(ramp[4], K_BLUE, 0.3f));
                lp(x, y - (int32_t)i - 1, ramp[4]);
                lp(x + 2, y - (int32_t)i, i > 7u ? land[1] : ramp[3]);
            }
        }
    }
    {                                        /* how loud the touch is now: it runs that far along the water, and its tracks stay */
        float to = 12.0f + 96.0f * lvl, was = bird;
        bird += (to - bird) * (to > bird ? 0.45f : 0.07f);
        for (x = 11; x < (int32_t)bird; x += 4)
            lp(x, pl.near[x] + 6 + ((x >> 2) & 1), beachf[1]);
        x = clamp((int32_t)bird, 4, LW - 5);
        sanderling(x, pl.near[x] + 6, fm_fabsf(bird - was) > 0.25f && ((int32_t)bird & 2));
    }
    helm(3, 72, 12u, 15.0f, 0.8f);
    helm(116, 72, 14u, 17.0f, 0.8f);
}
/* Two of HOME's stems, from right before them: string 1 and string 2 as they move. How high: DECAY. The moss on them: DAMP.
 * A flower at the top holds that end; with PHASE - it is open and frays */
static void view_string(void)
{
    eng_view_t v;
    uint32_t i = loudest(&v), s, j;
    static float bug = 40.0f, high[2] = {50.0f, 50.0f}, form[2][SPTS];
    int32_t k, q;
    scene(0);
    grass();
    buckthorn(107 + (int32_t)(hash(pl.seed + 21u) % 5u) - cam.p, 69);
    for (s = 0; s < 2u; s++) {
        float m = amt(P_MIX), w = s ? fm_minf(1.0f, 2.0f * m) : fm_minf(1.0f, 2.0f - 2.0f * m), l = v.note < 0 ? 0.0f : 0.25f + 0.75f * bright(v.lvl), x0 = s ? 82.0f : 36.0f, px = x0, py = 69.0f, x = x0, y = 69.0f, g = 0.0f,
              lean = pl.wind * 3.0f + (s ? 5.0f : -5.0f), b = amt(s ? P_DMP2 : P_DMP1);
        uint32_t loose = eng_p[s ? P_PHS2 : P_PHS1];
        int mine = !(PAGE[ui.page].k[0] == P_DEC1 && s) && !(PAGE[ui.page].k[0] == P_DEC2 && !s);
        uint16_t c = mix16(shade(land, 2.8f), s ? K_BLUE : ramp[5], (0.25f + 0.75f * l) * (0.35f + 0.65f * w) * (mine ? 1.0f : 0.5f));
        high[s] += (24.0f + 38.0f * amt(s ? P_DEC2 : P_DEC1) - high[s]) * 0.15f;
        if (v.note >= 0)
            g = shape_get(i, s, SPTS, 15.0f * w);
        for (j = 0; j < SPTS; j++) {
            float t = (float)j / (float)(SPTS - 1u);
            form[s][j] += ((v.note < 0 ? 0.0f : shape[j] * g) - form[s][j]) * 0.6f;
            x = x0 + lean * t * t + form[s][j];
            y = 69.0f - high[s] * t;
            for (k = 0; j > 2u && (fm_fabsf(form[s][j]) > 2.0f) && k < (int32_t)fm_fabsf(form[s][j]); k++)       /* its light, where it was a moment ago */
                lpd((int32_t)(x0 + lean * t * t) + (form[s][j] < 0.0f ? -k : k), (int32_t)y, c, 6 - 4 * k / 14);
            if (j) {
                lline(px + 1.0f, py, x + 1.0f, y, mix16(c, land[1], 0.55f));
                lline(px, py, x, y, c);
            }
            if (j == 14u || j == 25u || j == 37u) {          /* leaves */
                q = j == 25u ? -1 : 1;
                for (k = 1; k < 7; k++) {
                    lp((int32_t)x + q * k, (int32_t)y - (k > 1) - (k > 3), K_LEAF);
                    if (k > 1 && k < 6)
                        lp((int32_t)x + q * k, (int32_t)y - (k > 3), mix16(K_LEAF, land[2], 0.6f));
                }
            }
            if (t < 0.85f * b)               /* moss, from the root up */
                for (k = -2; k <= 3; k++)
                    lpd((int32_t)x + k, (int32_t)y, hash(j * 7u + (uint32_t)(k + 3)) & 3u ? mix16(K_LEAF, land[2], 0.5f) : K_LEAF, 13 - 4 * (k < 0 ? -k : k > 1 ? k - 1 : 0));
            if (j == (uint32_t)(map_pos(eng_p[P_POS]) * (float)(SPTS - 1u))) {       /* plucked here: a bee */
                q = (int32_t)x - 5;
                lrect(q, (int32_t)y, 4, 2, K_GOLD);
                lp(q + 1, (int32_t)y, land[0]); lp(q + 1, (int32_t)y + 1, land[0]); lp(q + 3, (int32_t)y, land[0]);
                lpd(q + 1, (int32_t)y - 1, K_PALE, 14); lpd(q + 2, (int32_t)y - 2, K_PALE, 14);
            }
            if (eng_p[P_PKLVL] && j == (uint32_t)bug)        /* heard here: a ladybird sits and listens */
                ladybird((int32_t)x + 4, (int32_t)y);
            px = x;
            py = y;
        }
        if (loose)
            for (j = 0; j < 4u; j++)
                lline(x, y, x - 4.0f + 2.7f * (float)j + pl.wind + 1.2f * fm_sin_turns(pl.ripple * 2.0f + (float)j * 0.3f), y - 4.0f - (float)(j & 1u) * 2.0f, mix16(c, land[1], 0.25f));
        else
            for (j = 0; j < 6u; j++)         /* petals round it */
                bloom((int32_t)(x + 0.5f) + (int32_t)(3.3f * fm_sin_turns((float)j / 6.0f)), (int32_t)y + (int32_t)(3.3f * fm_sin_turns((float)j / 6.0f + 0.25f)), 0.8f + 0.8f * l,
                      mix16(s ? K_BLUE : flat(3.4f + 1.4f * l), hillf[4], 0.75f - 0.6f * l * w), j ? mix16(s ? K_BLUE : flat(3.6f + 1.2f * l), hillf[4], 0.4f - 0.3f * l * w) : K_GOLD);
    }
    bug += ((float)(SPTS - 1u) * map_pos(eng_p[P_PKPOS]) - bug) * 0.12f;
    helm(8, 70, 0u, 18.0f, 0.95f);
    helm(58, 71, 1u, 11.0f, 0.8f);
}
static float walk_x(uint32_t i, const eng_view_t *v, uint32_t p, float now)      /* a note's way over its hill */
{
    static float at[NVOICE];
    static uint32_t trig[NVOICE];
    float wa = 2.0f + 25.0f * amt(p), xs = 109.0f - (p == P_TA ? 6.0f : 4.0f + 31.0f * amt(p + 3u)), to;
    if (trig[i] != v->trig) {
        trig[i] = v->trig;
        at[i] = 0.0f;
    }
    to = !v->gate && p != P_TA ? 104.0f : at[i] < wa * 0.96f && now < 0.98f ? wa * now : xs - 7.0f;
    at[i] += (to - at[i]) * (to > wa ? 0.035f : 0.5f);
    return 6.0f + at[i];
}
static void view_env(void)                   /* one of HOME's three rows of dunes, from nearer: it is that envelope, there and here */
{
    eng_view_t v;
    uint32_t p = PAGE[ui.page].k[0], i;
    const uint8_t *top = p == P_TA ? pl.near : p == P_SA ? pl.far : pl.back;
    int32_t x, y;
    scene(0);
    for (x = 0; x < LW; x++) {               /* the light along its edge */
        y = top[x];
        lpd(x, y, mix16(K_HELM, K_SUN, 0.5f), 13);
        lpd(x, y + 1, mix16(K_HELM, sandf[5], 0.6f), 9);
        if ((x & 3) == 0 && (hash(pl.seed + (uint32_t)x * 71u) & 3u) != 0u) {
            lp(x, y - 1, K_HELM);
            lpd(x + (pl.wind > 0.8f ? 1 : pl.wind < -0.8f ? -1 : 0), y - 2, K_HELM, 10);
        }
    }
    if (p == P_TA)
        for (x = 0; x < 6; x++)              /* helm on the bank */
            helm(8 + x * 20, 71, (uint32_t)x, 9.0f + (float)(x & 1) * 5.0f, 0.75f);
    for (i = 0; i < NVOICE; i++) {           /* every note goes over it: up, along, and away when its key is let go */
        float now;
        eng_view(i, &v);
        if (v.note < 0)
            continue;
        now = fm_clampf(p == P_TA ? v.tenv : p == P_SA ? v.env : v.fenv, 0.0f, 1.0f);
        x = clamp((int32_t)walk_x(i, &v, p, now), 0, LW - 1);
        for (y = -4; y <= 3; y++) {
            int32_t k;
            for (k = -7; k <= 7; k++)
                lpd(x + k, top[x] + y, mix16(sandf[6], K_GOLD, 0.4f), (int32_t)(13.0f * now) - (k * k + 3 * y * y) / 4);
        }
        lline_v(x, top[x] - 5, top[x], K_LEAF);
        bloom(x, top[x] - 6, 1.2f + 2.4f * now, ramp[5], K_GOLD);
    }
    if (p != P_TA) {
        grass();
        buckthorn(107 + (int32_t)(hash(pl.seed + 21u) % 5u), 72);
    }
}
static void ship(int32_t x, int32_t y, float tilt, uint16_t sail)       /* the boat from the horizon, come close: a flat-bottomed one */
{
    static const char *const B[] = {
        "......m......",
        "......mt.....",
        ".....tmtt....",
        "....ttmttt...",
        "....ttmttt...",
        "...tttmtttt..",
        "...tttmtttt..",
        "..ttttmttttt.",
        "..ttttmttttt.",
        "......m......",
        "hhhhhhhhhhhh.",
        ".hHHHHHHHHh..",
        "..hhhhhhhh...",
    };
    int32_t i, j;
    for (j = 0; j < 13; j++)
        for (i = 0; i < 13; i++) {
            char k = B[j][i];
            uint16_t c = k == 'm' ? land[0] : k == 't' ? mix16(sail, land[0], i < 6 ? 0.30f : 0.48f) : k == 'H' ? mix16(K_GOLD, land[1], 0.3f) : land[0];
            if (k != '.')
                lp(x - 6 + i + (int32_t)(tilt * (float)(10 - j) + 64.5f) - 64, y - 11 + j - (int32_t)(tilt * (float)(i - 6) * -1.0f + 64.5f) + 64, c);
        }
}
#define SAIL mix16(K_ROSE, K_GOLD, 0.45f)
static void view_lfo(void)                   /* HOME's sea, from close to the water. The boat stays before you, and what lifts it is the LFO */
{
    static float ty = 50.0f, tilt;
    float y = swell_y(2, 60.0f), s = (swell_y(2, 64.0f) - swell_y(2, 56.0f)) * 0.125f;
    int32_t i;
    scene(0);
    ty += (y - ty) * 0.6f;
    tilt += (fm_clampf(s * -0.5f, -0.35f, 0.35f) - tilt) * 0.25f;
    ship(60, (int32_t)ty, tilt, SAIL);
    for (i = -8; i <= 8; i++) {
        lpd(60 + i, (int32_t)ty + 2, K_PALE, 9 - (i < 0 ? -i : i));
        lpd(60 + i, (int32_t)ty + 4, land[0], 10 - (i < 0 ? -i : i));        /* what it leaves on the water */
    }
    weather();
}
static void view_split(void)                 /* the undertow: ten things afloat, and the water goes up and down with each as far as the LFO moves that one */
{
    float fy[12], px;
    uint32_t i;
    int32_t x, y, k;
    scene(0);
    for (i = 0; i < 10u; i++) {
        float d = ((float)eng_p[i < 2u ? P_LS1 + i : P_RL0 + i - 2u] - 64.0f) * (1.0f / 63.0f);
        fy[i + 1u] = 46.0f - 15.0f * eng_lfo_of(i) * d;
    }
    fy[0] = fy[1];
    fy[11] = fy[10];
    for (x = 0; x < LW; x++) {
        px = fm_clampf((float)(x + 5) * (1.0f / 11.5f), 0.0f, 10.98f);
        k = (int32_t)px;
        y = (int32_t)(mixf(fy[k], fy[k + 1], rise(px - (float)k)) + ((float)pl.ns[(x * 3 + (int32_t)(pl.swell * 90.0f)) & 127] - 128.0f) * 0.008f + 0.5f);
        for (k = y; k < LH; k++) {
            int32_t d = k - y, dx = x - pl.sx, ax = dx < 0 ? -dx : dx;
            lx[k][x] = d == 0 && vc(x + 11, k + 5) < 150 ? rampf[7 + (ax < 26)] : ax < 3 + d / 3 && pl.ns[((uint32_t)(x * 9) + hash((uint32_t)k * 31u + (uint32_t)(int32_t)(pl.swell * 3.0f + (float)(k & 3) * 0.25f) * 977u)) & 127u] > 168 - (int32_t)(60.0f * pl.out) ? K_SUN
                     : tone(d < 8 ? hillf : landf, 350 + (ax < 44 ? (44 - ax) * 3 : 0) - d * 7 + (pl.ns[(x * 2 + d * 23 + (int32_t)(pl.swell * 128.0f)) & 127] - 128) * 3 / 4, x, k);
        }
    }
    for (i = 0; i < 10u; i++) {              /* two boats for the strings, and eight blossoms the tree let go */
        x = 6 + (int32_t)((float)i * 11.5f);
        y = (int32_t)(fy[i + 1u] + 0.5f);
        if (i < 2u)
            ship(x + 1, y, 0.0f, i ? K_BLUE : ramp[5]);
        else {
            float l = pl.res[i - 2u];
            uint16_t c = flat(3.2f + 1.7f * l);
            lrect(x - 3, y, 7, 1, mix16(K_LEAF, land[2], 0.35f));
            bloom(x, y - 2, 1.5f + 2.2f * l, c, l > 0.55f ? K_ACC : K_GOLD);
            for (k = 1; k < 5; k++) {
                lpd(x - 1, y + 1 + k, c, 9 - 2 * k);
                lpd(x + 1, y + k, c, 9 - 2 * k);
            }
        }
    }
}
static void view_matrix(void)                /* four threads between two stalks: how far each is drawn out is AMOUNT; the spider is where it stands now */
{
    uint32_t i;
    int32_t k;
    eng_view_t v;
    loudest(&v);
    scene(0);
    dusk();
    for (k = 0; k < 2; k++) {
        float x = k ? 78.0f : 44.0f, px = x, py = 69.0f;
        for (i = 1; i < 12u; i++) {
            float t = (float)i / 11.0f, nx = x + (k ? -1.0f : 1.0f) * 2.0f * t * t + pl.wind * 0.5f * t * t;
            lline(px, py, nx, 69.0f - 67.0f * t, mix16(land[3], K_HELM, 0.35f * t));
            px = nx;
            py = 69.0f - 67.0f * t;
        }
        lp((int32_t)px, 1, K_HELM);
        lp((int32_t)px, 0, K_SUN);
    }
    for (i = 0; i < 4u; i++) {
        int32_t y = 9 + (int32_t)i * 16, a = (int32_t)eng_p[P_MAMT0 + i] - 64, w = (a < 0 ? -a : a) * 14 / 64 + 1;
        int on = eng_p[P_MSRC0 + i] && eng_p[P_MDST0 + i] && a;
        float now = 0.0f;
        if (on) {
            uint32_t src = eng_p[P_MSRC0 + i];
            now = src == SRC_LFO ? eng_lfo() : src == SRC_WHEEL ? eng_wheel() : v.note < 0 ? 0.0f : src == SRC_ENV ? v.fenv : src == SRC_VEL ? (float)v.vel / 127.0f
                : src == SRC_PRESS ? v.prs : ((float)v.note - 60.0f) / 48.0f;
        }
        for (k = -15; k <= 15; k++) {        /* the thread, sagging; the part that counts has dew on it */
            int in = a < 0 ? k <= 0 && k > -w : k >= 0 && k < w;
            int32_t yy = y + 4 - k * k / 56 + (int32_t)(on ? 1.3f * now * (1.0f - (float)(k * k) / 230.0f) : 0.0f);
            lpd(61 + k, yy, on ? ramp[4] : ramp[2], in ? 16 : 9);
            if (in && (k & 1) == 0)
                lp(61 + k, yy + 1, on ? mix16(K_ACC, K_PALE, 0.3f) : ramp[3]);
        }
        if (on) {
            int32_t yy;
            bloom(61 + (a < 0 ? -w : w), y + 4 - w * w / 56, 1.0f, ramp[5], K_GOLD);
            k = (int32_t)(now * (float)w);
            k = clamp(a < 0 ? -k : k, -14, 14);
            yy = y + 6 - k * k / 56 + (int32_t)(1.3f * now);
            lrect(61 + k - 1, yy, 3, 2, K_BERRY);
            lp(61 + k - 2, yy - 1, K_BERRY); lp(61 + k + 2, yy - 1, K_BERRY);
            lp(61 + k - 2, yy + 2, K_BERRY); lp(61 + k + 2, yy + 2, K_BERRY);
        }
        if (i == ui.slot)
            lrect(2, y - 4, 1, 9, K_GOLD);
    }
}
static void view_body(void)                  /* HOME's tree, from near; or the eight kinds of flower under it, one by one */
{
    uint32_t i;
    int sel = PAGE[ui.page].k[0] == V_RES ? ui.res : -1;
    scene(0);
    grass();
    if (sel < 0)
        return;
    for (i = 0; i < NRES; i++) {
        /* rooted where it is tuned. SWAY bends it from there: what the LFO does goes up the stem as a wave and reaches the flower
         * last. And as it rings, the stem itself swings, fast and small, as the wood does */
        int32_t x = 6 + (int32_t)((float)eng_p[P_RF0 + i] * (108.0f / 127.0f) + 0.5f), k, h = 8 + (eng_p[P_RG0 + i] > 127u ? 127 : eng_p[P_RG0 + i]) * 38 / 127;
        float l = pl.res[i], o = over_of(eng_p[P_RG0 + i]), px = (float)x, y0 = 67.0f, hx = (float)x, ph = pl.ripple * 6.2831853f + (float)i;
        for (k = 1; k <= 12; k++) {
            float t = (float)k * (1.0f / 12.0f), a = 15.0f - 7.0f * t, d;
            uint32_t q = (uint32_t)a;
            d = a - (float)q;                /* the root has it now, the head a fifth of a second later */
            d = sway_h[i][(sway_i - (15u - q)) & 15u] * (1.0f - d) + sway_h[i][(sway_i - (15u - q) + 1u) & 15u] * d;
            hx = (float)x + d * 12.0f * t * fm_sqrtf(t) + pl.wind * (float)h * 0.035f * t * t + l * 1.5f * fm_sinf(9.42f * t) * fm_sinf(ph * 3.0f);
            if (o > 0.0f && (hash((uint32_t)k * 77u + hw.boil * 13u + i) & 15u) < (uint32_t)(7.0f * o))
                hx += (hash(hw.boil + (uint32_t)k) & 1u) ? 2.0f : -2.0f;
            lline(px, y0, hx, 67.0f - (float)h * t, o > 0.0f ? mix16(K_ROSE, land[0], 0.6f) : (int)i == sel ? ramp[4] : ramp[2]);
            if (k == 5 || k == 8)
                lp((int32_t)(hx + 0.5f) + (k == 5 ? 1 : -1), 66 - (int32_t)((float)h * t), land[3]);
            px = hx;
            y0 = 67.0f - (float)h * t;
        }
        bloom((int32_t)(hx + 0.5f), 67 - h, 1.0f + 3.0f * l, o > 0.0f ? mix16(K_ROSE, land[0], 0.35f) : flat(2.6f + 2.4f * l), o > 0.0f ? K_ACC : K_GOLD);
        if ((int)i == sel)
            lrect(x - 3, 68, 7, 1, K_GOLD);
    }
}
static void view_chorus(void)                /* the string lying on HOME's water, and its reflections, as far apart as they sound */
{
    eng_view_t v;
    uint32_t i = loudest(&v), k, j;
    float d = amt(P_CMIX), w = 0.25f * amt(P_CDEPTH) + 0.75f * bright(eng_meter(M_CHORUS) * 4.0f);
    scene(0);
    for (k = 0; k < 5u; k++) {
        float y = 43.0f + ((float)k - 2.0f) * (1.2f + 6.0f * w), py = y, g = v.note < 0 ? 0.0f : shape_get(i, k & 1u, SPTS, 7.0f);
        uint16_t c = k == 2u ? ramp[5] : mix16(K_BLUE, K_PALE, 0.3f);
        int32_t a = k == 2u ? 16 : (int32_t)(3.0f + 12.0f * d), x;
        if (k != 2u && d < 0.02f)
            continue;
        for (j = 1; j < SPTS; j++) {         /* light on water: it lies in pieces */
            float yy = y - (v.note < 0 ? 0.0f : shape[j] * g) + 0.9f * fm_sin_turns(pl.ripple + (float)j * 0.04f + (float)k * 0.21f + 1.0f);
            for (x = 0; x < 2; x++)
                lpd(2 * (int32_t)j - 1 + x, (int32_t)((x ? yy : 0.5f * (py + yy)) + 0.5f), c, v.note < 0 ? a / 3 : a - 3);
            py = yy;
        }
    }
    weather();
}
static void view_delay(void) { scene(0); grass(); weather(); }               /* the sun's path from nearer: the glints are the echoes */
static void view_reverb(void) { scene(0); grass(); buckthorn(107 + (int32_t)(hash(pl.seed + 21u) % 5u) - cam.p, 69); weather(); }     /* the mist in the hills of HOME */

static void view_hands(void)
{
    static uint8_t t[12], had;               /* the chord stays on the harp until there is another */
    static float lit_e[12], here_e[12], form[12][STN];
    uint8_t now_t[12];
    uint32_t n = harp_notes(now_t), i, j, m;
    float a = (ui.at[P_ANCHOR - P_HAND] - 64.0f) / 63.0f, r = (ui.at[P_RING - P_HAND] - 64.0f) / 63.0f, px = 0.0f, py = 0.0f, x0, x1, y1;
    int32_t k, y;
    eng_view_t v;
    if (n) {
        memcpy(t, now_t, sizeof t);
        had = (uint8_t)n;
    }
    m = had ? had : 7u;
    sky(0);
    for (i = 0; i < 9u; i++) {               /* a bough reaches in from the right; its twigs flower as the body rings */
        uint32_t h = hash(pl.seed + i * 311u);
        float u = (float)i / 8.0f, bx, by, hx, hy, l = pl.res[i & 7u];
        harp(harp_n - 1.0f, harp_n, &x0, &x1, &y1);
        hx = 121.0f;
        hy = 5.0f;
        bx = x1 + (hx - x1) * u;
        by = y1 + (hy - y1) * u - 3.0f * u * (1.0f - u);
        if (i) {
            lline(px, py, bx, by, land[2]);
            lline(px, py + 1.0f, bx, by + 1.0f, land[1]);
            if (u > 0.4f)
                lline(px, py - 1.0f, bx, by - 1.0f, mix16(land[3], K_SUN, 0.4f * pl.out));
        }
        px = bx;
        py = by;
        hx = bx - 3.0f + (float)(h & 7u) + pl.whip * 0.4f;
        hy = by + ((h & 8u) ? 5.0f : -5.0f) - (float)(h >> 4 & 3u);
        if (i & 1u) {
            lline(bx, by, hx, hy, land[2]);
            bloom((int32_t)hx, (int32_t)hy, 1.0f + 2.6f * l, flat(2.7f + 2.0f * l), l > 0.55f ? K_ACC : K_GOLD);
            bloom((int32_t)hx + 3, (int32_t)hy + ((h & 8u) ? -2 : 2), 0.7f + 1.6f * l, mix16(flat(2.7f + 2.0f * l), K_ROSE, 0.4f), K_GOLD);
        }
    }
    harp(0.0f, harp_n, &x0, &x1, &y1);     /* and ends in a twig */
    lline(x1, y1, x1 - 8.0f, y1 - 3.0f, land[2]);
    bloom((int32_t)x1 - 8, (int32_t)y1 - 3, 1.0f + 2.0f * pl.res[2], flat(2.7f + 2.0f * pl.res[2]), K_GOLD);
    for (i = 0; i < 12u; i++)
        if (i >= m)
            here_e[i] = lit_e[i] = 0.0f;
    for (i = 0; i < m; i++) {
        float lit = 0.0f, g = 0.0f;
        uint16_t c;
        harp((float)i, harp_n, &x0, &x1, &y1);
        if (i) {                             /* the bough they hang from */
            lline(px, py - 1.0f, x1, y1 - 1.0f, land[3]);
            lline(px, py, x1, y1, land[2]);
        }
        px = x1;
        py = y1;
        for (j = 0; had && j < NVOICE; j++) {  /* the string as it moves, if one of the voices is on it */
            eng_view(j, &v);
            if (v.note == t[i]) {
                lit = bright(v.lvl);
                g = shape_get(j, 0, STN, 5.0f);
                break;
            }
        }
        lit_e[i] += (lit - lit_e[i]) * (lit > lit_e[i] ? 0.5f : 0.12f);
        here_e[i] += ((n ? 1.0f : 0.0f) - here_e[i]) * 0.10f;
        lit = lit_e[i];
        c = mix16(flat(1.6f + 0.6f * here_e[i]), ramp[5], lit);
        for (j = 0; j < STN; j++) {
            float u = (float)j / (float)(STN - 1u), x;
            form[i][j] += ((g != 0.0f ? shape[j] * g : 0.0f) - form[i][j]) * 0.4f;
            x = x0 + (x1 - x0) * u + form[i][j];
            y = (int32_t)(64.0f + (y1 - 64.0f) * u);
            if (j)
                lline(px, py, x, (float)y, c);
            px = x;
            py = (float)y;
            if (r > 0.05f && lit > 0.05f)    /* left to ring: it bleeds into the air */
                for (k = -4; k <= 4; k++)
                    lpd((int32_t)x + k, y, K_BLUE, (int32_t)(14.0f * r * lit) - 2 * (k < 0 ? -k : k));
        }
        if (r < -0.05f)                      /* damped: moss climbs the string */
            for (y = 0; y < (int32_t)(-26.0f * r); y++)
                for (k = -2; k <= 2; k++)
                    lpd((int32_t)(x0 + (x1 - x0) * (float)y / 54.0f) + k, 64 - y, mix16(K_LEAF, land[2], 0.35f), 13 - y / 3 - 3 * (k < 0 ? -k : k));
        bloom((int32_t)(x1 + 0.5f), (int32_t)y1 - 1, 0.6f + 3.0f * lit, flat(2.6f + 2.2f * lit), lit > 0.5f ? K_ACC : K_GOLD);
        px = x1;
        py = y1;
    }
    if (fm_fabsf(a) > 0.04f) {               /* the drone: a string of its own, off to its side, with a lantern on it */
        x0 = a < 0.0f ? 8.0f : 111.0f;
        uint16_t c = mix16(flat(1.4f), K_GOLD, 0.25f + 0.45f * fm_fabsf(a) + 0.3f * drone_lit);
        float sw = drone_lit * 1.6f * fm_sin_turns(drone_lit * 6.0f + 8.0f);
        for (y = 14; y < 65; y++) {
            float u = (float)(y - 14) / 50.0f;
            k = (int32_t)(x0 + sw * 4.0f * u * (1.0f - u) + 0.5f);
            lp(k, y, c);
            if (fm_fabsf(a) > 0.5f)
                lp(k + 1, y, mix16(c, land[1], 0.4f));
        }
        for (y = -5; y <= 5; y++)
            for (k = -6; k <= 6; k++)
                lpd((int32_t)x0 + k, 12 + y, K_GOLD, (int32_t)(4.0f + 13.0f * drone_lit) - (k * k + y * y) / 3);
        lrect((int32_t)x0 - 1, 10, 3, 4, mix16(K_GOLD, K_PALE, drone_lit));
        lrect((int32_t)x0 - 1, 9, 3, 1, land[2]);
        lrect((int32_t)x0 - 2, 65, 5, 2, land[3]);
    }
    rings_draw(0.5f);
    butterfly(0, K_GOLD);
    if (ui.at[P_WEAVE - P_HAND] >= 5.0f)
        butterfly(1, K_ACC);
    grass();
}

/* The ostinato is a pond, seen from above. Each step of the phrase is a lily pad, round and round; its flower opens as hard
 * as it was played, the higher the paler. The cell going round now is lit. What has drifted floats out or in; a locked one
 * lies on a stone. In the middle is the root, and PULL is the current towards it */
static void view_pond(void)
{
    uint32_t i, n = eng_seq.len, start, len, m;
    int st = eng_step(), root = eng_root(), any = 0;
    float q = ui.at[P_PULL - P_HAND] / 127.0f, x, y;
    int32_t k, j;
    static float swirl;
    n = n < 1u || n > NSTEP ? NSTEP : n;
    eng_cell(&start, &len);
    for (j = 0; j < LH; j++)
        for (k = 0; k < LW; k++) {           /* the water: deep in the middle, the sky and its clouds sliding over it, the sun lying in it */
            int32_t dx = k - 60, dy = 2 * (j - 36), d2 = dx * dx + dy * dy, c = (pl.ns[(k + (int32_t)pl.drift + j * 2) & 127] + pl.ns[(2 * k - (int32_t)pl.drift + 40 - 3 * j) & 127]) / 2 - 112,
                    sx = k - pl.sx - (int32_t)(1.6f * fm_sin_turns((float)(j & 15) * 0.0625f + pl.ripple + 8.0f)), sy = 2 * (j - 15), s2 = sx * sx + sy * sy, v = 170 + (d2 >> 5);
            if (c > 0)
                v += c * (2 + (int32_t)(5.0f * pl.out));
            if (s2 < 130 && ((j & 3) || s2 < 40)) {
                lx[j][k] = vc(k, j) < 90 + (int32_t)(140.0f * pl.out) ? K_SUN : rampf[6];
                continue;
            }
            if (s2 < 1700)
                v += (1700 - s2) * (30 + (int32_t)(230.0f * pl.out)) / 1700;
            lx[j][k] = c > 26 || s2 < 900 ? tone(hillf, v + 60, k, j) : tone(landf, v, k, j);
        }
    for (i = 0; i < 34u; i++) {              /* reeds along the near bank, and pads nobody planted */
        uint32_t h = hash(pl.seed ^ (i * 613u + 9u));
        int32_t rx = i & 1u ? (int32_t)(h % 26u) : LW - 1 - (int32_t)(h % 26u), rh = 5 + (int32_t)(h >> 8 & 15u) - (i & 1u ? rx : LW - 1 - rx) / 4;
        if (rh > 2) {
            lline((float)rx, 70.0f, (float)rx + pl.wind * 0.35f * (float)rh * 0.2f, 70.0f - (float)rh, shade(land, 0.9f + (float)(h >> 12 & 7u) * 0.2f));
            if ((h >> 16 & 3u) == 0u)
                lrect(rx + (int32_t)(pl.wind * 0.07f * (float)rh), 68 - rh, 1, 3, mix16(land[3], K_ROSE, 0.5f));
        }
        if (i < 7u) {
            rx = i & 1u ? 3 + (int32_t)(h >> 4 & 15u) : 101 + (int32_t)(h >> 4 & 15u);
            rh = 6 + (int32_t)(h >> 18 & 7u) + (int32_t)(i / 2u) * 14;
            lrect(rx - 1, rh - 1, 4, 1, land[2]);
            lrect(rx - 2, rh, 6, 1, land[2]);
        }
    }
    if (st >= 0)
        swirl += 0.006f + 0.010f * q;
    swirl -= fm_floorf(swirl);
    for (i = 0; i < 54u && q > 0.02f; i++) { /* the current */
        float u = (float)(i % 18u) / 18.0f + swirl;
        u -= fm_floorf(u);
        x = 60.0f + 44.0f * (1.0f - u) * fm_sin_turns((float)(i / 18u) * 0.3333f + u * 0.9f);
        y = 36.0f + 23.0f * (1.0f - u) * fm_sin_turns((float)(i / 18u) * 0.3333f + u * 0.9f + 0.25f);
        lpd((int32_t)x, (int32_t)y, ramp[4], (int32_t)(16.0f * q * (0.3f + u)));
    }
    {                                        /* two koi go round with the phrase */
        static float at[2] = {0.1f, 0.62f};
        static uint32_t was;
        static float go;
        int nt;
        uint32_t pn = eng_pluck(WHO_OST, &nt), f;
        if (pn != was)
            go = fm_minf(2.2f, go + 0.9f);   /* a stroke of the tail with each pluck */
        was = pn;
        go *= 0.93f;
        for (f = 0; f < 2u; f++) {
            float r = f ? 0.60f : 0.44f, ph;
            at[f] += go * (f ? 0.0026f : 0.0034f);
            at[f] -= fm_floorf(at[f]);
            for (k = 11; k >= 0; k--) {      /* drawn from the tail: each part where the head was a moment ago, and swaying */
                ph = at[f] - (float)k * (f ? 0.0062f : 0.0085f) + 1.0f;
                x = 60.0f + 47.0f * r * fm_sin_turns(ph + 0.25f);
                y = 36.0f + 25.0f * r * fm_sin_turns(ph) + 0.12f * (float)k * fm_sin_turns(at[f] * 30.0f + 32.0f - (float)k * 0.09f);
                m = k < 2 ? 1u : k < 7 ? 2u : k < 10 ? 1u : 3u;
                lrect((int32_t)x, (int32_t)y - (m > 1u), 1 + (m == 2u), (int32_t)m, (k + (int32_t)f * 2) % 5 < 2 ? K_PALE : f ? K_ROSE : mix16(K_GOLD, K_ROSE, 0.45f));
            }
        }
    }
    rings_draw(0.52f);
    for (i = 0; i < n; i++) {
        const step_t *s = &eng_seq.step[i];
        int in = (i + n - start) % n < len, lock = eng_seq.lock >> i & 1u, here = (int)i == st, hi = 0;
        uint16_t c;
        float fv;
        pad_at(i, &x, &y);
        k = (int32_t)(x + 0.5f);
        j = (int32_t)(y + 0.5f);
        for (m = 0; m < 4u; m++)
            if (s->note[m] > hi)
                hi = s->note[m];
        any |= hi;
        c = in ? mix16(K_LEAF, land[2], here ? 0.0f : 0.35f) : land[2];
        if (lock) {
            lrect(k - 7, j + 2, 15, 2, land[4]);
            lrect(k - 5, j + 4, 11, 1, land[3]);
        }
        lrect(k - 3, j - 2, 7, 1, c);
        lrect(k - 5, j - 1, 11, 1, c);
        lrect(k - 6, j, 13, 2, c);
        lrect(k - 5, j + 2, 11, 1, mix16(c, land[0], 0.25f));
        lrect(k - 3, j + 3, 7, 1, mix16(c, land[0], 0.5f));
        lline((float)k, (float)j, (float)k + 6.0f, (float)j, mix16(c, land[0], 0.5f));     /* the notch every pad has */
        lline((float)k, (float)j, (float)k - 4.0f, (float)j + 2.0f, mix16(c, K_PALE, 0.12f));
        if (!hi)
            continue;
        fv = (float)s->vel / 127.0f;
        hi += eng_mut(i);
        c = mix16(K_ROSE, ramp[5], fm_clampf((float)(hi - root + 4) / 28.0f, 0.0f, 1.0f));
        if (!in)
            c = mix16(c, land[2], 0.55f);
        for (m = 0; m < 4u; m++)
            if (s->note[m] && m)
                lp(k - 3 + 2 * (int32_t)m, j + 1, c);        /* a chord: more buds on the pad */
        bloom(k, j - 1, here ? 3.6f : 1.1f + 2.5f * fv * fv, eng_mut(i) ? mix16(c, K_ACC, 0.65f) : c, K_GOLD);
    }
    if (PAGE[ui.page].k[0] == V_STEP || ui.armed) {                              /* the bead you are on */
        uint16_t c = ui.armed ? K_ROSE : K_GOLD;
        pad_at(ui.step < n ? ui.step : 0u, &x, &y);
        if (ui.armed && ui.step >= n) {
            x = 60.0f;
            y = 14.0f;
        }
        for (k = 0; k < 28; k++)
            lp((int32_t)(x + 9.0f * fm_sin_turns((float)k / 28.0f) + 0.5f), (int32_t)(y + 5.6f * fm_sin_turns((float)k / 28.0f + 0.25f) + 0.5f), c);
    }
    if (any) {                               /* the root: a lotus that opens when the phrase comes home */
        for (j = -7; j <= 7; j++)
            for (k = -11; k <= 11; k++)
                lpd(60 + k, 36 + j, K_GOLD, (int32_t)(3.0f + 5.0f * q + 12.0f * pulse) - (k * k + 3 * j * j) / 9);
        bloom(60, 36, 1.5f + 1.6f * q + 1.5f * pulse, mix16(ramp[4], K_PALE, pulse), K_GOLD);
        if (q > 0.3f || pulse > 0.4f)
            for (k = -4; k <= 4; k += 2)
                lp(60 + k, 39, mix16(ramp[4], K_ROSE, 0.5f));
    }
    if (st >= 0)
        butterfly(0, K_GOLD);
}
static float key_out(uint32_t side, float u)             /* what a key hit u hard counts for: the pads; outside keys, in loudness */
{
    float w = fm_powf(fm_maxf(u, 0.004f), key_curve(side ? set.xcurve : set.pads));
    return side ? fm_clampf(1.0f - (float)set.xrange * (1.0f - w) * (1.0f / 48.0f), 0.0f, 1.0f) : w;
}
static void view_keys(void)                  /* two dunes: how your touch becomes sound, and where the last key landed */
{
    uint32_t s;
    int32_t i, y;
    static float at[2][2];
    scene(0);
    dusk();
    for (s = 0; s < 2u; s++) {
        int32_t x0 = s ? 66 : 8;
        float hit = (float)ui.hit[s][0] / 127.0f, py = 0.0f;
        for (i = 0; i < 46; i++) {
            float yy = 58.0f - 42.0f * key_out(s, (float)i / 45.0f);
            for (y = (int32_t)yy; y < 59; y++)
                lpd(x0 + i, y, sandf[3 + (y - (int32_t)yy < 4)], 13 - (y - (int32_t)yy) / 5);
            if (i)
                lline((float)(x0 + i - 1), py, (float)(x0 + i), yy, s ? K_BLUE : K_HELM);
            py = yy;
        }
        if (!ui.hit[s][0])
            continue;
        at[s][0] += (45.0f * hit - at[s][0]) * 0.35f;
        i = (int32_t)(at[s][0] + 0.5f);
        y = (int32_t)(58.0f - 42.0f * key_out(s, at[s][0] / 45.0f));
        lline_v(x0 + i, y, 58, K_GOLD);
        bloom(x0 + i, y, 1.4f + 2.4f * pl.out, K_BERRY, K_PALE);
    }
}
static void words(void)                      /* the pages' own words, over the fat pixels */
{
    uint32_t i;
    char t[16];
    switch (PAGE[ui.page].view) {
    case G_KEYS:
        for (i = 0; i < 2u; i++) {
            char *d = put(t, i ? "MIDI " : "PADS ");
            if (ui.hit[i][0])
                put_int(d, ui.hit[i][0]);
            else
                put(d, "...");
            cv_text(i ? 132 : 16, 122, &FONT_XS, t, K_TEXT);
        }
        break;
    case G_NECK: {
        static const char *const AS[] = {"ONE STRING, AN ICHIGENKIN", "TWO, AN ERHU", "THREE, A SHAMISEN", "FOUR, A FIDDLE", "FIVE, A BIWA", "SIX, A GUITAR", "SEVEN, A GUQIN", "A STRING FOR EVERY KEY"};
        cv_text(10, 6, &FONT_XS, AS[eng_p[P_NSTR] & 7u], K_TEXT);
        break;
    }
    case G_MATRIX:
        for (i = 0; i < 4u; i++) {
            uint16_t c = i == ui.slot ? K_PALE : ramp[3];
            cv_text(14, 10 + (int32_t)i * 32, &FONT_B, N_SRC[eng_p[P_MSRC0 + i] % SRC_N], c);
            cv_text(162, 10 + (int32_t)i * 32, &FONT_B, N_DST[eng_p[P_MDST0 + i] % DST_N], c);
        }
        break;
    default: break;
    }
}

/* the fat pixels to the canvas, four for one. While something tears, bands of rows slip aside and lose their colours,
 * as a tape that has slipped its track */
static void show(void)
{
    uint32_t n, x, y;
    float g = eng_glitch(&n), o = over_page() * pl.out;
    for (y = 0; y < LH; y++) {
        uint32_t h = hash((y / 3u) * 31u + n * 977u);
        int32_t off = g > 0.06f && (h & 3u) == 0u ? (int32_t)(((float)(h >> 8 & 63u) - 32.0f) * g) : 0;
        if (o > 0.05f && ((h >> 14) + hw.boil) % 11u == 0u)          /* past safe: it strains, as loud as it is */
            off += (int32_t)(((float)(h >> 20 & 15u) - 7.5f) * o);
        int swap = g > 0.25f && (h & 31u) == 0u;
        uint16_t *o = &cv_px[2u * y * VW];
        for (x = 0; x < LW; x++) {
            uint32_t c = lx[y][(uint32_t)((int32_t)x + off + (int32_t)LW) % LW];
            if (swap)
                c = (c >> 11 | c << 11 | (c & 0x07E0u)) & 0xFFFFu;
            c = swap16(c);
            o[2u * x] = o[2u * x + 1u] = o[2u * x + VW] = o[2u * x + VW + 1u] = (uint16_t)c;
        }
    }
}

/* ------------------------------------------------------------------ map --- */
/* Where you are: a garden laid out as the two rows of buttons are. A plant is a button with pages, a stone one without.
 * The open one flowers; a firefly crosses to it. On the picture's edge hangs a twig with a bud for each of its pages. */
#define MAPX 178
static const uint8_t PLOT[2][6] = {{B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO}, {B_HOME, B_SAVE, B_ARP, B_SEQ, B_PLAY, B_REC}};
static float gx_ = -1.0f, gy_;               /* where its firefly is */
static void garden(int32_t y0)
{
#define fx gx_
#define fy gy_
    float tx = 0.0f, ty = 0.0f, d;
    uint32_t r, c, i;
    for (r = 0; r < 2u; r++)
        for (c = 0; c < 6u; c++) {
            int32_t x = MAPX + (int32_t)c * 10, y = y0 + (int32_t)r * 12;         /* a plot: 4 by 5 fat pixels */
            uint32_t b = PLOT[r][c], pages = 0;
            uint16_t lit = b == B_SAVE && ui.saving ? K_GOLD : b == B_PLAY && eng_step() >= 0 ? K_LEAF : b == B_REC && ui.armed ? K_ROSE : 0;
            for (i = 0; i < NPAGE; i++)
                pages += PAGE[i].btn == b;
            cv_rect(x, y + 8, 8, 2, land[1]);
            if (b == PAGE[ui.page].btn) {
                tx = (float)x;
                ty = (float)y;
                cv_rect(x + 2, y + 6, 2, 2, K_LEAF);
                cv_rect(x, y + 8, 8, 2, K_LEAF);
                cv_rect(x, y, 2, 4, K_GOLD);             /* a tulip */
                cv_rect(x + 4, y, 2, 4, K_GOLD);
                cv_rect(x, y + 4, 6, 2, K_GOLD);
                cv_rect(x + 2, y + 2, 2, 2, K_PALE);
            } else if (pages) {
                cv_rect(x + 2, y + 6, 2, 2, land[3]);
                cv_rect(x + 2, y + 4, 2, 2, ramp[3]);
            } else
                cv_rect(x + 2, y + 6, 4, 2, lit ? lit : land[2]);
        }
    if (fx < 0.0f) {
        fx = tx;
        fy = ty;
    }
    d = fm_fabsf(tx - fx) + fm_fabsf(ty - fy);
    if (d > 2.0f) {
        cv_rect(((int32_t)fx + 2) & ~1, ((int32_t)fy + 2) & ~1, 2, 2, K_PALE);
        fx += (tx - fx) * 0.35f;             /* and a paler one behind it */
        fy += (ty - fy) * 0.35f;
        cv_rect(((int32_t)fx + 2) & ~1, ((int32_t)fy + 2) & ~1, 2, 2, K_ACC);
    } else {
        fx = tx;
        fy = ty;
    }
}
#undef fx
#undef fy
static void buds(int32_t x0, int32_t y)       /* a twig under the name: a bud for each page of this button, the open one is this */
{
    uint32_t i, n = 0, at = 0;
    int32_t x, k;
    for (i = 0; i < NPAGE; i++)
        if (PAGE[i].btn == PAGE[ui.page].btn) {
            if (i == ui.page)
                at = n;
            n++;
        }
    if (n < 2u)
        return;
    for (k = 0; k < (int32_t)n * 7; k++)
        cv_rect(x0 + 2 * k, y + 4 + (k % 6 == 5 ? 2 : 0), 2, 2, land[3]);
    for (i = 0; i < n; i++) {
        x = x0 + 4 + 14 * (int32_t)i;
        if (i == at) {
            cv_rect(x - 2, y, 6, 2, K_GOLD);
            cv_rect(x, y - 2, 2, 6, K_GOLD);
            cv_rect(x, y, 2, 2, K_PALE);
        } else
            cv_rect(x, y + 2, 2, 2, ramp[4]);
    }
}

/* ---------------------------------------------------------------- frame --- */
static const char *const NOTE_N[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

/* what each knob does, said while it is turned */
static const char *const HELP[P_N] = {
    [P_BLEND] = "From a click to a rub", [P_NRATE] = "Coarse grain or fine", [P_HICUT] = "How bright the touch is",
    [P_HRESO] = "Rings where HI CUT cuts", [P_LOCUT] = "Takes the weight out of it", [P_DRIVE] = "A rougher touch",
    [P_POS] = "Near the end is thin, the middle is round", [P_TLEVEL] = "How hard it is touched",
    [P_DEC1] = "How long string 1 rings", [P_DMP1] = "How soon string 1 loses its light", [P_PHS1] = "Minus: a free end, hollow as a reed",
    [P_SHARP] = "A damper that closes in", [P_DEC2] = "How long string 2 rings", [P_DMP2] = "How soon string 2 loses its light",
    [P_PHS2] = "Minus: a free end, hollow as a reed", [P_RATIO] = "String 2 against string 1", [P_PKPOS] = "Where the pickup listens",
    [P_PKLVL] = "How much of the pickup", [P_DETUNE] = "String 2 a little off: they beat", [P_MIX] = "String 1 or string 2",
    [P_SPREAD] = "The strings left and right", [P_SAT] = "Warm, then rough", [P_LEVEL] = "How loud this sound is", [P_GLIDE] = "Slides from note to note",
    [P_TA] = "How slowly the touch begins", [P_TD] = "How long it lasts", [P_TS] = "How much stays while you hold", [P_PRESS] = "Press a key harder: a bow",
    [P_SA] = "How slowly the note swells", [P_SD] = "Down to SUSTAIN", [P_SS] = "What stays while you hold", [P_SR] = "How long it rings after you let go",
    [P_FA] = "The free shape goes up", [P_FD] = "and down", [P_FS] = "and stays", [P_FR] = "and leaves",
    [P_LRATE] = "How fast the wave is", [P_LSHAPE] = "Its form", [P_LFADE] = "How late it comes in", [P_VIB] = "It bends the pitch",
    [P_MSRC0 ... P_MSRC3] = "What moves", [P_MAMT0 ... P_MAMT3] = "How far, and which way", [P_MDST0 ... P_MDST3] = "What is moved",
    [P_BMODEL] = "Which tree: the wood it is built of", [P_BSIZE] = "A small tree or a big one", [P_BRES] = "Its leaves: how long the wood rings", [P_BMIX] = "Its flowers: how much wood you hear",
    [P_RF0 ... P_RF7] = "Where this blossom rings", [P_RG0 ... P_RG7] = "How much, and how long", [P_RL0 ... P_RL7] = "How far the LFO moves it",
    [P_CDEPTH] = "How far apart the copies are", [P_CSPEED] = "How fast they move", [P_CMIX] = "How much of them",
    [P_DTIME] = "The time to the next glint", [P_DFB] = "How many come back", [P_DSYNC] = "In time with TEMPO", [P_DMIX] = "How much of the echo",
    [P_RDEC] = "How high the mist climbs", [P_RCOL] = "Dark mist or light", [P_RMIX] = "How much mist",
    [P_AMODE] = "PLAY starts the hands", [P_ARATE] = "How long one stroke is", [P_AOCT] = "Over how many octaves", [P_ALATCH] = "They play on when you let go",
    [P_TEMPO] = "For hands, ostinato and echo", [P_TRANS] = "In semitones", [P_TUNE] = "In cents", [P_VELS] = "How much a soft key is softer",
    [P_HAND] = "Pluck, brush, bow, breathe", [P_MATTER] = "What it is made of", [P_WIND] = "Everything strays; a storm plays alone",
    [P_FRAY] = "Glitch: it leaps, stutters and tears", [P_FAN] = "Middle: at once. Outward: it fans open", [P_ANCHOR] = "The thumb returns to a drone",
    [P_WEAVE] = "Two hands that part ways", [P_RING] = "Choke the strings, or let them bleed", [P_CELL] = "A piece of the phrase, slipping on",
    [P_DRIFT] = "How often steps wander", [P_PULL] = "How surely it comes home", [P_RATCHET] = "Accents burst into rolls",
    [P_NSTR] = "How many strings there are to play on", [P_SLIDE] = "How long a bend takes", [P_HAMMER] = "How hard the finger comes down",
    [P_LS1] = "The wave on string 1 alone", [P_LS2] = "The wave on string 2 alone", [P_LSPR] = "How far apart in the wave they are",
};
static const char *hint(uint32_t now)
{
    static const char *const TIP[] = {"Turn a knob: this line says what it does", "HOME again grows a new variation", "Turn FRAY for glitches",
        "Hold a chord, then ARP and PLAY", "Lean on a key to bow it", "Hold a button, turn, let go: you are back", "SEL and HOME undo a variation",
        "SEL held: knobs go by ones", "GLO, third page: how your MIDI keys feel", "SEL, last page: few strings, and keys that bend"};
    uint8_t t[16];
    uint32_t k = PAGE[ui.page].k[ui.focus & 3u];
    if (ui.saving)
        return "PRESET picks a place, SAVE keeps it";
    if (focus(now) > 0.0f) {
        if (over_page() > 0.0f && k < P_N && over_of(eng_p[k]) > 0.0f && PD[k].max == PMAX)
            return "Past safe. It may howl, or break";
        if (k < P_N && eng_p[k] == 127u && PD[k].max == PMAX)
            return "As far as is safe. Wait, then turn on";
        switch (k) {
        case V_PADS: return "How the pads answer your touch";
        case V_XCURVE: return "How your MIDI keys answer";
        case V_XRANGE: return "From the softest key to the hardest";
        case V_XLEAN: return "What bows a string from MIDI";
        case V_DEC12: return "How long both strings ring";
        case V_DMP12: return "How soon they lose their light";
        case V_SLOT: return "Which of the four vines";
        case V_SRC: k = P_MSRC0; break;
        case V_AMT: k = P_MAMT0; break;
        case V_DST: k = P_MDST0; break;
        case V_RES: return "Which of the eight blossoms";
        case V_RF: k = P_RF0; break;
        case V_RG: k = P_RG0; break;
        case V_RL: k = P_RL0; break;
        case V_RLALL: return "The wave on all eight blossoms";
        case V_STEP: return "Which step of the phrase";
        case V_LOCK: return "A locked step never drifts";
        case V_SRATE: return "How long one step is";
        default: break;
        }
        if (k < P_N && HELP[k])
            return HELP[k];
    }
    if (ui.armed)
        return ui.rec_new ? "Play, on pads or MIDI. Your rhythm counts" : eng_playing() ? "Notes fall into the nearest step" : "REC or PLAY ends it, and it goes round";
    if (PAGE[ui.page].view == G_HANDS)
        return !eng_p[P_AMODE] ? "PLAY gives your keys to the hands" : !eng_held(t) ? "Now hold a chord" : PAGE[ui.page].say ? PAGE[ui.page].say : "They play what you hold";
    if (PAGE[ui.page].view == G_SEQ)
        return !eng_root() ? "REC, then play a few notes" : eng_step() < 0 ? "PLAY starts it, REC plants a new one" : PAGE[ui.page].say ? PAGE[ui.page].say : "Your phrase, going its own way";
    return PAGE[ui.page].say ? PAGE[ui.page].say : TIP[now / 7000u % (sizeof TIP / sizeof TIP[0])];
}

static void fade(const uint16_t *r, int32_t y0, int32_t up)              /* the picture runs out into the dark, in the same dither */
{
    int32_t x, y;
    for (y = 0; y < 4; y++)
        for (x = 0; x < LW; x++)
            cv_rect(2 * x, y0 + 2 * y, 2, 2, tone(r, up ? 14 * y : 200 - 50 * y, x, y + 6));
}
/* The words are drawn, and that takes time. So they are drawn again only when something in them has changed: this is
 * what is in them, as one number. (Once a second whatever happens.) */
static uint32_t sum;
static void in(uint32_t v) { sum = (sum ^ v) * 16777619u; sum ^= sum >> 13; }
static void in_s(const char *t) { while (*t) in((uint8_t)*t++); in(0); }
static void in_hand(uint32_t now)
{
    uint32_t i;
    sum = 2166136261u;
    in(now / 1000u);
    in(hw.boil); in(hw.swell); in((uint8_t)hw.sway); in(hw.wild); in(hw.seed);
    for (i = 0; i < 6u; i++)
        in((uint32_t)ramp[i] << 16 | land[i]);
}
static int32_t foot_word(int32_t x, int32_t end, const char *s, uint16_t c)      /* narrowed to stop before end */
{
    char a[40];
    const char *t = hw_soft(a, s);
    hw_pen_t p = hw_fit(HW_BIG, t, end - x);
    return hw_text(x, 22, &p, t, c, 255, K_LEAF, K_ROSE);
}
static void foot(uint32_t now)
{
    char n[32], nt_s[8] = "";
    const char *h = hint(now);
    static uint32_t was;
    eng_view_t v;
    uint16_t hc = mix16(ramp[3], K_GOLD, focus(now)), nc = 0;
    int32_t x, msg = !ui.saving && now < ui.msg_until;
    preset_name(ui.saving ? NFACTORY + ui.saving - 1u : set.preset, n);
    if (!ui.saving && ui.page)
        put(n, PAGE[ui.page].name);
    loudest(&v);
    if (v.note >= 0) {
        int32_t nt = clamp(v.note + eng_p[P_TRANS] - 36, 0, 127);
        put_int(put(nt_s, NOTE_N[nt % 12]), nt / 12 - 1);
        nc = mix16(K_FAINT, K_PALE, 0.3f + 0.7f * (float)(int32_t)(10.0f * bright(v.lvl)) * 0.1f);
    }
    in_hand(now);
    in_s(n); in_s(nt_s); in_s(h);
    in(hc); in(nc); in((uint32_t)msg); in(ui.saving); in(ui.armed); in(ui.page); in(eng_step() >= 0);
    in((uint32_t)(int32_t)(gx_ * 4.0f)); in((uint32_t)(int32_t)(gy_ * 4.0f));
    if (msg) {
        in_s(ui.msg[0]);
        in_s(ui.msg[1]);
    }
    if (sum == was)
        return;
    was = sum;
    cv_begin(240, 240 - FY, K_NIGHT);
    fade(landf, 0, 0);
    if (ui.saving) {
        x = foot_word(8, 170, "TO", K_GOLD);
        foot_word(x + 6, 172, n, K_PALE);
    } else if (msg) {
        x = ui.msg[0][0] ? foot_word(8, 100, ui.msg[0], K_TEXT) + 6 : 8;
        foot_word(x, 172, ui.msg[1], K_GOLD);
    } else {
        x = MAPX - 8 - (nt_s[0] ? hw_w(&HW_BIG, nt_s) : 0);
        foot_word(8, nt_s[0] ? x - 6 : 170, n, K_PALE);
        if (nt_s[0])
            foot_word(x, 180, nt_s, nc);
    }
    garden(8);
    buds(8, 29);
    cv_text(8, 39, &FONT_XS, h, hc);
    cv_blit(0, FY);
}

/* A value as a vine, 27 fat pixels long; one with a middle grows from there, to either side. Where a thing may go past safe
 * there is a knot near the end. Beyond it the vine turns: dark, thorned, and torn from its place as often as the sound beats */
static void vine(int32_t x, int32_t y, float v, float max, float sway, int middle, uint16_t tip)
{
    int fenced = max == (float)PMAX;
    float o = fenced ? over_of(v) : 0.0f, u = fenced ? fm_minf(v, 127.0f) * (22.0f / 127.0f) + 4.0f * o : v / max * 26.0f;
    int32_t i, n = (int32_t)(fm_clampf(u, 0.0f, 26.0f) + 0.5f), a = middle ? 13 : 0, lo = n < a ? n : a, hi = n < a ? a : n;
    if (o > 0.0f && n < 23)
        n = hi = 23;
    for (i = 0; i < 27; i++) {
        int32_t yy = y + 2 * (int32_t)(1.5f + 1.2f * fm_sin_turns((float)i * 0.085f + sway + 8.0f)), xx = x + 2 * i;
        uint32_t h = hash((uint32_t)i * 37u + hw.boil * 101u);
        if (i >= lo && i <= hi && hi > lo) {
            uint16_t c = K_LEAF;
            float sick = o > 0.0f ? fm_clampf(0.35f + 1.1f * o - (float)(23 - i) * 0.05f, 0.0f, 1.0f) : 0.0f;      /* it spreads back from the end */
            if (sick > 0.0f) {
                c = mix16(K_LEAF, mix16(RGB(92, 16, 62), K_ROSE, (h & 3u) == 0u ? 0.8f : 0.15f), sick);
                if ((h >> 4 & 15u) < (uint32_t)(9.0f * sick * o)) {
                    yy += (h & 256u) ? 2 : -2;
                    if (h & 512u)
                        cv_rect(xx, yy + ((h & 256u) ? 2 : -2), 4, 2, mix16(K_ACC, K_NIGHT, 0.35f));
                }
            }
            cv_rect(xx, yy, 2, 2, i == n ? (o > 0.0f ? K_ROSE : tip) : c);
            if (sick > 0.3f ? i % 3 == 1 : i % 5 == 3 && i != n) {
                int32_t d = i % 2 ? -2 : 2;
                cv_rect(xx + (sick > 0.3f ? 0 : 2), yy + d, 2, 2, c);
                if (sick <= 0.3f)
                    cv_rect(xx + 4, yy + 2 * d, 2, 2, mix16(K_LEAF, K_NIGHT, 0.4f));
            }
        } else if ((i & 1) == 0 && !(fenced && i > 22))
            cv_rect(xx, y + 2, 2, 2, K_FAINT);
        if (fenced && i == 22 && n < 22)
            cv_rect(xx, y, 2, 4, ramp[2]);
        if (middle && i == a)
            cv_rect(xx, y + 2, 2, 2, n == a ? tip : ramp[4]);
    }
}
static void knobs(uint32_t now)              /* on top, each under its own knob */
{
    uint32_t i;
    static uint32_t was;
    static char txt[4][24];
    const char *label[4];
    int32_t max[4], v[4], w;
    float f = focus(now), at[4];
    in_hand(now);
    in((uint32_t)(f * 16.0f)); in(ui.focus); in(ui.page);
    for (i = 0; i < 4u; i++) {
        uint32_t k = PAGE[ui.page].k[i];
        label[i] = "";
        txt[i][0] = 0;
        max[i] = 1;
        v[i] = knob_get(k, &max[i], &label[i], txt[i]);
        at[i] = is_gesture(k) ? ui.at[k - P_HAND] : (float)v[i];
        in((uint32_t)v[i]); in((uint32_t)(int32_t)(at[i] * 4.0f)); in_s(txt[i]); in_s(label[i]);
    }
    if (sum == was)
        return;
    was = sum;
    cv_begin(240, VY, K_NIGHT);
    fade(rampf, VY - 8, 1);
    for (i = 0; i < 4u; i++) {
        uint32_t k = PAGE[ui.page].k[i], real = k == V_SRC || k == V_DST ? P_MSRC0 : k == V_AMT ? P_MAMT0 : k == V_RL || k == V_RLALL ? P_RL0 : k;
        int32_t x0 = 4 + (int32_t)i * 59;
        float here = ui.focus == i ? f : 0.0f, off = ui.focus == i ? 0.0f : f, o = max[i] == (int32_t)PMAX ? over_of((float)v[i]) : 0.0f;
        char a1[40], a2[40];
        const char *ls, *vs;
        uint8_t wild = hw.wild;
        hw_pen_t p;
        if (v[i] < 0)
            continue;
        if (here > 0.0f) {                   /* the one in your hand: a light comes down from the knob, and goes slowly */
            cv_rect(x0 + 15, 0, 24, 2, mix16(K_NIGHT, K_GOLD, here));
        }
        ls = hw_soft(a1, label[i]);
        vs = hw_soft(a2, txt[i]);
        p = hw_fit(HW_SMALL, ls, 54);
        hw_text(x0 + (55 - hw_w(&p, ls)) / 2, 12, &p, ls, mix16(mix16(K_TEXT, ramp[3], off), K_GOLD, here), 255, K_LEAF, K_ROSE);
        p = hw_fit(HW_BIG, vs, 54);
        w = hw_w(&p, vs);
        hw.wild = (uint8_t)((float)hw.wild + 26.0f * o);
        hw_text(x0 + (55 - w) / 2, 31, &p, vs, mix16(mix16(K_PALE, ramp[4], off), K_ROSE, o > 0.0f ? 0.45f + 0.4f * o : 0.0f), 255, K_LEAF, K_ROSE);
        hw.wild = wild;
        vine(x0, 37, at[i], (float)max[i], is_gesture(k) ? at[i] * 0.03f : (float)i * 0.3f,
             k == V_PADS || k == V_XCURVE || (real < P_N && (PD[real].fmt == F_BIP || PD[real].fmt == F_DET || real == P_MATTER || real == P_FAN || real == P_ANCHOR || real == P_RING || real == P_TUNE || real == P_TRANS)),
             mix16(K_GOLD, K_PALE, here));
    }
    cv_blit(0, 0);
}

static void speak(void)
{
    char t[120], v[24], *d;
    const char *label;
    int32_t max;
    uint32_t i;
    if (ann_on() && ann_where()) {
        preset_name(set.preset, v);
        d = put(put(put(t, v), ". PAGE "), PAGE[ui.page].name);
        for (i = 0; i < 4u; i++)
            if (knob_get(PAGE[ui.page].k[i], &max, &label, v) >= 0)
                d = put(put(put(put(d, ". "), label), " "), v);
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
}

void app_ui_init(void)
{
    uint32_t i;
    eng_view_t v;
    touch_on(1);
    for (i = 0; i < NVOICE; i++) {
        eng_view(i, &v);
        ui.last_trig[i] = v.trig;
    }
    pl.season = (float)eng_p[P_MATTER];
    seasons();
    pl.lastx = 60.0f;
    for (i = 0; i < NSTEP; i++)
        pad_r[i] = 1.0f;
    fly[0].x = fly[0].tx = 34.0f;
    fly[1].x = fly[1].tx = 86.0f;
    fly[0].y = fly[0].ty = fly[1].y = fly[1].ty = 40.0f;
    lcd_fill(0, 0, 240, 240, K_NIGHT);
    ui.frame_t = ui.flow_t = plat_ms();
}

void app_frame(void)
{
    uint32_t now, dt;
    static uint32_t turn;
    input();
    speak();
    now = plat_ms();
    dt = now - ui.frame_t;
    if (dt < 25u)                                        /* 40 pictures a second at most; the input is read far more often */
        return;
    ui.frame_t = now;
    live(fm_minf((float)dt * 0.001f, 0.1f));
    hand_live(fm_minf((float)dt * 0.001f, 0.1f));
    switch (PAGE[ui.page].view) {
    case G_TOUCH: view_touch(); break;
    case G_STRING: view_string(); break;
    case G_ENV: case G_FREE: view_env(); break;
    case G_LFO: view_lfo(); break;
    case G_MATRIX: view_matrix(); break;
    case G_BODY: view_body(); break;
    case G_CHORUS: view_chorus(); break;
    case G_DELAY: view_delay(); break;
    case G_REVERB: view_reverb(); break;
    case G_SEQ: view_pond(); break;
    case G_SPLIT: view_split(); break;
    case G_HANDS: view_hands(); break;
    case G_KEYS: view_keys(); break;
    default: view_play(); break;
    }
    if (PAGE[ui.page].view != G_SEQ && PAGE[ui.page].view != G_MATRIX && PAGE[ui.page].view != G_HANDS)
        petals_draw();
    input();
    cv_begin(VW, VH, K_NIGHT);
    show();
    words();
    cv_blit(0, VY);
    input();
    if (++turn & 1u)                                     /* the words every other picture */
        foot(now);
    else
        knobs(now);
}
