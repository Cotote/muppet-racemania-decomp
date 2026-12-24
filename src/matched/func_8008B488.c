#include "common.h"
/* SetRacerVehicle - assigns a character to a racer (random unused unlocked one via PickChar when 0xFF or
 * invalid), its kart, stats (4 bytes) and derived top speed. PickChar is the same inline as in
 * InitSession. */
typedef struct { u8 a, b, c, d; } Stat4;
typedef struct {
    u8 pad000[0x184];
    u16 f184;                 /* 0x184 */
    u16 pad186;
    union { Stat4 s; struct { u16 lo, hi; } w; } st;   /* 0x188 */
    u8 pad18C[0x438 - 0x18C];
    short f438;               /* 0x438 */
    short f43A;               /* 0x43A */
    u8 pad43C[0x4A5 - 0x43C];
    u8 f4A5;                  /* 0x4A5 */
    u8 pad4A6[0x4B2 - 0x4A6];
    u8 chr;                   /* 0x4B2 */
    u8 pad4B3[0x4D7 - 0x4B3];
    s8 f4D7;                  /* 0x4D7 */
    u8 pad4D8[0x504 - 0x4D8];
} Player;
typedef struct { u8 pad0[0xE]; u8 flags; u8 kart; u8 f10; u8 pad11[3]; } Chr20;
extern Player gRacers[];
extern u8 D_800C3028[];
extern Chr20 gCharacterIcons[];
extern Stat4 D_800AC038[];
extern int rand();

static inline short PickChar(short n) {
    int d = 683;
    short r, j;

retry:
    r = rand() / d;
    for (j = 0; j < n; j++) {
        if (r == gRacers[j].chr) {
            goto retry;
        }
    }
    if (D_800C3028[r] == 0xFF) {
        goto retry;
    }
    if (!(gCharacterIcons[r].flags & 1)) {
        goto retry;
    }
    return r;
}

void SetRacerVehicle(Player *p, short chr) {
    if (chr == 0xFF || D_800C3028[chr] == 0xFF)
        chr = PickChar(p->f4D7);
    p->chr = chr;
    p->f4A5 = D_800C3028[p->chr];
    p->st.s = D_800AC038[p->chr];
    p->f43A = 0;
    p->f438 = (p->f184 - p->st.w.lo - p->st.w.hi) << 5;
}
