/* Helm & Ito's handwriting: the font gives a few points a letter, this gives them a hand. Same calls as cv_text / text_w.
 * Include after dither.inc in screen.inc. Uses cv_px, cv_w, cv_oy, cv_y0, cv_y1, swap16 (fm1-base device/gfx.c). */
/* The alphabet: ASCII 32..126. A point is x<<4 | y+3 (cap height 12, baseline 0); 0xff lifts the pen; a point given twice is a corner. */
typedef struct { uint16_t off; uint8_t n, w, side[6]; } hw_glyph_t;     /* side: the empty room left<<4 | right, in 6 bands from the foot up */
static const uint8_t hw_pts[627] = {
    31,7,255,3,3,47,19,255,111,83,255,11,123,255,7,119,3,73,143,255,15,29,47,15,255,115,100,133,115,131,45,79,
    92,7,35,83,136,15,12,63,9,51,15,57,3,61,53,255,11,103,255,7,107,9,73,121,255,77,57,53,20,1,8,57,
    104,3,3,3,57,127,79,28,7,51,100,122,94,46,13,47,47,41,35,13,63,125,89,3,3,52,131,14,79,124,57,57,
    119,99,35,5,95,40,7,7,71,135,255,108,87,83,127,31,31,10,10,74,119,83,20,111,42,6,51,102,89,24,14,79,
    143,143,73,35,110,63,28,73,118,67,6,57,124,110,125,79,12,41,106,125,125,104,67,21,21,255,28,28,109,9,101,11,
    76,123,255,7,56,119,13,105,5,13,63,125,90,55,255,51,51,3,40,95,95,121,147,255,23,72,120,15,8,3,255,14,
    63,109,91,41,255,41,104,134,99,35,3,141,95,46,8,36,83,133,15,8,3,255,15,78,137,101,35,3,127,63,14,8,
    4,51,116,255,9,90,143,79,14,8,3,255,9,105,142,95,46,8,36,99,135,137,255,73,137,15,9,3,255,143,137,131,
    255,9,137,15,9,3,111,104,67,19,6,15,8,3,255,127,74,8,255,41,85,147,15,7,19,67,116,3,30,47,72,127,
    142,163,3,14,31,72,131,143,95,44,7,51,116,154,126,79,45,15,8,3,255,14,79,124,105,40,8,79,28,7,51,116,
    154,126,63,29,255,86,132,162,15,8,3,255,14,79,124,105,40,8,255,72,101,147,141,95,47,12,42,104,134,99,51,4,
    14,79,159,255,95,73,67,15,7,51,100,136,143,15,38,67,102,143,15,37,68,91,116,149,207,15,73,147,255,143,72,3,
    15,43,73,255,159,89,51,14,79,143,143,3,3,68,131,3,68,131,122,75,25,6,51,101,120,255,123,117,147,15,9,3,
    255,8,43,91,119,100,51,5,106,59,25,6,51,116,106,59,25,6,51,101,120,255,127,121,117,147,7,72,121,91,43,7,
    35,83,116,110,79,45,40,35,255,10,91,122,75,25,6,51,101,120,255,123,118,97,48,1,15,9,3,255,8,59,106,119,
    115,11,7,3,255,14,14,75,70,49,16,1,255,78,78,15,9,3,255,106,55,22,255,56,115,15,7,19,51,11,7,3,
    255,8,42,74,87,83,255,88,122,154,167,163,11,7,3,255,8,59,106,119,115,75,25,6,51,101,120,91,43,11,6,0,
    255,8,43,91,119,100,51,5,106,59,25,6,51,101,120,255,123,117,112,11,7,3,255,8,59,90,106,59,9,40,87,100,
    51,4,47,40,36,67,100,255,11,91,11,6,35,83,118,255,123,118,131,11,38,51,70,123,11,36,68,88,116,148,171,11,
    55,115,255,123,55,3,11,39,68,255,123,71,16,11,123,123,3,3,116};
