#include "common.h"
/* AiSteer - CPU racer steering/buttons: turns toward (tx, tz), sets brake/boost/item bits from the
 * angle error, race state and the racer's current special move; returns the button mask. */
typedef struct {
    int x, y, z;            /* 0x000 */
    u16 pad0C;
    u16 dir;                /* 0x00E */
    u8 pad10[0x17E - 0x10];
    short turn;             /* 0x17E */
    u8 pad180[0x400 - 0x180];
    int f400;               /* 0x400 */
    u8 pad404[0x440 - 0x404];
    short f440;             /* 0x440 */
    u8 pad442[0x48A - 0x442];
    short f48A;             /* 0x48A */
    u8 pad48C[0x496 - 0x48C];
    u16 f496;               /* 0x496 */
    short f498;             /* 0x498 */
    u8 pad49A[0x4A0 - 0x49A];
    short f4A0;             /* 0x4A0 */
    u8 pad4A2[0x4BE - 0x4A2];
    u8 f4BE;                /* 0x4BE */
    u8 pad4BF[0x4C8 - 0x4BF];
    u8 f4C8;                /* 0x4C8 */
    u8 pad4C9[0x4D7 - 0x4C9];
    s8 f4D7;                /* 0x4D7 */
    u8 pad4D8[0x4E4 - 0x4D8];
    s8 f4E4;                /* 0x4E4 */
    u8 pad4E5[0x4F3 - 0x4E5];
    s8 f4F3;                /* 0x4F3 */
    u8 pad4F4[0x4F9 - 0x4F4];
    u8 f4F9;                /* 0x4F9 */
    u8 pad4FA[0x501 - 0x4FA];
    s8 f501;                /* 0x501 */
} Racer;
extern int gCountdown;
extern int gRaceTime;
extern s8 gSplitScreen;
extern u8 D_800C353E;
extern u8 D_800C3566;
extern int ratan2(int, int);
extern int rand(); /* BIOS rand() */
extern void InitAiModes(Racer *, int);
int abs(int);

short AiSteer(Racer *r, int tx, int ty, int tz, short want) {
    short btn = 0;
    short d;
    short ang;
    short lim;
    u8 far;
    short a;
    u8 b;

    d = (ratan2(tx - (r->x >> 5), tz - (r->z >> 5)) & 0xFFF) - r->dir;
    ang = d;
    if (d > 0x800)
        ang = d - 0x1000;
    else if (d < -0x800)
        ang = d + 0x1000;
    lim = r->turn * 4;
    if (ang > lim)
        btn |= 0x20;
    else if (ang < -lim)
        btn |= 0x80;
    if (r->f4F9 & 0x7F)
        return btn;
    far = abs(ang) > r->turn * 4;
    if (gCountdown == 0)
        btn |= 0x4000;
    if (far || (want != -1 && want != r->f498))
        btn |= 0x2000;
    a = 0;
    if (r->f4C8 != 0 || r->f4F3 == 1 || r->f4F3 == 5)
        a = 1;
    if (gRaceTime >= 0x97 && r->f400 < 0x180)
        a = 1;
    if (r->f4E4 != -1)
        a = 1;
    if (a && rand() < 0x2000)
        btn |= 0x8000;
    if (r->f496 & 0x18) {
        if (r->f496 & 2) {
            if (r->f48A == 0x1A4) {
                if (r->f501 != 0 && r->f440 > 800)
                    btn |= 0x800;
            } else if (r->f4C8 != 0)
                btn |= 0x800;
        } else if (r->f496 & 4) {
            if (r->f48A == 0x1A4) {
                if (r->f501 != 0 && (r->f496 & 0x10))
                    btn |= 0x200;
            } else if (r->f4C8 != 0)
                btn |= 0x800;
        } else if (r->f501 != 0 || r->f4C8 != 0)
            btn |= 0x800;
    } else {
        b = 0;
        if (gSplitScreen != 0 || (D_800C353E & 1) || (r->f4D7 > 0 && r->f4BE > D_800C3566))
            b = 1;
        if (r->f496 & 2) {
            if (r->f48A == 0x1A4) {
                if (!b) {
                    r->f48A = 0xD2;
                    InitAiModes(r, 1);
                } else
                    btn |= 0x800;
            } else if (r->f4C8 != 0)
                btn |= 0x800;
        } else if (r->f496 & 4) {
            if (r->f48A == 0x1A4) {
                if (b)
                    btn |= 0x200;
                else {
                    r->f48A = 0xD2;
                    InitAiModes(r, 1);
                }
            } else if (r->f4C8 != 0)
                btn |= 0x800;
        } else if ((b && abs(r->f4A0) < 0x180) || r->f4C8 != 0)
            btn |= 0x800;
    }
    return btn;
}

/* RandomAiButtons - hidden helper: random "use item" pick (rand()/128 < 8: 1-in-4 weak (0x100), else strong (0x400)). */
short RandomAiButtons(void) {
    short b = 0;
    int strong;
    if ((short)(rand() / 128) < 8) {
        if (rand() >= 0x4000) {
            b = 0x100;
        } else {
            strong = 0x400;
            b = strong;
        }
    }
    return b;
}
