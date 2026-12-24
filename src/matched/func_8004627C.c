/* verify-rodata: 0x80022670 */
#include "common.h"
/* LoadTrack - loads the current track (or the memory-card screen when gCourse is 10): unpacks
 * the shared data once, resets the 22 sprite slots, loads the track's texture file, its model data,
 * the scenery/pickup tables and (for tracks that have one) the extra animation bank; returns 1. */
typedef struct { short id, f2, f4, f6; int pad[2]; } Slot;
typedef struct { u8 pad[0xA]; u16 flags; } TrackInfo;
int D_800B0D84;
u8 D_800B0638;
int D_800B0DDC;
int D_800B0EFC;
int D_800B0FA0;
int D_800B0CF8;
int gWorkBuffer;
int D_800B0A68;
s8 D_800B0670;
u32 D_800B0A7C;
int D_800B0F58;
extern int gCourse;
extern char *D_800ACAA0[];
extern char D_800DD6E8[];
extern char gTextBuf[];
extern u8 gHeapArea[];
extern u8 D_800E3DD8[];
extern u8 D_800E3E60[];
extern Slot gTextures[];
extern u8 *gRandomBytes;
extern char D_800B0674[];
extern char D_800B067C[];
extern int D_800B0EE8;
extern int D_800B0A5C;
extern int gLevelFile;
extern int D_800B0C4C;
extern TrackInfo gCourseInfo[];
extern int ResetViewState(void);
extern int strcpy_(char *, char *);
extern int strcat(char *, char *);
extern int LoadSelectAssets(int *, int *);
extern int LoadBossAssets(int *, int *, int);
extern int CalcVehiclePartHeights(void);
extern int CalcCharacterHeights(void);
extern int LoadFile(char *, int);
extern short GetTPage(int, int, int, int);
extern int sprintf(char *, char *, ...);
extern int LoadResourcePack(char *);
extern int InitSpriteTable(void);
extern int InitTrackData(int, int);
extern int LoadTerFile(int *);
extern int SetLevelPointers(void);
extern int LoadAxeFile(int *);
extern int SetupModelFile(void);

int LoadTrack(void) {
    int a, b;
    short ret;
    int track;
    int i;
    int c;
    int n;
    int unused[2]; /* reserves 8 bytes of stack in the original */

    ret = 1;
    D_800B0D84 = 0;
    ResetViewState();
    track = gCourse;
    strcpy_(D_800DD6E8, D_800ACAA0[track]);
    if (D_800B0638 == 0) {
        b = (int)gHeapArea;
        a = 0;
        D_800B0DDC = (int)gHeapArea;
        LoadSelectAssets(&a, &b);
        D_800B0638 = 1;
        D_800B0EFC = a;
        D_800B0FA0 = (b - D_800B0DDC + 4) & ~3;
    }
    if (gCourse != 10) {
        b = D_800B0FA0 + (int)gHeapArea;
        a = D_800B0EFC;
        LoadBossAssets(&a, &b, D_800B0EFC);
        CalcVehiclePartHeights();
        CalcCharacterHeights();
    }
    if (gCourse == 10) {
        strcpy(gTextBuf, "bits\\memory.bin");
        b = (LoadFile(gTextBuf, (int)D_800E3DD8) & 0xFFFFC) + (int)D_800E3E60;
    }
    for (i = 0; i < 16; i++) {
        gTextures[i].id = GetTPage(0, 0, 0, 0);
        gTextures[i].f4 = 0;
        gTextures[i].f6 = 0;
    }
    for (i = 16; i < 22; i++) {
        gTextures[i].id = GetTPage(0, 0, 0, 0);
        gTextures[i].f4 = 0;
        gTextures[i].f6 = 0;
    }
    for (i = 23; i >= 0; i--)
        gTextures[i].f2 = 0x7FE8;
    D_800B0A68 = D_800B0CF8;
    gWorkBuffer = b;
    if (gCourse == 10) {
    again:
        c = *gRandomBytes++ >> 5;
        if (c == D_800B0670)
            goto again;
        D_800B0670 = c;
        sprintf(gTextBuf, "frontend\\mem_0%i.raw", c + 1);
    } else {
        strcpy_(gTextBuf, D_800DD6E8);
        strcat(gTextBuf, D_800B0674);
    }
    LoadResourcePack(gTextBuf);
    b = gWorkBuffer;
    InitSpriteTable();
    if (gCourse != 10) {
        D_800B0EE8 = b;
        strcpy_(gTextBuf, D_800DD6E8);
        strcat(gTextBuf, D_800B067C);
        n = LoadFile(gTextBuf, D_800B0EE8);
        b += n;
        b += InitTrackData(track, n);
        if (gCourse != 10) {
            LoadTerFile(&b);
            gLevelFile = b;
            b += D_800B0A5C;
            SetLevelPointers();
            if (gCourse != 10 && (gCourseInfo[track].flags & 1)) {
                LoadAxeFile(&b);
                D_800B0C4C = b;
                b += D_800B0A5C;
                SetupModelFile();
            }
        }
    }
    gWorkBuffer = b;
    if (D_800B0A7C < (u32)b)
        D_800B0F58 = 2;
    D_800B0CF8 = 0;
    return ret;
}