static const hw_glyph_t hw_glyph[95] = {
    {0,0,4,{255,255,255,255,255,255}},{0,5,1,{1,1,1,0,0,16}},{0,0,4,{255,255,255,255,255,255}},{5,11,7,{18,0,0,0,0,33}},
    {0,0,4,{255,255,255,255,255,255}},{16,13,8,{0,16,36,66,17,0}},{29,8,8,{16,0,0,35,35,35}},{37,2,0,{255,255,255,255,0,0}},
    {39,3,3,{32,17,2,2,17,32}},{42,3,3,{2,17,32,32,17,2}},{45,8,6,{51,0,0,0,0,51}},{53,7,7,{52,52,0,0,51,67}},
    {60,2,1,{0,255,255,255,255,255}},{62,3,6,{255,255,0,34,255,255}},{65,2,0,{0,255,255,255,255,255}},{67,3,7,{6,21,36,50,65,96}},
    {70,8,7,{17,0,0,0,16,33}},{78,5,2,{32,32,32,32,0,0}},{83,8,8,{0,20,51,82,1,1}},{91,9,7,{0,0,48,49,80,1}},
    {100,10,8,{83,0,0,34,50,67}},{110,9,7,{17,96,80,2,6,16}},{119,7,6,{17,0,0,17,33,64}},{126,6,8,{37,53,52,66,81,0}},
    {132,10,7,{17,0,17,33,16,16}},{142,9,7,{66,81,33,0,0,16}},{151,5,1,{16,16,255,255,16,255}},{0,0,4,{255,255,255,255,255,255}},
    {156,3,6,{80,32,2,2,32,80}},{159,7,7,{255,0,0,0,0,255}},{166,3,6,{5,2,32,32,2,5}},{169,8,7,{52,52,50,65,0,0}},
    {0,0,4,{255,255,255,255,255,255}},{177,10,9,{0,17,17,34,51,67}},{187,16,8,{0,0,1,3,2,2}},{203,7,8,{16,0,7,7,16,32}},
    {210,10,8,{2,1,0,0,1,3}},{220,10,7,{0,7,5,2,7,0}},{230,8,8,{8,8,2,2,8,0}},{238,11,8,{17,0,0,0,22,32}},
    {249,10,8,{0,0,0,0,0,0}},{259,3,0,{0,0,0,0,0,0}},{262,5,6,{1,0,96,96,96,96}},{267,11,9,{0,3,5,4,3,2}},
    {278,5,7,{0,6,7,7,7,7}},{283,7,10,{0,0,1,17,17,18}},{290,6,8,{0,0,0,0,0,0}},{296,9,9,{18,1,0,16,32,33}},
    {305,10,7,{7,7,1,0,0,1}},{315,13,10,{16,2,1,1,17,18}},{328,14,9,{0,2,3,2,2,3}},{342,10,8,{0,112,49,19,0,0}},
    {352,7,9,{69,69,69,69,68,0}},{359,6,8,{17,0,0,0,0,0}},{365,5,8,{34,34,17,17,0,0}},{370,7,12,{35,34,18,17,1,0}},
    {377,7,9,{0,17,51,35,18,1}},{384,7,9,{53,69,68,34,17,0}},{391,8,8,{0,21,36,66,81,0}},{0,0,4,{255,255,255,255,255,255}},
    {0,0,4,{255,255,255,255,255,255}},{0,0,4,{255,255,255,255,255,255}},{0,0,4,{255,255,255,255,255,255}},{399,3,8,{0,255,255,255,255,255}},
    {0,0,4,{255,255,255,255,255,255}},{402,11,9,{16,2,2,18,50,255}},{413,11,7,{1,0,0,1,2,7}},{424,6,7,{16,6,6,17,51,255}},
    {430,12,9,{16,2,2,18,50,114}},{442,9,7,{16,6,0,16,34,255}},{451,8,6,{36,36,36,1,33,32}},{459,13,7,{0,0,0,16,48,255}},
    {472,9,7,{0,0,0,1,3,7}},{481,6,0,{0,0,0,0,0,0}},{487,8,4,{0,64,64,64,64,64}},{495,10,7,{0,1,2,1,7,7}},
    {505,4,3,{0,2,3,3,3,3}},{509,15,10,{0,0,0,1,10,255}},{524,9,7,{0,0,0,1,3,255}},{533,8,7,{17,0,0,16,34,255}},
    {541,11,7,{1,0,0,1,2,255}},{552,11,7,{16,0,0,16,48,255}},{563,7,5,{5,5,4,0,1,255}},{570,8,6,{0,64,1,0,34,255}},
    {578,8,6,{32,36,36,1,1,36}},{586,9,8,{0,1,1,1,1,255}},{595,5,7,{35,34,17,0,0,255}},{600,7,10,{33,17,0,0,0,255}},
    {607,7,7,{0,18,18,0,0,255}},{614,7,7,{19,35,17,0,0,255}},{621,6,7,{0,35,50,0,0,255}},{0,0,4,{255,255,255,255,255,255}},
    {0,0,4,{255,255,255,255,255,255}},{0,0,4,{255,255,255,255,255,255}},{0,0,4,{255,255,255,255,255,255}}};

