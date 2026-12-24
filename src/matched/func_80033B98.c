#include "common.h"
/* UpdateFlashes - ticks the 32 effect slots: clears the "new" flag (top bit of the timer), counts the
 * timer down (marks -0x8000 when it runs out) and fades alpha by `fade` per frame (max 255). */
typedef struct { u8 pad0[0x2A]; short timer; short pad2C; u8 alpha; u8 pad2F; s8 fade; u8 pad31[3]; } Fx;
extern int gTicks;
extern Fx gFlashes[];

void UpdateFlashes(void) {
    short i;
    short a;
    Fx *f = gFlashes;

    for (i = 0; i < 32; i++, f++) {
        f->timer &= 0x7FFF;
        if (f->timer != 0) {
            f->timer -= gTicks;
            if (f->timer < 0) {
                f->timer = -0x8000;
            }
            a = f->alpha;
            a += f->fade * gTicks;
            if (a >= 256) {
                a = 255;
            }
            f->alpha = a;
        }
    }
}
