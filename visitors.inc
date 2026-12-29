/* Who comes by. The one thing on this screen the engine does not move: now and then someone passes, and stays a while if it
 * is nice here. They do hear you: they nod with your strokes, start at a hard one, and doze off when it is quiet.
 *
 * The pictures are drawn in letters, a letter to a fat pixel, all looking left (to the sun); paint() says what colour a letter
 * is. To change someone, change the letters: rows of one picture must be equally long. */
static uint16_t paint(char k)
{
    switch (k) {
    /* the cats */
    case 'o': return RGB(232, 142, 62);      /* ginger */
    case 'O': return RGB(196, 104, 44);      /* his stripes */
    case 'w': return RGB(250, 240, 226);     /* chest, belly and muzzle */
    case 'p': return RGB(236, 140, 140);     /* a nose */
    case 'k': return RGB(24, 18, 26);        /* his eyes */
    case 'd': return RGB(84, 60, 64);        /* the dark one's fur */
    case 'u': return RGB(146, 106, 88);      /* where it stands out */
    case 'f': return RGB(188, 112, 52);      /* her flecks of orange */
    case 'y': return RGB(222, 240, 104);     /* her eyes */
    /* the others */
    case 'n': return RGB(172, 136, 98);      /* a hare */
    case 'a': return RGB(168, 184, 200);     /* a heron, a seal */
    case 'A': return RGB(84, 96, 118);
    default: return K_ACC;
    }
}
static void sprite(const char *const *rows, int32_t n, int32_t x, int32_t y, int flip)    /* x: its middle; y: the row its feet are on */
{
    int32_t w = 0, i, j;
    while (rows[0][w])
        w++;
    x -= w / 2;
    y -= n - 1;
    for (j = 0; j < n; j++)
        for (i = 0; i < w; i++) {
            int32_t q = flip ? w - 1 - i : i, l = flip ? q + 1 : q - 1;
            char k = rows[j][q];
            uint16_t c;
            if (k == '.')
                continue;
            c = mix16(paint(k), land[1], 0.30f - 0.16f * pl.out);        /* it is evening for them too */
            if (l < 0 || l >= w || rows[j][l] == '.')
                c = mix16(c, K_SUN, 0.22f + 0.25f * pl.out);             /* and the sun is on that side */
            lp(x + i, y + j, c);
        }
}

/* the ginger one: a white chest, a white belly, and a lot of both */
static const char *const GIN_SIT[] = {
    ".o...o.....",
    ".oo.oo.....",
    ".oOoOo.....",
    ".okoko.....",
    ".owpwo.....",
    ".owwwoOo...",
    "oowwwooOo..",
    "owwwwwooO..",
    "owwwwwooo..",
    ".ww.wwooo..",
};
static const char *const GIN_WALK[2][8] = {{
    "o.o..........",
    "ooo..........",
    "okoo.Oo.Oo.Oo",
    "pwwoooOooOooo",
    ".wwoooooooooo",
    "..wwwwwwwooo.",
    "..wwwwwwwwoo.",
    "..ww.o..oo.o.",
}, {
    "o.o..........",
    "ooo..........",
    "okoo.Oo.Oo.Oo",
    "pwwoooOooOooo",
    ".wwoooooooooo",
    "..wwwwwwwooo.",
    "..wwwwwwwwoo.",
    "...wo...ow...",
}};
static const char *const GIN_NAP[] = {
    "...oOoOoo...",
    "o.oooOoOooo.",
    "ooooooooooOo",
    "kkowwwwwoooo",
    "wpwwwwwwwwoo",
};
/* the dark one: as big, on shorter legs, and mostly fluff */
static const char *const DRK_SIT[] = {
    "..u...u.....",
    "..uu.uu.....",
    ".udddddu....",
    "uddfddddu...",
    "udyddyfdu...",
    ".uddpdddu...",
    "uufudduddu..",
    "uddudfddddu.",
    "udddduddfddu",
    "uudfddddddu.",
};
static const char *const DRK_WALK[2][8] = {{
    "u.u.......uu..",
    "uuu......uddu.",
    "uydd.uuu.udfdu",
    "pddduddduddddu",
    "uufddddfdddddu",
    "uddddfddddfdu.",
    "uuddudddudddu.",
    ".uu.u..uu.u...",
}, {
    "u.u........uu.",
    "uuu.......uddu",
    "uydd.uuu..dfdu",
    "pddduddduddddu",
    "uufddddfdddddu",
    "uddddfddddfdu.",
    "uuddudddudddu.",
    "..u.uu...uu...",
}};
static const char *const DRK_NAP[] = {
    "...uuduudu...",
    "u.uddfddddu..",
    "uuddddddfdddu",
    "uddfuuddddddu",
    "udpduddfuddfu",
    ".uuuuuuuuuuu.",
};