#ifndef HW_W                                  /* a bigger screen asks for bigger words */
#define HW_W 176                              /* the longest word, px */
#define HW_H 26
#define HW_BASE 20                            /* the baseline's row in it */
#endif
static uint8_t hw_cov[HW_H][HW_W];              /* in ordinary RAM: the pool is the strings' */

enum { HW_SCRIBBLE, HW_ETCH, HW_GROW };
static struct {                               /* set by hand_live(), from the engine only */
    uint8_t style, wild, swell, boil;         /* wander of the line and extra pen width, 1/16 px; boil: a new number redraws the line */
    int8_t sway;                              /* how far the tops lean, 1/16 px */
    uint32_t seed;                            /* pl.seed: each sound has its own handwriting */
} hw = {HW_GROW, 14, 0, 0, 0, 0};
typedef struct { uint8_t cap, wide, line, track, wild, big; } hw_pen_t;       /* px, %, 1/16 px, 1/16 px, % of hw.wild, 1: leaves and hatching */
static const hw_pen_t HW_BIG = {15, 82, 33, 26, 100, 1}, HW_SMALL = {8, 90, 17, 24, 40, 0};

static uint32_t hw_hash(uint32_t a, uint32_t b) { a = (a * 0x9E3779B1u) ^ (b * 0x85EBCA77u); a ^= a >> 15; a *= 0x2C1B3C6Du; return a ^ a >> 13; }
static int32_t hw_n(uint32_t s, uint32_t i, int32_t amp) { return ((int32_t)(hw_hash(s, i) & 255u) - 128) * amp / 128; }
static int32_t hw_lo(int32_t a, int32_t b) { return a < b ? a : b; }
static int32_t hw_hi(int32_t a, int32_t b) { return a > b ? a : b; }
static uint32_t hw_root(uint32_t v)
{
    uint32_t r = 0, b = 1u << 16;
    while (b > v)
        b >>= 2;
    for (; b; b >>= 2)
        if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1;
    return r;
}
/* one bit of a stroke, round ends, 1/16 px. The greater coverage wins, so where bits meet nothing doubles */
static void hw_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, int32_t ink)
{
    int32_t r = w / 2 + 8, dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy, x, y;
    int32_t ax = hw_hi(0, (hw_lo(x0, x1) - r) >> 4), bx = hw_lo(HW_W - 1, (hw_hi(x0, x1) + r) >> 4);
    int32_t ay = hw_hi(0, (hw_lo(y0, y1) - r) >> 4), by = hw_lo(HW_H - 1, (hw_hi(y0, y1) + r) >> 4);
    float inv = l2 ? 256.0f / (float)l2 : 0.0f;
    for (y = ay; y <= by; y++)
        for (x = ax; x <= bx; x++) {
            int32_t ex = x * 16 + 8 - x0, ey = y * 16 + 8 - y0, d, t = ex * dx + ey * dy;
            if (l2 && t > 0) {
                int32_t q = t >= l2 ? 256 : (int32_t)((float)t * inv);
                ex -= (dx * q) >> 8;
                ey -= (dy * q) >> 8;
            }
            d = ex * ex + ey * ey;
            if (d >= r * r)
                continue;
            d = hw_lo(r - (int32_t)hw_root((uint32_t)d), hw_lo(16, w)) * ink / 16;
            if (d > hw_cov[y][x])
                hw_cov[y][x] = (uint8_t)d;
        }
}
static const hw_glyph_t *hw_g(char c) { return &hw_glyph[c >= 32 && c < 127 ? c - 32 : '?' - 32]; }
static int32_t hw_ux(const hw_pen_t *p) { return p->cap * p->wide * 16 / 75; }        /* a font unit across, 1/256 px */
static int32_t hw_adv(const hw_pen_t *p, char a, char b)     /* pen to pen, whole px: letters slide together until their shapes stand evenly */
{
    const hw_glyph_t *l = hw_g(a), *r = hw_g(b);
    int32_t mn = 99, sum = 0, k = 0, i;
    if (a == ' ')
        return (5 * hw_ux(p) / 16 + p->track + 8) & ~15;
    if (a >= '0' && a != ':' && b >= '0' && b != ':' && b != '_') {      /* nothing tucks under a point or a sign: 1.2 must not read 12 */
        for (i = 0; i < 6; i++) {
            int32_t g = hw_lo(6, l->side[i] & 15) + hw_lo(6, r->side[i] >> 4);
            mn = hw_lo(mn, g);
            sum += hw_lo(g, 5);
        }
        k = hw_lo(64, mn * 13 + sum * 16 / 6 * 3 / 10);
    }
    return ((l->w * hw_ux(p) / 16 + 8) & ~15) + ((p->track + p->line - k * hw_ux(p) / 256 + 8) & ~15);
}
static int32_t hw_w16(const hw_pen_t *p, const char *s)
{
    int32_t w = p->line;
    for (; *s; s++)
        w += s[1] ? hw_adv(p, s[0], s[1]) : hw_g(*s)->w * hw_ux(p) / 16;
    return w;
}
/* narrower letters, never a thinner pen, until it fits max px */
static hw_pen_t hw_fit(hw_pen_t p, const char *s, int32_t max)
{
    while (hw_w16(&p, s) > max * 16 && p.wide > 45) {
        p.wide = (uint8_t)(p.wide - 3);
        if (p.track > 18)
            p.track--;
    }
    return p;
}
static int32_t hw_w(const hw_pen_t *p, const char *s) { return (hw_w16(p, s) + 15) / 16; }
/* the app's words are in capitals: "BOWED BLOSSOM" -> "Bowed Blossom". What holds a small letter already (12ms, 4Hz) stays, and so do short names */
static const char *hw_soft(char *d, const char *s)
{
    static const char *const KEEP[] = {"LFO", "FB", "PU", "DN"};
    uint32_t i, j, k, n;
    for (i = 0; s[i]; i++)
        if (s[i] >= 'a' && s[i] <= 'z')
            return s;
    for (i = 0; s[i] && i < 39u; i += n) {
        int keep = 0;
        for (n = 0; s[i + n] >= 'A' && s[i + n] <= 'Z'; n++) {}
        for (k = 0; k < sizeof KEEP / sizeof KEEP[0]; k++) {
            for (j = 0; j < n && KEEP[k][j] == s[i + j]; j++) {}
            keep |= j == n && n && !KEEP[k][n];
        }
        for (j = 0; j < n && i + j < 39u; j++)
            d[i + j] = j && !keep ? (char)(s[i + j] + 32) : s[i + j];
        if (!n) {
            d[i] = s[i];
            n = 1;
        }
    }
    d[i < 39u ? i : 39u] = 0;
    return d;
}
static int32_t hw_curve(int32_t a, int32_t b, int32_t c, int32_t d, int32_t k)       /* through b .. c, at k / 4 (Catmull-Rom) */
{
    return (128 * b + (c - a) * k * 16 + (2 * a - 5 * b + 4 * c - d) * k * k * 4 + (3 * b - a - 3 * c + d) * k * k * k) / 128;
}

