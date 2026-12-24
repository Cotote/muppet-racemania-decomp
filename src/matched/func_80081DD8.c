#include "common.h"
/* CheckCheckpoint - checkpoint crossing: tests the racer against the next checkpoint line; on the final one records the finish place/time, best lap and sounds. */
typedef struct {
    int x, y, z;
    u8 pad00C[0x2E8 - 0xC];
    int px;                   /* 0x2E8 */
    int py;
    int pz;                   /* 0x2F0 */
    u8 pad2F4[0x358 - 0x2F4];
    int time;                 /* 0x358 */
    u8 pad35C[0x388 - 0x35C];
    int unk388;               /* 0x388 */
    u8 pad38C[0x496 - 0x38C];
    u16 unk496;               /* 0x496 */
    u8 pad498[0x4B1 - 0x498];
    u8 unk4B1;                /* 0x4B1 */
    u8 unk4B2;                /* 0x4B2 */
    u8 pad4B3[0x4BE - 0x4B3];
    u8 place;                 /* 0x4BE */
    u8 pad4BF[0x4C6 - 0x4BF];
    u8 cp;                    /* 0x4C6 */
    u8 unk4C7;                /* 0x4C7 */
    u8 pad4C8[2];
    u8 unk4CA;                /* 0x4CA */
    u8 pad4CB[0x4D7 - 0x4CB];
    s8 unk4D7;                /* 0x4D7 */
    u8 pad4D8[0x4DD - 0x4D8];
    s8 unk4DD;                /* 0x4DD */
    u8 pad4DE[0x4F9 - 0x4DE];
    s8 unk4F9;                /* 0x4F9 */
} Player;
typedef struct { int x, y, z; } P3;
typedef struct { u16 n; u16 pad; P3 pts[1]; } CPList;
typedef struct { int time; u8 who; u8 car; u16 flags; } Rec;
extern short gModeFlags;
extern short D_800B07E6;
extern u8 D_800B0816;
extern s8 *gRandomBytes;
extern int D_800B0C20;
extern s8 gSplitScreen;
extern short D_800B0CC8;
extern u8 D_800B0CD8;
extern u8 D_800B0DF7[];
extern short gNumCameras;
extern s8 D_800B0E32;
extern s8 D_800B0E38;
extern CPList *gLevelSections[];

extern Rec gBestTimes[][4];
extern int IsLeftOfLine(int, int, int, int, int, int);
extern void QueueVoiceJingle(int, int);
extern void PlaySound(int, int, int, int);

void CheckCheckpoint(Player *p) {
    CPList *list;
    short n;
    P3 *a, *b;
    int px, x, pz, z, t;

    if (D_800B07E6 == 0 && gLevelSections[6] != 0) {
        n = gLevelSections[6]->n;
        if (!(n & 1) && n >= 4) {
            if (gModeFlags & 4)
                a = &gLevelSections[6]->pts[n - (short)(p->cp * 2 + 2)];
            else
                a = &gLevelSections[6]->pts[p->cp * 2];
  
            b = a + 1;
            px = p->px >> 9;
            pz = p->pz >> 9;
            x = p->x >> 9;
            z = p->z >> 9;
            if ((gModeFlags & 4
                 && IsLeftOfLine(px, pz, a[1].x >> 4, a[1].z >> 4, a->x >> 4, a->z >> 4)
                 && !IsLeftOfLine(x, z, a[1].x >> 4, a[1].z >> 4, a->x >> 4, a->z >> 4)
                 && IsLeftOfLine(x, z, px, pz, a[1].x >> 4, a[1].z >> 4)
                 && IsLeftOfLine(x, z, a->x >> 4, a->z >> 4, px, pz))
                || (gModeFlags == 0
                 && IsLeftOfLine(px, pz, a->x >> 4, a->z >> 4, b->x >> 4, b->z >> 4)
                 && !IsLeftOfLine(x, z, a->x >> 4, a->z >> 4, b->x >> 4, b->z >> 4)
                 && IsLeftOfLine(x, z, px, pz, a->x >> 4, a->z >> 4)
                 && IsLeftOfLine(x, z, b->x >> 4, b->z >> 4, px, pz))) {
                p->cp++;
                if (p->cp == gLevelSections[6]->n >> 1) {
                    px = p->time % 3;
                    p->time = p->time / 3 * 3;
                    if (px >= 2)
                        p->time += 3;
                    p->place = D_800B0CD8;
                    D_800B0DF7[D_800B0CD8] = p->unk4D7;
                    p->unk4C7 = 2;
                    p->unk4CA = p->place;
                    if (p->unk4D7 < gNumCameras) {
                        QueueVoiceJingle(p->unk4B2, p->place == 1 ? 3 : 2);
                    } else if (p->place == 1) {
                        p->unk4DD |= *gRandomBytes++ < 0 ? 4 : 2;
                    } else {
                        p->unk4DD |= *gRandomBytes++ < 0 ? 0x20 : 0x10;
                    }
                    if (D_800B0C20 == -1)
                        D_800B0C20 = p->time;
                    if (D_800B0CC8 != 0)
                        p->unk388 = (gLevelSections[17]->n + 1 + (gNumCameras - D_800B0CD8)) << 7;
                    if (gModeFlags == 0 && !(p->unk496 & 1)) {
                        if (p->time < gBestTimes[D_800B0E38][D_800B0E32].time) {
                            D_800B0816 = p->unk4D7;
                            gBestTimes[D_800B0E38][D_800B0E32].time = p->time;
                            gBestTimes[D_800B0E38][D_800B0E32].car = p->unk4B1;
                            gBestTimes[D_800B0E38][D_800B0E32].who = p->unk4B2;
                        }
                    }
                    D_800B0CD8++;
                    if (gSplitScreen == 0 && gModeFlags == 0) {
                        if (!(gBestTimes[D_800B0E38][D_800B0E32].flags & 2)) {
                            gBestTimes[D_800B0E38][D_800B0E32].flags |= 2;
                            PlaySound(0x24, 0x1388, 0x80, 0x80);
                        }
                    }
                    p->unk4F9 = -0x80;
                    p->unk496 |= 1;
                }
            }
        }
    }
}