/* two people, far off on the ridge against the evening: no more than their outline. '#' is all there is of them */
static const char *const HIM_SIT[] = {
    "##..",
    ".#..",
    ".##.",
    "###.",
};
static const char *const HER_SIT[] = {
    ".##.",
    ".#..",
    ".##.",
    "###.",
};
static const char *const HARE[2][5] = {{
    ".nn.....",
    "..nn....",
    ".knnnn..",
    "..nnnnnw",
    ".n...nn.",
}, {
    "..nn....",
    ".knnn...",
    ".nnnnnnw",
    "...nnnn.",
    "...nn...",
}};
static const char *const SEAL[] = {
    ".aaa.",
    "kakaa",
    ".kaaA",
    "aaaAA",
};
static const char *const HERON[] = {
    "...aaA..",
    "fffaa...",
    "...aa...",
    "...a....",
    "...aa...",
    "....aAA.",
    "...aaaAA",
    "....aaAA",
    "....A.A.",
    "....A.A.",
    "....A.A.",
    "....A...",
};

enum { VI_CATS, VI_PAIR, VI_SEAL, VI_HARE, VI_GEESE, VI_KITE, VI_STAR, VI_HERON, VI_FLY, VI_N };
enum { AT_AWAY, AT_COMES, AT_SITS, AT_NAPS, AT_GOES };
typedef struct { float x, to, stay, wait; uint8_t st, flip; } guest_t;
static guest_t cat[2], pair[2];              /* 0 the ginger one, him; 1 the dark one, her */
static struct { float next, t, x, y, quiet, jump, nod; uint8_t kind, on; } vi = {.next = 24.0f};

