#include "names.h"
/* UpdateBlinkLights - blinking level lights: each entry is on for `on` ticks and off for `off` ticks of the
 * frame counter gFrameCount; when one switches on, spawns effect 0x11 at its spot in level section 16. */
typedef struct { int x, y, z; } P3;
typedef struct { short on, off; char pad[4]; signed char state; char pad2[3]; } Blink;
typedef struct { P3 p; char rest[0x3C - 0xC]; } Spot;
typedef struct { int n; Spot e[1]; } SpotTbl;
extern SpotTbl *gLevelSections[];
extern Blink D_800D19C0[];
extern int gFrameCount;
signed char D_800B0C58;
extern void PlaySoundAt(int, int, int, int, int, int, int);

void UpdateBlinkLights(void) {
    Blink *p;
    P3 *q;
    short i;
    short old;
    if (D_800B0C58 != 0) {
        p = D_800D19C0;
        for (i = 0; i < D_800B0C58; i++, p++) {
            old = p->state;
            if (p->on == 0 || p->off == 0 || gFrameCount % (p->on + p->off) < p->on)
                p->state = 1;
            else
                p->state = 0;
            if (p->on != 0 && p->off != 0 && old == 0 && p->state == 1) {
                q = &gLevelSections[16]->e[i].p;
                PlaySoundAt(0x11, 0x1600, 0x40, q->x << 5, q->y << 5, q->z << 5, -1);
            }
        }
    }
}
