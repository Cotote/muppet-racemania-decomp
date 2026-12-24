#include "common.h"
/* StepSprings - steps three damped springs per axis (run gTicks times per frame): two driven by
 * the neighbouring value scaled by `gain` (or a fixed gain), the third pulled towards `target` and
 * kicked by the next two bytes of the shake script gRandomBytes; each position is clamped.
 * The limit goes through `lim` (so `pos > lim` stays a register compare) and the two sign-crossing
 * tests are separate if/else-if copies that GCC merges. */
extern u16 gTicks;
extern s8 *gRandomBytes;

#define SPRING(pos, vel, LIM)                                   \
    old = pos;                                                  \
    if (pos < 0)                                                \
        vel += 0x80;                                            \
    else if (pos > 0)                                           \
        vel -= 0x80;                                            \
    pos += vel;                                                 \
    if (old < 0 && pos > 0)                                     \
        vel = vel * 3 / 4;                                      \
    else if (old > 0 && pos < 0)                                \
        vel = vel * 3 / 4;                                      \
    lim = LIM;                                                  \
    if (pos < -lim)                                             \
        pos = -lim;                                             \
    else if (pos > lim)                                         \
        pos = lim;                                              \
    t = pos;                                                    \
    if (t < 0)                                                  \
        t = -t;                                                 \
    if (t == lim)                                               \
        vel = 0;

void StepSprings(int *p, int target, short gain, short mode) {
    short k;
    short n;
    short f;
    int d;
    short old;
    int t;
    int lim;

    for (k = 0; k < 3; k++, p++) {
        n = gTicks;
        do {
            if (k < 2) {
                if (k == 0)
                    f = gain;
                else if (mode == -1)
                    f = 0x30;
                else
                    f = 0x18;
                p[3] += p[1] * f / 4096;
                p[9] += p[7] * f / 4096;
            } else {
                f = (mode == -1) ? 3 : 2;
                d = target - p[12];
                p[15] += (f == 3) ? d >> 7 : d >> 8;
                p[3] += *gRandomBytes++ * f;
                p[9] += *gRandomBytes++ * f;
            }
            SPRING(p[0], p[3], 0x4000);
            SPRING(p[6], p[9], 0x4000);
            if (k == 2) {
                SPRING(p[12], p[15], 0x10000);
            }
        } while (--n > 0);
    }
}