/* s with its baseline at y. drawn 0 .. 255: how much of it is written yet. Returns the end x, as cv_text does */
static int32_t hw_text(int32_t x0, int32_t y0, const hw_pen_t *p, const char *s, uint16_t c, uint32_t drawn, uint16_t leaf, uint16_t flower)
{
    struct { int16_t x, y; uint16_t c; } bud[24];
    int32_t nb = 0, total = 0, done = 0, limit, wild = hw.wild * p->wild / 100, x = 32 + p->line / 2, wpx = hw_lo(HW_W, hw_w(p, s) + 6), i, j;
    uint32_t nth;
    const char *q;
    for (j = 0; j < HW_H; j++)
        for (i = 0; i < wpx; i++)
            hw_cov[j][i] = 0;
    for (q = s; *q; q++)
        total += hw_g(*q)->n;
    limit = total * (int32_t)drawn / 255;
    for (q = s; *q; q++)
        if (*q >= '0' && *q <= '9') {                              /* figures are read, words are recognised: a steadier hand */
            wild /= 2;
            break;
        }
    for (q = s, nth = 0; *q && done <= limit; x += hw_adv(p, q[0], q[1]), q++, nth++) {
        const hw_glyph_t *g = hw_g(*q);
        uint32_t me = hw_hash((uint32_t)(uint8_t)*q ^ hw.seed, nth);    /* two E's in a word differ */
        int32_t drop = hw_n(me, 90, wild), lean = hw_n(me, 91, wild) + (p->big ? hw.sway : 0), size = 256 + hw_n(me, 92, wild * 2), jig = wild / 3;
        uint32_t live = me + hw.boil;
        int32_t soft = p->big ? 3 + jig : 2 + jig / 2;       /* the wobble: small letters less, so they can be read */
        for (i = 0; i < g->n && done <= limit; i++) {
            int32_t px[12], py[12], n = 0, stroke = i, show, ps;
            for (; i < g->n && hw_pts[g->off + i] != 0xff && n < 12; i++, n++, done++) {
                uint8_t v = hw_pts[g->off + i];
                int32_t uy = (v & 15) - 3;
                if (n && v == hw_pts[g->off + i - 1]) { px[n] = px[n - 1]; py[n] = py[n - 1]; continue; }
                px[n] = x + (v >> 4) * hw_ux(p) / 16 + hw_n(me, (uint32_t)i, jig) + hw_n(live, (uint32_t)i + 40u, soft) + uy * lean / 12;
                py[n] = HW_BASE * 16 + 8 - uy * p->cap * 16 / 12 * size / 256 + hw_n(me, (uint32_t)i + 20u, jig) + hw_n(live, (uint32_t)i + 60u, soft) + drop;
            }
            show = done > limit ? n - (done - limit) : n;
            for (ps = 0; show > 0 && ps < (p->big && hw.style == HW_SCRIBBLE ? 3 : 1); ps++) {
                uint32_t sd = me + (uint32_t)ps * 77u + (uint32_t)stroke * 13u;
                int32_t off = ps ? wild + 6 : 0, ink = ps ? 112 : 255, ox = px[0], oy = py[0], a, k;
                if (n == 1 || (n == 2 && px[0] == px[1] && py[0] == py[1])) {        /* a dot */
                    hw_line(ox, oy, ox, oy, p->line + 6, ink);
                    continue;
                }
                for (a = 0; a < show - 1; a++) {
                    int32_t z = hw_hi(a - 1, 0), e = hw_lo(a + 2, n - 1);
                    if (px[a] == px[a + 1] && py[a] == py[a + 1])
                        continue;
                    for (k = 0; k <= 4; k++) {
                        int32_t cx = hw_curve(px[z], px[a], px[a + 1], px[e], k), cy = hw_curve(py[z], py[a], py[a + 1], py[e], k), w, t;
                        cx += (hw_n(sd, (uint32_t)a, off) * (4 - k) + hw_n(sd, (uint32_t)a + 1u, off) * k) / 4;
                        cy += (hw_n(sd, (uint32_t)a + 30u, off) * (4 - k) + hw_n(sd, (uint32_t)a + 31u, off) * k) / 4;
                        t = (a * 4 + k) * 4 / (n - 1);               /* 0 .. 16 along the stroke: heavy where it lands, light where it lifts */
                        w = p->line * (hw.style == HW_GROW ? 18 - t * 4 / 16 : 18 - t * 5 / 16) / 16 + hw_n(sd, (uint32_t)(a * 4 + k) + 100u, p->line / 8) + (p->big ? hw.swell : 0);
                        if (k)
                            hw_line(ox, oy, cx, cy, hw_hi(10, w), ink);
                        if (k && p->big && hw.style == HW_ETCH && ((k + stroke) & 1) == 0) {        /* hatching on the shadow side */
                            int32_t l = 34 + hw_n(live, (uint32_t)(a * 4 + k), 14);
                            hw_line(cx + 16, cy + 10, cx + 16 + l, cy + 10 + l * 3 / 4, 12, 120);
                        }
                        ox = cx;
                        oy = cy;
                    }
                }
                if (p->big && !ps && hw.style == HW_GROW && show == n && nb < 24) {      /* a bud or a leaf, at one tip in eight */
                    uint32_t r = hw_hash(me, (uint32_t)stroke + 7u);
                    if ((r & 7u) == 1u) {
                        bud[nb].x = (int16_t)(ox >> 4);
                        bud[nb].y = (int16_t)((oy >> 4) - 1);
                        bud[nb++].c = r & 8u ? flower : leaf;
                    }
                }
            }
        }
    }
    x0 -= 2;
    y0 += cv_oy - HW_BASE;
    for (j = 0; j < HW_H; j++)
        for (i = 0; i < wpx; i++) {
            uint32_t a = hw_cov[j][i], bg;
            int32_t X = x0 + i, Y = y0 + j;
            uint16_t *o;
            if (a < 8u || (uint32_t)X >= cv_w || Y < cv_y0 || Y >= cv_y1)
                continue;
            o = &cv_px[(uint32_t)Y * cv_w + (uint32_t)X];
            bg = swap16(*o);
            a = (a + 7u) >> 3;                                     /* 1 .. 32 */
            *o = swap16((((bg >> 11) * (32u - a) + (uint32_t)(c >> 11) * a) >> 5) << 11 | (((bg >> 5 & 63u) * (32u - a) + (uint32_t)(c >> 5 & 63u) * a) >> 5) << 5 |
                        (((bg & 31u) * (32u - a) + (uint32_t)(c & 31u) * a) >> 5));
        }
    for (i = 0; i < nb; i++)
        cv_rect(x0 + bud[i].x, y0 - cv_oy + bud[i].y, 2, 2, bud[i].c);
    return x0 + 2 + hw_w(p, s);
}
