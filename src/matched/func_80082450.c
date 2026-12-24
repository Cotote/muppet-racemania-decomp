#include "common.h"
/* SimulateBattle - battle fast-forward: while 2+ cars are still in, picks random attacker/victim pairs
 * from the random byte stream, adds hit points/damage, and knocks the victim out at 1000 damage. */
typedef struct {
    u8 pad0[0x43C];
    u16 f43C, f43E, f440;
    u8 pad442[0x36];
    short f478;
    u8 pad47A[0x1C];
    u16 f496;
    u8 pad498[0x26];
    u8 f4BE;
    u8 pad4BF[8];
    u8 f4C7;
    u8 pad4C8[0x31];
    s8 f4F9;
    u8 pad4FA;
    u8 f4FB;
    u8 pad4FC[8];
} Car;
extern Car gRacers[];
extern u8 *gRandomBytes;
extern u8 D_800B0CD8;
extern short gNumRacers;
extern void GetSteerSteps(Car *, int);

void SimulateBattle(void) {
    short alive;
    short i;
    Car *a;
    Car *b;

    alive = 0;
    for (i = 0; i < gNumRacers; i++) {
        if (gRacers[i].f4C7 == 0)
            alive++;
    }
    goto test;
loop:
    {
    pick_a:
        a = &gRacers[*gRandomBytes++ % gNumRacers];
        if (a->f4C7 != 0)
            goto pick_a;
    pick_b:
        b = &gRacers[*gRandomBytes++ % gNumRacers];
        if (b->f4C7 != 0 || b == a)
            goto pick_b;
        if (*gRandomBytes++ >= 0x40)
            i = *gRandomBytes++ + 1;
        else
            i = 100;
        a->f43C += i;
        if (i != 100 && a->f478 < i)
            a->f478 = i;
        b->f43E += i;
        b->f440 += i;
        if ((short)b->f440 >= 1000) {
            b->f440 = D_800B0CD8 + 1000;
            b->f4BE = D_800B0CD8;
            b->f496 |= 1;
            D_800B0CD8--;
            b->f4C7 = 2;
            b->f4F9 = -0x80;
            GetSteerSteps(b, 1);
            alive--;
            a->f4FB++;
        }
    }
test:
    if (alive >= 2)
        goto loop;
}