static int32_t ground_y(float x)             /* where they put their feet: on the dune, over the low growth */
{
    int32_t i = clamp((int32_t)x, 0, LW - 1);
    return clamp((int32_t)pl.near[i] + 4, 57, 65);
}
static void invite(uint32_t kind)
{
    uint32_t i;
    float side = urnd() < 0.5f ? -12.0f : 132.0f;
    if (kind == VI_CATS && !cat[0].st && !cat[1].st) {
        uint32_t first = urnd() < 0.5f;
        for (i = 0; i < 2u; i++) {
            cat[i].st = AT_COMES;
            cat[i].x = side;
            cat[i].to = i == first ? 46.0f + 3.0f * urnd() : 61.0f + 2.0f * urnd();
            cat[i].wait = i == first ? 0.0f : 1.2f + 2.0f * urnd();
            cat[i].stay = 45.0f + 45.0f * urnd();
        }
        return;
    }
    if (kind == VI_PAIR && !pair[0].st && !pair[1].st) {
        for (i = 0; i < 2u; i++) {
            pair[i].st = AT_COMES;
            pair[i].x = 130.0f;
            pair[i].to = i ? 79.0f : 75.0f;
            pair[i].wait = i ? 1.3f : 0.0f;
            pair[i].stay = 100.0f + 40.0f * urnd();
        }
        pair[1].stay = pair[0].stay - 1.5f;
        if (urnd() < 0.6f)
            invite(VI_CATS);                 /* of course they come along */
        return;
    }
    if (vi.on || kind < VI_SEAL || kind >= VI_N)
        return;
    vi.kind = (uint8_t)kind;
    vi.on = 1;
    vi.t = 0.0f;
    vi.x = kind == VI_SEAL ? (float)pl.sx + 6.0f + 18.0f * urnd() : kind == VI_KITE ? 30.0f + 50.0f * urnd() : kind == VI_HERON ? 25.0f : 126.0f;
    vi.y = kind == VI_SEAL ? 53.0f + 3.0f * urnd() : kind == VI_GEESE ? 7.0f + 8.0f * urnd() : 6.0f + 8.0f * urnd();
}
static void walk(guest_t *g, float speed, float dt, int calm)
{
    float d = g->to - g->x;
    if (g->wait > 0.0f) {
        g->wait -= dt;
        return;
    }
    switch (g->st) {
    case AT_COMES: case AT_GOES:
        g->flip = d > 0.0f;
        if (fm_fabsf(d) <= speed * dt) {
            g->x = g->to;
            g->st = g->st == AT_COMES ? AT_SITS : AT_AWAY;
            g->flip = 0;
        } else
            g->x += d > 0.0f ? speed * dt : -speed * dt;
        break;
    case AT_SITS: case AT_NAPS:
        g->stay -= dt;
        g->st = calm ? AT_NAPS : AT_SITS;
        if (g->stay < 0.0f) {
            g->st = AT_GOES;
            g->to = g->x < 60.0f && g != &pair[0] && g != &pair[1] ? -14.0f : 134.0f;
        }
        break;
    default: break;
    }
}
static void visits(float dt)                 /* once a picture, whatever page is open: they do not wait for you to look */
{
    uint32_t i;
    float out = eng_meter(M_OUT);
    vi.quiet = out > 0.003f ? 0.0f : vi.quiet + dt;
    vi.jump = fm_maxf(0.0f, vi.jump - dt);
    vi.nod = fm_maxf(0.0f, vi.nod - dt);
    vi.next -= dt;
    if (vi.next <= 0.0f) {
        float r = urnd();
        vi.next = 16.0f + 22.0f * urnd();
        invite(r < 0.24f ? VI_CATS : r < 0.31f ? VI_PAIR : r < 0.43f ? VI_SEAL : r < 0.55f ? VI_HARE : r < 0.67f ? VI_GEESE : r < 0.79f ? VI_KITE
               : r < 0.90f ? (vi.quiet > 3.0f ? VI_STAR : VI_GEESE) : eng_playing() ? VI_HERON : VI_FLY);
    }
    for (i = 0; i < 2u; i++) {
        walk(&cat[i], i ? 8.0f : 9.5f, dt, vi.quiet > 9.0f + 5.0f * (float)i);
        walk(&pair[i], 4.5f, dt, 0);
    }
    if (vi.on) {
        static const float LAST[VI_N] = {0.0f, 0.0f, 9.0f, 7.0f, 14.0f, 26.0f, 0.9f, 24.0f, 13.0f};
        vi.t += dt;
        if (vi.kind == VI_HERON && !eng_playing())
            vi.t = fm_maxf(vi.t, 22.0f);         /* the pool dries up: off it goes */
        if (vi.t > LAST[vi.kind])
            vi.on = 0;
    }
}
static void visit_stroke(float vel)          /* a string was struck */
{
    vi.nod = 0.16f;
    if (vel > 0.90f && vi.jump <= 0.0f)
        vi.jump = 0.35f;
}

