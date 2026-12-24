#include "common.h"
/* UpdateRaceClock - per-frame race clock: eases the HUD slide (D_800B07D8), advances the frame counters;
 * during the pre-race countdown (gCountdown) beeps each second and on "go" (or in mode 1) picks the
 * random start boosts and marks the best starters; steps the small animation counters, the blinking
 * colour pair and the two eased HUD values; always ticks the random generator and the 0x1E texture. */
typedef struct {
    char pad0[0x444];
    short f444, f446;
    char pad448[0x496 - 0x448];
    u16 f496;
    char pad498[0x4B0 - 0x498];
    s8 f4B0;
    char pad4B1[0x4FC - 0x4B1];
    s8 f4FC;
    char pad4FD[0x504 - 0x4FD];
} Player;
extern Player gRacers[];
extern short D_800B07D8, D_800B07DA;
extern int gTicks;
extern short D_800B0BD0;
extern int D_800B07D0, D_800B07D4, D_800B0AF0;
extern int gFrameCount, gCountdown, gCourse, gRaceTime, D_800B0D98;
extern short gMode, gNumRacers;
extern u8 D_800B0BD2;
extern u8 D_800E02BA[];
extern s8 D_800E039A;
extern u8 D_800B0E8C;
extern s8 D_800C3058, D_800C3059;
extern u8 D_800C305A, D_800C305B;
extern u8 D_800C305C[4];
extern u8 D_800C3060;
short D_800B0EF8;
extern short D_800B0EFA;
extern short D_800B0E10[];
void PlaySound(int, int, int, int);
int rand(void);
void UpdateMusicQueue(void);
void UploadSpriteFrame(int, int, int, int);

#define APPROACH(c, t, s)         \
    if ((c) < (t)) {              \
        (c) += (s);               \
        if ((t) < (c))            \
            (c) = (t);            \
    } else if ((t) < (c)) {       \
        (c) -= (s);               \
        if ((c) < (t))            \
            (c) = (t);            \
    }

void UpdateRaceClock(void) {
    u8 n = 7;
    short flag;
    int old;
    short k, best, i;

    APPROACH(D_800B07D8, D_800B07DA, gTicks * 3);
    if (D_800B0BD0 != 0) {
        D_800B07D0 += gTicks;
    } else {
        gFrameCount += gTicks;
        if (gCountdown != 0) {
            if (gCourse == 0x1E)
                flag = 0;
            else if (gCourse == 0xA)
                flag = 0;
            else if (gMode == 1 || gMode == 2 || gMode == 7 || gMode == 0x14 ||
                     gMode == 3)
                flag = 1;
            else
                flag = 0;
            old = gCountdown;
            gCountdown -= gTicks;
            if (D_800B0BD2 == 0 && flag && gCountdown < 0x78 && gCountdown / 30 < (short)((short)old / 30))
                PlaySound(9, 0x1194, 0x80, 0x80);
            if (gCountdown <= 0) {
                if (flag)
                    PlaySound(0x23, 0x157C, 0x80, 0x80);
                k = 0x7FFF / (D_800E02BA[0] * D_800E039A / 16 + 1) + 1;
                best = 0;
                for (i = 0; i < gNumRacers; i++) {
                    if (gMode == 1) {
                        if (gRacers[i].f496 & 1)
                            gRacers[i].f446 = rand() / k;
                        else if (D_800E02BA[0] < gRacers[i].f446)
                            D_800E02BA[0] = gRacers[i].f446;
                    } else {
                        gRacers[i].f446 = 0;
                    }
                    if (gRacers[i].f446 > best)
                        best = gRacers[i].f446;
                }
                D_800B0E8C = 0;
                if (best > 0) {
                    for (i = 0; i < gNumRacers; i++) {
                        if (gRacers[i].f446 == best)
                            D_800B0E8C |= 1 << i;
                    }
                }
                gCountdown = 0;
                for (i = 0; i < gNumRacers; i++) {
                    if (gMode == 1) {
                        gRacers[i].f4FC = 0xB;
                        gRacers[i].f4B0 = 0;
                        gRacers[i].f444 = gRacers[i].f446;
                    }
                    gRacers[i].f446 *= 8;
                }
            }
        } else {
            gRaceTime += gTicks * 5;
        }
        if (gMode == 0x11)
            D_800B0D98 += gTicks;
        D_800C3058 = 0;
        D_800C3059 = 0;
        D_800C305A = (D_800C305A + 1) & 1;
        D_800C305B = (D_800C305B + 1) % 3;
        D_800C305C[0] = (D_800C305C[0] + 1) % 4;
        D_800C305C[1] = (D_800C305C[1] + 1) % 5;
        D_800C305C[2] = (D_800C305C[2] + 1) % 6;
        D_800C305C[3] = (D_800C305C[3] + 1) % 7;
        D_800C3060 = (D_800C3060 + 1) % 8;
        if (gFrameCount % 120 < 60) {
            D_800B0EF8 = 0x10;
            D_800B0EFA = 0x1C;
        } else {
            D_800B0EF8 = 0x1C;
            D_800B0EFA = 0x10;
        }
        for (i = 0; i < 2; i++) {
            APPROACH(D_800B0E10[i], (&D_800B0EF8)[i], gTicks);
        }
        UpdateMusicQueue();
    }
    rand();
    D_800B0AF0 += gTicks;
    D_800B07D4 += gTicks;
    UploadSpriteFrame(0x1E, 0, n - ((D_800B07D4 & 0xF) >> 1), n);
}
