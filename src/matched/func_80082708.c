#include "common.h"
/* Note: n is reused (rounded lap time, then the 0x10 for f4FF). */
/* UpdateRaceProgress - per-racer race progress: in timed/elimination modes finishes a racer whose position
 * score ran out (puff, voice line, finishing place); otherwise accumulates the lap time, detects the
 * start/finish line crossing from the three track sectors (IsLeftOfLine), rounds and records the lap
 * (track records, best lap, voice), counts laps/places and handles the finish. */
typedef struct {
    int x, y, z;
    char padC[0x2F4 - 0xC];
    int f2F4, f2F8, f2FC;
    char pad300[0x330 - 0x300];
    int f330;
    char pad334[4];
    int f338;
    char pad33C[4];
    int f340;
    char pad344[0x358 - 0x344];
    int f358;
    int f35C[10];
    int f384;
    int f388;
    char pad38C[0x440 - 0x38C];
    short f440;
    char pad442[0x496 - 0x442];
    u16 f496;
    char pad498[0x4B0 - 0x498];
    s8 f4B0;
    u8 f4B1, f4B2;
    char pad4B3[0x4BE - 0x4B3];
    u8 f4BE, f4BF, f4C0, f4C1;
    char pad4C2[0x4C7 - 0x4C2];
    u8 f4C7;
    char pad4C8[0x4CA - 0x4C8];
    u8 f4CA;
    char pad4CB[0x4D7 - 0x4CB];
    s8 f4D7;
    char pad4D8[0x4DD - 0x4D8];
    s8 f4DD;
    char pad4DE[0x4F1 - 0x4DE];
    s8 f4F1;
    char pad4F2[0x4F9 - 0x4F2];
    s8 f4F9;
    char pad4FA[0x4FC - 0x4FA];
    s8 f4FC;
    char pad4FD[0x4FF - 0x4FD];
    s8 f4FF;
    char pad500[4];
} Player;
typedef struct { int time; u8 f4, f5; u16 flags; } Rec;
extern Player gRacers[];
extern short D_800B07E6;
extern int gCountdown;
extern short gMode, gEvent, gNumCameras, gNumRacers, gNumLaps;
extern short gModeFlags;
extern int gCourse;
extern u8 *gRandomBytes;
extern u8 D_800B0CD8;
extern int gTicks;
extern u8 D_800AC22F[][20];
extern u8 D_800D1560[];
extern int *D_800D1C54;
extern u16 *D_800D1C5C;
extern s8 D_800B0E32, D_800B0E38;
extern Rec gBestTimes[][4];
extern s8 D_800B0816;
extern int D_800B0DD0;
extern int D_800E02BC[];
extern s8 D_800B07FE;
extern s8 gSplitScreen;
void SpawnParticle(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
void SetTweenTarget(Player *, int, int, int, int, int, int, int);
void QueueVoiceJingle();
void GetSteerSteps(Player *, int);
int RandomFreeCharacter(short);
int RandomVehicle(void);
void InitRacer(Player *, int, int, int, int);
void CheckCheckpoint(Player *);
int IsLeftOfLine(int, int, int, int, int, int);
void PlaySoundAt(int, int, int, int, int, int, int);
void PlaySound(int, int, int, int);

void UpdateRaceProgress(Player *p) {
    int t, k;
    short i;
    int x, z; short s;
    short sec;
    int *a;
    int lim;
    int n;
    u8 c;

    if (D_800B07E6 != 0 || gCountdown != 0 || gMode == 0x14)
        return;
    if (gMode == 2 || gMode == 7 || (gModeFlags & 8)) {
        if (p->f4C7 == 0) {
            if (p->f440 >= 1000 || (gCourse == 0x1E && p->f440 >= 0x7D)) {
                SpawnParticle(p->f330, p->f338, p->f340, p->f2F4, p->f2F8, p->f2FC, 0, *gRandomBytes++ * 16, 0, 0x11,
                              0x80, 0x80, 0x80, 0x180, 0x180, 0x20);
                if (p->f4F1 == -1)
                    SetTweenTarget(p, 0x400, 0x400, 0x400, 0x1000, 0x1000, 0x1000, 0x3C);
                if (!(gModeFlags & 8)) {
                    p->f440 = (p->f4BE = D_800B0CD8) + 1000;
                    D_800B0CD8--;
                }
                p->f4C7 = 2;
                if (p->f4D7 < gNumCameras && gCourse != 0x1E)
                    QueueVoiceJingle(p->f4B2, 2);
                else
                    p->f4DD |= ((s8)*gRandomBytes++ < 0) ? 0x20 : 0x10;
                p->f4F9 = -0x80;
                p->f496 |= 1;
                GetSteerSteps(p, 1);
                if (gCourse == 0x1E) {
                    x = RandomFreeCharacter(gNumRacers);
                    z = D_800AC22F[x][0];
                    if (z == 0xFF || D_800D1560[z] == 0xFF)
                        z = RandomVehicle();
                    InitRacer(p, x, z, *gRandomBytes++ % gNumRacers, 1);
                    SpawnParticle(p->f330, p->f338, p->f340, p->f2F4, p->f2F8, p->f2FC, 0, *gRandomBytes++ * 16, 0,
                                  0x11, 0x80, 0x80, 0x80, 0x180, 0x180, 0x20);
                }
            } else if (!(gModeFlags & 8)) {
                p->f358 += gTicks * 5;
                if (p->f358 > (lim = 0x2BF20))
                    p->f358 = lim;
            }
        }
        if (!(gModeFlags & 8))
            return;
    } else if (gEvent == 3) {
        if (p->f4C7 == 0) {
            CheckCheckpoint(p);
            p->f358 += gTicks * 5;
            if (p->f358 > 0x2BF20)
                p->f358 = 0x2BF20;
        }
        return;
    }
    if (p->f4BF < gNumLaps && gMode != 0xA && gMode != 0x11 && p->f358 < (lim = 0x2BF20)) {
    p->f35C[p->f4BF] += gTicks * 5;
    p->f358 = 0;
    for (i = 0; i <= p->f4BF; i++)
        p->f358 += p->f35C[i];
    if (p->f358 > lim)
        p->f358 = lim;
    a = D_800D1C54;
    if (a != 0) {
    x = p->x >> 9;
    z = p->z >> 9;
    s = IsLeftOfLine(x, z, a[7] >> 4, a[9] >> 4, a[4] >> 4, a[6] >> 4);
    s |= IsLeftOfLine(x, z, a[1] >> 4, a[3] >> 4, a[4] >> 4, a[6] >> 4) << 1;
    s |= IsLeftOfLine(x, z, a[7] >> 4, a[9] >> 4, a[10] >> 4, a[12] >> 4) << 2;
    sec = s;
    if ((!(gModeFlags & 2) && sec == 7 && p->f4C0 == 6) || ((gModeFlags & 2) && sec == 6 && p->f4C0 == 7)) {
        if (p->f4C1 == 0) {
            t = p->f35C[p->f4BF];
            x = t % 3;
            n = t / 3;
            p->f35C[p->f4BF] = n;
            p->f35C[p->f4BF] *= 3;
            if (x >= 2)
                p->f35C[p->f4BF] += 3;
            if (p->f4D7 < gNumCameras && !(p->f496 & 1) && !(gModeFlags & 2)) {
                if (p->f35C[p->f4BF] < gBestTimes[D_800B0E38][D_800B0E32].time) {
                    D_800B0816 = p->f4D7;
                    gBestTimes[D_800B0E38][D_800B0E32].time = p->f35C[p->f4BF];
                    gBestTimes[D_800B0E38][D_800B0E32].f5 = p->f4B1;
                    gBestTimes[D_800B0E38][D_800B0E32].f4 = p->f4B2;
                }
            }
            if (p->f384 == 0 || p->f35C[p->f4BF] < p->f384)
                p->f384 = p->f35C[p->f4BF];
            if (D_800B0DD0 == 0 || p->f384 < D_800B0DD0)
                D_800B0DD0 = p->f384;
            p->f4BF++;
            PlaySoundAt(0x22, 0x1500, 0xA0, p->x, p->y, p->z, -1);
            if (p->f4BF == gNumLaps || D_800B0CD8 >= 2) {
                p->f4C7 = 1;
                p->f4F9 = -0x80;
                c = D_800B0CD8;
                p->f4BE = c;
                p->f496 |= 1;
                if (p->f4D7 < gNumCameras) {
                    QueueVoiceJingle(p->f4B2, k = (c == 1) ? 3 : 2, k);
                } else if (c == 1) {
                    p->f4DD |= ((s8)*gRandomBytes++ < 0) ? 4 : 2;
                } else {
                    p->f4DD |= ((s8)*gRandomBytes++ < 0) ? 0x20 : 0x10;
                }
                if ((gModeFlags & 0x10) && p->f4BE == 1 && p->f4D7 == 0) {
                    *D_800E02BC |= p->f4BE << D_800B07FE;
                    gBestTimes[D_800B0E38][D_800B0E32].flags |= 0x40;
                    PlaySound(0x24, 0x1388, 0x80, 0x80);
                }
                if (p->f4BF < gNumLaps) {
                    for (i = 0; i < gNumRacers; i++) {
                        if (i == p->f4D7)
                            continue;
                        if (gRacers[i].f4C7 == 0 && p->f4BF - 1 < gRacers[i].f4BF)
                            p->f4BE++;
                    }
                    p->f358 = 0;
                    for (i = 0; i < p->f4BF; i++)
                        p->f358 += p->f35C[i];
                }
                n = 0x10;
                p->f4CA = p->f4BE;
                p->f4FF = n;
                if (D_800D1C5C != 0) {
                    p->f388 = *D_800D1C5C * p->f4BF + (gNumRacers + 1) - D_800B0CD8;
                    if (p->f4D7 == 0 && gSplitScreen == 0 &&
                        (gModeFlags == 0 || (gCourse == 0x1F && (gModeFlags & 8))) && p->f4BE == 1) {
                        if (!(gBestTimes[D_800B0E38][D_800B0E32].flags & 2)) {
                            gBestTimes[D_800B0E38][D_800B0E32].flags |= 2;
                            PlaySound(0x24, 0x1388, 0x80, 0x80);
                        }
                    }
                }
                D_800B0CD8++;
            } else if (p->f4BF == gNumLaps - 1) {
                p->f4FC = 8;
                p->f4B0 = 0;
            } else if (p->f4BF < gNumLaps) {
                p->f4FC = p->f4BF - 1;
                p->f4B0 = 0;
            }
        }
        p->f4C1 = 0;
    } else if ((!(gModeFlags & 2) && sec == 6 && p->f4C0 == 7) || ((gModeFlags & 2) && sec == 7 && p->f4C0 == 6)) {
        if (p->f4C1 == 1 && D_800D1C5C != 0)
            p->f388 += *D_800D1C5C;
        p->f4C1 = 1;
    }
    p->f4C0 = sec;
    }
    }
}
