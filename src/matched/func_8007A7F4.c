#include "common.h"
/* PlayVoiceLines - character voice lines: for each racer, counts down the voice timer and plays the first
 * requested line (bit mask at 0x4DD) that the character has; a missing line (-1) falls through to the
 * next one. 2D sound in menus (D_800B07CB), positional otherwise.
 * Notes: Say() copies the id before testing the timer; the reset of that copy at the end of one branch
 * is what makes GCC keep it as a separate register. */
typedef struct {
    int x, y, z;
    u8 pad00C[0x4B2 - 0xC];
    u8 chr;                 /* 0x4B2 */
    u8 pad4B3[0x4DD - 0x4B3];
    s8 mask;                /* 0x4DD */
    u8 pad4DE[0x4F5 - 0x4DE];
    s8 timer;               /* 0x4F5 */
    u8 pad4F6[0x504 - 0x4F6];
} Racer;
extern Racer gRacers[];
extern s8 D_800AC232[][20];
extern s8 D_800B07CB;
extern int gTicks;
extern void PlaySound(int, int, int, int);
extern void PlaySoundAt(int, short, short, int, int, int, short);

static inline void Say(Racer *r, int snd) {
    int s = snd;

    if (r->timer == 0) {
        if (D_800B07CB != 0) {
            PlaySound(s, r->chr == 0x11 ? 0x1500 : 0x1800, 0xA0, 0xA0);
        } else {
            PlaySoundAt(s, r->chr == 0x11 ? 0x1500 : 0x1800, 0xA0, r->x, r->y, r->z, -1);
            s = 0;
        }
        r->timer = 0x3C;
    }
}

void PlayVoiceLines(short n) {
    Racer *r;
    short i, k;
    int snd;
    r = gRacers;
    for (i = 0; i < n; i++, r++) {
        if (r->timer != 0) {
            r->timer -= gTicks;
            if (r->timer < 0)
                r->timer = 0;
        }
        for (k = 0; k < 6; k++) {
            if ((r->mask >> k) & 1) {
                snd = D_800AC232[r->chr][k];
                if (snd != -1)
                    goto play;
                if (k < 5)
                    r->mask |= 1 << (k + 1);
            }
        }
        continue;
    play:
        Say(r, snd);
    }
}