static void kite(int32_t x, int32_t y, int32_t hx, int32_t hy)           /* and its line, to a hand at hx, hy */
{
    int32_t i, k;
    for (i = 0; i <= 16; i++)
        lpd(x + (hx - x) * i / 16, y + (hy - y) * i / 16 + i * (16 - i) / 14, ramp[4], 9);
    for (k = -3; k <= 3; k++)
        for (i = -3; i <= 3; i++)
            if ((i < 0 ? -i : i) + (k < 0 ? -k : k) <= 3)
                lp(x + i, y + k, i < 0 ? K_ROSE : K_GOLD);
    for (k = 0; k < 6; k++)
        lp(x + 3 + k + (k & 1), y + 3 + k - (int32_t)(1.4f * fm_sin_turns(pl.ripple * 3.0f + (float)k * 0.2f)), k & 1 ? K_ACC : ramp[4]);
}
static void visitors_far(void)               /* those in the air, at sea and on the ridge: behind the strings */
{
    int32_t i, j, x, y;
    float t = vi.t;
    uint16_t dark = mix16(land[0], hillf[2], 0.25f);
    for (i = 0; i < 2; i++) {
        const guest_t *g = &pair[i];
        const char *const *s = i ? HER_SIT : HIM_SIT;
        x = (int32_t)(g->x + 0.5f) - cam.p;
        if (!g->st || g->wait > 0.0f || (uint32_t)x >= LW)
            continue;
        y = pl.far[x] - 1;
        if (g->st == AT_SITS) {
            x -= i && g->stay < 80.0f;       /* in time a little closer */
            for (j = 0; j < 16; j++)
                if (s[j >> 2][j & 3] == '#')
                    lp(x - 1 + (j & 3), y - 3 + (j >> 2), dark);
        } else {
            lline_v(x, y - 4, y - 1, dark);
            lp(x + (g->flip ? -1 : 1), y - 3, dark);
            lp(x + ((int32_t)(g->x * 0.7f) & 1), y, dark);
            lp(x, y, dark);
        }
    }
    if (!vi.on)
        return;
    switch (vi.kind) {
    case VI_SEAL:                            /* up, a look around, and gone */
        x = (int32_t)vi.x;
        y = (int32_t)vi.y;
        i = (int32_t)(4.99f * fm_clampf(fm_minf(t * 2.0f, (9.0f - t) * 2.0f), 0.0f, 1.0f));
        if (i > 0 && y < pl.near[clamp(x, 0, LW - 1)] - 1) {
            sprite(SEAL, i > 4 ? 4 : i, x, y, (int)(t * 0.4f) & 1);
            for (i = -5; i <= 5; i++)
                lpd(x + i, y + 1, rampf[8], 11 - (i < 0 ? -i : i));
        }
        break;
    case VI_GEESE:                           /* a skein, on its way */
        for (i = 0; i < 9; i++) {
            int32_t k = (i + 1) / 2;
            float f = t * 2.6f + (float)i * 0.13f;
            f -= fm_floorf(f);
            x = (int32_t)(126.0f - 11.0f * t) + k * 4;
            y = (int32_t)vi.y + (i & 1 ? k : -k) * 2 + 8;
            lp(x, y, land[0]);
            lp(x - 1, y + (f < 0.5f ? -1 : 0), land[0]);
            lp(x + 1, y + (f < 0.5f ? -1 : 0), land[0]);
        }
        break;
    case VI_KITE: {                          /* somebody on the beach has one up; it is on your wind */
        float in = rise(fm_minf(t * 0.5f, (26.0f - t) * 0.5f));
        kite((int32_t)(vi.x + pl.bend * 3.0f + 2.0f * fm_sin_turns(t * 0.11f)), (int32_t)(44.0f - in * (34.0f - vi.y) + pl.wind * 1.2f + 1.5f * fm_sin_turns(t * 0.17f)),
             (int32_t)vi.x + 22, pl.near[clamp((int32_t)vi.x + 22, 0, LW - 1)]);
        break;
    }
    case VI_STAR:                            /* make a wish */
        for (i = 0; i < 12; i++)
            lpd((int32_t)(108.0f - 62.0f * t) + i, (int32_t)(3.0f + 20.0f * t) - i / 3, K_PALE, 16 - i - (int32_t)(6.0f * t));
        break;
    default: break;
    }
}
static void cat_draw(uint32_t i)
{
    const guest_t *g = &cat[i];
    int32_t x = (int32_t)(g->x + 0.5f), y, k;
    static int look[2];
    if (!g->st || g->wait > 0.0f)
        return;
    y = ground_y(g->x);
    if (g->st == AT_COMES || g->st == AT_GOES) {
        k = (int32_t)(fm_fabsf(g->x) * 0.45f) & 1;
        sprite(i ? DRK_WALK[k] : GIN_WALK[k], 8, x, y - (i ? k : 0), g->flip);
        if (!i)                              /* his tail is up: he is glad to be here */
            for (k = 0; k < 5; k++)
                lp(x + (g->flip ? -6 - (k > 2) : 6 + (k > 2)), y - 5 - k, mix16(paint(k & 1 ? 'O' : 'o'), land[1], 0.2f));
        return;
    }
    if (g->st == AT_NAPS) {
        sprite(i ? DRK_NAP : GIN_NAP, i ? 6 : 5, x, y, 0);
        return;
    }
    if (pl.lastx > g->x + 14.0f)             /* they look where the last note was; not at every note */
        look[i] = 1;
    else if (pl.lastx < g->x - 14.0f)
        look[i] = 0;
    if (vi.jump > 0.0f)
        y -= vi.jump > 0.18f ? 2 : 1;
    sprite(i ? DRK_SIT : GIN_SIT, 10, x, y, look[i]);
    {                                        /* a tail round the paws; it flicks at a stroke. Hers is a plume, and stands up when she starts */
        int32_t d = look[i] ? -1 : 1, up = vi.nod > 0.0f, n = i ? 6 : 5, j;
        for (k = 0; k < n; k++) {
            int32_t tx = x + d * (i ? 5 + k / 2 : 4 + k), ty = i && vi.jump > 0.0f ? y - 3 - k : y - (k > 2 ? (k - 2) * (1 + up) : 0);
            uint16_t c = mix16(paint(i ? (k % 3 == 1 ? 'f' : 'd') : (k & 1 ? 'O' : 'o')), land[1], 0.2f);
            for (j = 0; j < (i ? 3 : 1); j++)
                lp(tx + d * j, ty - (j == 1), j == 2 ? mix16(paint('u'), land[1], 0.2f) : c);
        }
    }
}
static void visitors_near(void)              /* those on the dune */
{
    uint32_t i;
    int32_t x, y, k;
    if (vi.on)
        switch (vi.kind) {
        case VI_HARE: {                      /* over the dune in leaps, one stop to listen */
            float q = vi.t < 2.6f ? vi.t : vi.t < 4.2f ? 2.6f : vi.t - 1.6f, h = q * 1.9f;
            h -= fm_floorf(h);
            x = (int32_t)(126.0f - 27.0f * q);
            y = ground_y((float)x) - 2;
            k = vi.t > 2.6f && vi.t < 4.2f;
            sprite(HARE[k ? 0 : h < 0.6f], 5, x, y - (k ? 0 : (int32_t)(3.5f * fm_sin_turns(h * 0.5f))), 0);
            break;
        }
        case VI_HERON:                       /* comes to the pool while the ostinato plays; it has seen the fish */
            y = 64 - (int32_t)(40.0f * rise(fm_maxf(1.0f - vi.t * 0.6f, (vi.t - 22.0f) * 0.6f)));
            sprite(HERON, 12, 25, y, 1);
            break;
        case VI_FLY: {                       /* a dragonfly: still in the air, then somewhere else at once */
            static float dx = 60.0f, dy = 30.0f;
            uint32_t h = hash((uint32_t)(vi.t * 0.9f) * 77u + pl.seed);
            float ex = vi.t > 12.0f ? 140.0f : (float)(20u + h % 70u), ey = 30.0f + (float)(h >> 9 & 15u);
            dx += (ex - dx) * 0.16f;
            dy += (ey - dy) * 0.16f;
            x = (int32_t)dx;
            y = (int32_t)dy;
            for (k = 0; k < 5; k++)
                lp(x + k, y + (k > 3), k ? mix16(K_BLUE, K_ACC, 0.4f) : K_PALE);
            k = (int32_t)(vi.t * 14.0f) & 1;
            for (i = 0; i < 3u; i++) {
                lpd(x + 1 + (int32_t)i, y - 1 - (int32_t)i * (1 - k), K_PALE, 9);
                lpd(x + 1 + (int32_t)i, y + 1 + (int32_t)i * k, K_PALE, 7);
            }
            break;
        }
        default: break;
        }
    cat_draw(1);
    cat_draw(0);
}
