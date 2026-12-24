#include "common.h"
/* Notes: c is reused for the character id. Keys: short q = rand/d for the j-loop, then int c = q
 * (sign-extended) for the checks/stores; (short)ch compares. */
/* InitRaceGrid - sets up the race grid: the human players keep their chosen karts/characters, the
 * remaining CPU slots (up to 6) get random unlocked karts not already taken, each with its driver
 * (or a random unlocked character that has a model); then resets the finishing order. */
typedef struct {
    u8 count;               /* 0x1DEF humans */
    u8 chr[8];              /* 0x1DF0 */
    u8 kart[8];             /* 0x1DF8 */
    u8 f12[0x30];           /* 0x1E00 */
    u8 order[8];            /* 0x1E30 */
    u8 f4A[0x10];           /* 0x1E38 */
    u8 mode;                /* 0x1E48 */
    u8 f5B;                 /* 0x1E49 */
    u8 pad5C[2];
    u8 f5E;                 /* 0x1E4C */
} Grid;
typedef struct { u8 pad[0x4B2]; u8 kart; u8 pad4B3[0x51]; } Racer;
typedef struct { u8 pad[0xE]; u8 flags; u8 chr; u8 pad10[4]; } Kart;
typedef struct { u8 pad[3]; u8 flags; } Flag4;
extern u8 D_800C1DEE;
extern Grid D_800C1DEF;
extern Racer gRacers[];
extern u8 D_800B0B28[];
extern u8 D_800B0C18[];
extern u8 D_800C3028[];
extern Kart gCharacterIcons[];
extern Flag4 gVehicleInfo[];
extern u8 D_800D1560[];
extern int rand(void);

void InitRaceGrid(void) {
    short i, j;
    int c;
    int ch;
    short q;
    short d, d2;
    u8 k;
    Racer *r;

    i = 0;
    D_800C1DEF.f5E = D_800C1DEF.mode == 2;
    D_800C1DEE = 0;
    for (; i < D_800C1DEF.count; i++) {
        k = D_800B0B28[i];
        D_800C1DEF.f12[i] = 0;
        r = &gRacers[i];
        r->kart = k;
        D_800C1DEF.kart[i] = k;
        D_800C1DEF.chr[i] = D_800B0C18[i];
    }
    for (i = D_800C1DEF.count; i < 6; i++) {
        D_800C1DEF.f12[i] = 0;
        d = 683;
    again:
        q = rand() / d;
        for (j = 0; j < i; j++) {
            if (q == gRacers[j].kart)
                goto again;
        }
        c = q;
        if (D_800C3028[c] == 0xFF)
            goto again;
        if (!(gCharacterIcons[c].flags & 1))
            goto again;
        ch = i;
        ch <<= 16; /* sign-extend by hand, in the same variable */
        ch >>= 16;
        gRacers[ch].kart = c;
        D_800C1DEF.kart[ch] = c;
        c = gCharacterIcons[(u8)c].chr;
        if ((short)c == 0xFF || D_800D1560[(short)c] == 0xFF) {
            d2 = 683;
        again2:
            c = (short)(rand() / d2);
            if (!(gVehicleInfo[c].flags & 1))
                goto again2;
            if (D_800D1560[c] == 0xFF)
                goto again2;
        }
        D_800C1DEF.chr[i] = c;
    }
    for (i = 0; i < 8; i++) {
        D_800C1DEF.order[i] = i;
        D_800C1DEF.f4A[i] = 0;
    }
    D_800C1DEF.f5B = 0;
}
