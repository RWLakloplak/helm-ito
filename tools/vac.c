/* Makes dither.inc: a 64 x 64 void-and-cluster threshold map (R. Ulichney, 1993).
 *   cc -O2 -o vac tools/vac.c -lm && ./vac > dither.inc
 * Every pixel gets a rank. Each next dot goes into the largest void between the dots already there, so at any grey the
 * dots lie evenly but without the rows and crosses of a Bayer map. The map closes on itself, so its tiles do not show.
 * SIGMA is how far a dot "pushes": 1.3 finer, 1.9 softer. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N 64
#define NN (N * N)
#define SIGMA 1.5
static double K[NN], e[NN], e0[NN];
static unsigned char on[NN], on0[NN];
static int rank[NN];
static void put(int p, int v)
{
    int x, y, px = p % N, py = p / N;
    on[p] = v > 0;
    for (y = 0; y < N; y++)
        for (x = 0; x < N; x++)
            e[y * N + x] += v * K[((y - py) & (N - 1)) * N + ((x - px) & (N - 1))];
}
static int find(int want, int most)          /* the tightest cluster (of dots), or the largest void (of gaps) */
{
    int i, b = -1;
    for (i = 0; i < NN; i++)
        if (on[i] == want && (b < 0 || (most ? e[i] > e[b] : e[i] < e[b])))
            b = i;
    return b;
}
int main(void)
{
    int x, y, i, n = 0, p, q;
    for (y = 0; y < N; y++)
        for (x = 0; x < N; x++) {
            int dx = x > N / 2 ? N - x : x, dy = y > N / 2 ? N - y : y;
            K[y * N + x] = exp(-(dx * dx + dy * dy) / (2 * SIGMA * SIGMA));
        }
    srand(7);
    while (n < NN / 10)
        if (!on[p = rand() % NN]) { put(p, 1); n++; }
    for (;;) {                               /* even the first dots out: the tightest moves to the largest void */
        p = find(1, 1); put(p, -1);
        q = find(0, 0); put(q, 1);
        if (p == q) break;
    }
    memcpy(on0, on, sizeof on); memcpy(e0, e, sizeof e);
    for (i = n - 1; i >= 0; i--) { p = find(1, 1); put(p, -1); rank[p] = i; }
    memcpy(on, on0, sizeof on); memcpy(e, e0, sizeof e);
    for (i = n; i < NN; i++) { p = find(0, 0); put(p, 1); rank[p] = i; }
    printf("/* 64 x 64 void-and-cluster thresholds, 0 .. 255: made by tools/vac.c */\nstatic const uint8_t VC[64][64] = {\n");
    for (y = 0; y < N; y++) {
        printf("    {");
        for (x = 0; x < N; x++) printf("%d%s", rank[y * N + x] * 256 / NN, x < N - 1 ? "," : "},\n");
    }
    puts("};");
    return 0;
}
