#include "names.h"
/* InitSession - race/session setup: results tally (D_800B0F10 == 0x11), race-mode pick (gMode),
 * music slots, racer count and racer spawning with random characters/karts (rand()/683), then a large
 * state reset. The 0x64-byte leaf helper ResetTournaments (D_800E02B0/D_800E0388 init) follows it.
 * verify.py: EXACT InitSession: all 11008 bytes identical at 0x8008C4AC
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;

typedef struct {
    u8 pad000[0x384];
    int unk384;               /* 0x384 */
    u8 pad388[0x43C - 0x388];
    short unk43C;             /* 0x43C */
    short unk43E;             /* 0x43E */
    u8 pad440[0x478 - 0x440];
    short unk478;             /* 0x478 */
    u8 pad47A[0x492 - 0x47A];
    short unk492;             /* 0x492 */
    short unk494;             /* 0x494 */
    u8 pad496[0x4B2 - 0x496];
    u8 chr;                   /* 0x4B2 */
    u8 pad4B3[0x4FB - 0x4B3];
    s8 unk4FB;                /* 0x4FB */
    u8 pad4FC[0x504 - 0x4FC];
} Player;

typedef struct { u8 a, b, c, d, sum; } Score5;
typedef struct { int id; int pad; } Order8;
typedef struct { u8 pad0[3]; s8 b3; short s4; u16 flags; s8 b8; u8 pad9; s8 bA; u8 padB; } Track12;
typedef struct { u8 pad0[0xE]; u8 flags; u8 kart; u8 f10; u8 pad11[3]; } Chr20;
typedef struct { u8 pad0[3]; u8 flags; } Kart4;
typedef struct { u16 flags; u16 pad[3]; } Cell;
typedef struct { u8 flags; u8 best; } Rec2;
typedef struct { short f0; short pad[15]; } Slot32;
typedef struct { short a, b, c; s8 d; u8 pad[0x70 - 7]; } Snd70;

extern void HeapInit(void);
extern void InitMenuCrowd();
extern void WaitAndFlip(int);
extern void PlaySound(int, int, int, int);
extern void StopMusic(void);
extern int FindLastMusicSlot(void);
extern void QueueVoiceJingle(int, int);
extern void InitRacer(Player *, short, short, short, int);
extern void InitAmbientSounds(void);
extern void PlaceChicken(void);
extern void InitPlayerSelect(void);
extern void GetMenuSize(void);
extern void LoadSceneModels(void);
extern short PickRandomMusic(short);
extern void SetEventFromCourse(void);
extern void InitAiModes(Player *, int);
extern void InitBarrels(void);
extern int rand();
extern void DrawSync(int);

extern Chr20 gCharacterIcons[];
extern Kart4 gVehicleInfo[];
extern Track12 D_800ACB34[];
extern short gFadeLevel;
extern short D_800B0740;
extern short D_800B0744[];
extern short D_800B0746;
extern short D_800B0748;
extern s8 D_800B079C;
extern s8 D_800B079D;
extern s8 D_800B07CA;
extern s8 D_800B07CB;
extern short D_800B07D8;
extern short D_800B07DA;
extern u16 gModeFlags;
extern short D_800B07E4;
extern short D_800B07E6;
extern short D_800B07E8;
extern s8 D_800B07F3;
extern s8 D_800B07F4;
extern short D_800B07F8;
extern s8 D_800B07FE;
extern s8 D_800B0801;
extern s8 D_800B0802;
extern s8 D_800B0803;
extern s8 D_800B080E;
extern s8 D_800B0816;
extern s8 D_800B0A14[];
extern s8 D_800B0A58;
extern short D_800B0A64;
extern int gRaceTime;
extern int D_800B0AF0;
extern short D_800B0AF4;
extern u8 D_800B0B28[];
extern s8 D_800B0B98;
extern short gEvent;
extern u8 *gRandomBytes;
extern short D_800B0BD0;
extern u8 D_800B0BD2;
extern u8 D_800B0C18[];
extern int D_800B0C20;
extern int gCountdown;
extern short gNumExtraRacers;
extern s8 gSplitScreen;
extern s8 D_800B0CD8;
/* D_800B0C7D[x + 1] is D_800B0C7E[x]: indexing D_800B0C7E (defined here, gp) directly makes maspsx
 * insert a load-delay nop the original assembler did not emit, so indexed reads go through this alias. */
extern s8 D_800B0C7D[];
extern s8 D_800B0D2C[];
extern short gMode;
extern short gDrawFlags;
extern int gFrameCount;
extern int D_800B0D98;
extern short gNumLaps;
extern s8 D_800B0DCC;
extern s8 D_800B0DCE;
extern s8 D_800B0DCF;
extern int D_800B0DD0;
extern s8 D_800B0DF8[];
extern short gNumRacers;
extern u8 gMenuCursor;
extern u8 D_800B0E25;
extern s8 D_800B0E26;
extern s8 D_800B0E27;
extern short gNumCameras;
extern s8 D_800B0E32;
extern s8 D_800B0E38;
extern s8 D_800B0E48;
extern s8 D_800B0E49;
extern s8 D_800B0E4A;
extern s8 D_800B0E4B;
extern short D_800B0E8A;
extern u8 D_800B0E8C;
extern short D_800B0EA2;
extern void *D_800B0EB0;
extern void *D_800B0EB4;
extern s8 D_800B0EBC;
extern s8 D_800B0EBD;
extern short D_800B0F10;
extern int gCourse;
extern u8 D_800B4558[][32];
extern u8 D_800C1DEE;
extern u8 D_800C1DEF;
extern u8 D_800C1DF0[];
extern u8 D_800C1DF8[];
extern u8 D_800C1E00[];
extern Score5 D_800C1E08[];
extern u8 D_800C1E30[];
extern u8 D_800C1E38[];
extern u8 D_800C1E48;
extern u8 D_800C1E49;
extern u8 D_800C1E4A;
extern u8 D_800C1E4B;
extern u8 D_800C1E4C;
extern u8 D_800C3028[];
extern Player gRacers[];
extern Snd70 D_800C4FA4[];
extern u8 D_800C8B61[][0x30];
extern u8 D_800D1560[];
extern u8 D_800D7378[];
extern u8 D_800D7398[];
extern Order8 gRankOrder[];
extern u8 D_800DDC7E[][0x48];
extern Cell gCourseFlags[][4];
extern Rec2 D_800E02B0[];
extern int D_800E02BC;
extern u8 D_800E0388[];
extern u8 D_800E038B[];
extern u8 D_800E038E;
extern u8 D_800E038F;
extern u8 D_800E0398;
extern u8 D_800E0399;
extern u8 D_800E1B20[];
extern Slot32 D_800E1B84[];
extern u8 D_800E37D8[];

s8 D_800B0A10;
s8 D_800B0A82;
s8 D_800B0C7E[8];

static inline short PickKart(void) {
    int d = 683;
    short kk;

again:
    kk = rand() / d;
    if (!(gVehicleInfo[kk].flags & 1)) {
        goto again;
    }
    if (D_800D1560[kk] == 0xFF) {
        goto again;
    }
    return kk;
}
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

void InitSession(void) {
    short best, bestT, maxB, maxC;
    short i, k;
    short v;
    short a, b;
    u8 flag;
    short pos, n, ch;
    short mod;
    short slot;
    short c;
    int t, u, bit, w;
    int q;

    WaitAndFlip(1);
    DrawSync(0);
    HeapInit();
    D_800B0816 = -1;
    D_800B0E48 = 1;
    D_800B0E49 = 1;
    D_800B0E4A = 1;
    D_800B0E4B = 1;
    D_800B07CB = 0;
    D_800B0DCE = 0;
    D_800B079C = 1;
    D_800B0DCF = 0;
    D_800B079D = 1;
    GetMenuSize();
    LoadSceneModels();
    D_800B0801 = -1;
    best = 0;
    if (D_800B0F10 == 0x11) {
        maxC = 0;
        maxB = 0;
        pos = 0;
        bestT = -1;
        if (gEvent == 2) {
            for (i = 0; i < gNumRacers; i++) {
                if (gRacers[i].unk43C >= best) {
                    if (bestT == -1 || best < gRacers[i].unk43C || gRacers[i].unk43E < bestT) {
                        bestT = gRacers[i].unk43E;
                    }
                    best = gRacers[i].unk43C;
                }
                if (gRacers[i].unk4FB > maxB) {
                    maxB = gRacers[i].unk4FB;
                    pos = 1;
                } else if (maxB != 0 && gRacers[i].unk4FB == maxB) {
                    pos++;
                }
            }
            if (pos >= 2) {
                maxB = 0;
            }
        } else {
            for (i = 0; i < gNumRacers; i++) {
                if (gRacers[i].unk492 >= best) {
                    if (bestT == -1 || best < gRacers[i].unk492 || gRacers[i].unk494 < bestT) {
                        bestT = gRacers[i].unk494;
                    }
                    best = gRacers[i].unk492;
                }
            }
        }
        if (D_800C1E4C == 1) {
            for (i = 0; i < gNumRacers; i++) {
                if (gRacers[i].unk478 > maxC) {
                    maxC = gRacers[i].unk478;
                }
            }
        }
        for (i = 0; i < gNumRacers; i++) {
            pos = gRankOrder[i].id;
            k = 3 - i;
            if (k < 0) {
                k = 0;
            }
            D_800C1E08[pos].a = k;
            if (D_800C1E4C == 0) {
                D_800C1E08[pos].b = D_800B0DD0 != 0 && gRacers[pos].unk384 == D_800B0DD0;
                D_800C1E08[pos].c = (D_800B0E8C >> pos) & 1;
                D_800C1E08[pos].d = best > 0 && gRacers[pos].unk492 == best && gRacers[pos].unk494 == bestT;
            } else {
                D_800C1E08[pos].b = maxC > 0 && gRacers[pos].unk478 == maxC;
                D_800C1E08[pos].c = maxB > 0 && gRacers[pos].unk4FB == maxB;
                D_800C1E08[pos].d = best > 0 && gRacers[pos].unk43C == best && gRacers[pos].unk43E == bestT;
            }
            D_800C1E08[pos].sum = D_800C1E08[pos].a + D_800C1E08[pos].b + D_800C1E08[pos].c + D_800C1E08[pos].d;
            D_800C1E00[pos] += D_800C1E08[pos].sum;
            for (k = 0; k < gNumRacers; k++) {
                D_800C1E30[k] = k;
            }
            for (k = 0; k < gNumRacers - 1; k++) {
                for (ch = 0; ch < gNumRacers - 1; ch++) {
                    a = D_800C1E30[ch];
                    b = D_800C1E30[ch + 1];
                    if (D_800C1E00[(u8)a] < D_800C1E00[(u8)b]) {
                        D_800C1E30[ch] = b;
                        D_800C1E30[ch + 1] = a;
                    }
                }
            }
        }
        gDrawFlags = 0;
        D_800B0A64 = 1;
        D_800B0D98 = 0;
        D_800B0AF0 = 0;
        gFadeLevel = 0;
        D_800B07DA = 0x3C;
        D_800B07D8 = 0x3C;
        D_800B0F10 = -1;
        gNumCameras = 1;
        gSplitScreen = 0;
        D_800B0EB0 = D_800D7378;
        D_800B0EB4 = D_800D7378;
        return;
    }
    if (gMode == 0) {
        D_800B07CA = 0;
        gSplitScreen = 0;
        if (!(D_800B07E4 != 0 && D_800C1DEE == 6 && D_800C1E49 != 0)) {
            if ((D_800B0A82 != 0 && gEvent != 3) || !(gCourseFlags[D_800B0E38][D_800B0E32].flags & 1)) {
                switch (gEvent) {
                case 0:
                case 1:
                    gMode = 1;
                    break;
                case 2:
                    gMode = 2;
                    break;
                case 3:
                    gMode = 3;
                    break;
                }
                D_800B0BD2 = 1;
            }
        }
    }
    D_800B0A82 = 0;
    if (gMode == 0xB) {
        D_800B0803 = 0;
    }
    if (gCourse == 0x1A || gCourse == 0x1B) {
        if (gMode == 0x12) {
            goto race12;
        }
        if (D_800B07E4 != 0 && D_800C1DEE == 6 && D_800C1E49 == 0) {
            gMode = 0x12;
        }
    }
    flag = 0;
    if (gMode == 0x12) {
    race12:
        t = 0;
        i = D_800C1E30[0];
        if (D_800C1DEF == 1) {
            if (i == 0) {
                if (!(D_800E02B0[D_800C1E48].flags & 2)) {
                    D_800E02B0[D_800C1E48].flags |= 2;
                    t = 1;
                }
            }
            if (D_800C1DEF == 1 && i == 0 && D_800E02B0[D_800C1E48].best < D_800C1E00[0]) {
                if (D_800C1E00[0] >= (D_800C1E48 == 2 ? 20 : 30)) {
                    t = 1;
                }
                D_800E02B0[D_800C1E48].best = D_800C1E00[i];
            }
        }
        D_800B07E4 = 0;
        D_800B0BD2 = 0;
        D_800B07CA = 0;
        gSplitScreen = 0;
        flag = 1;
        if (t != 0) {
            PlaySound(0x24, 0x1388, 0x80, 0x80);
        }
    }
    SetEventFromCourse();
    InitAmbientSounds();
    if (gMode == 12 || gMode == 13) {
        StopMusic();
        D_800B0802 = 1;
    } else {
        if (gMode == 0x10 || (gMode == 0 && D_800B0740 != -1 && (D_800B0740 & 0x8000))) {
            D_800B0740 = -1;
            D_800B0748 = -1;
            D_800B0746 = -1;
            D_800B0744[0] = -1;
        }
        if (gMode == 0) {
            if (!(D_800ACB34[gCourse].bA & 0x80)) {
                pos = D_800ACB34[gCourse].s4;
                if (pos != -1) {
                    slot = FindLastMusicSlot();
                    if (slot < 3) {
                        D_800B0744[slot] = (pos + D_800ACB34[gCourse].bA) | 0xC000;
                        D_800ACB34[gCourse].bA = (D_800ACB34[gCourse].bA + 1) & 1;
                        D_800ACB34[gCourse].bA |= 0x80;
                    }
                }
            }
        }
        if (gMode == 7) {
            pos = gCharacterIcons[D_800B0C7E[0]].f10;
            if (pos != 0xFF) {
                slot = FindLastMusicSlot();
                if (slot < 3) {
                    D_800B0744[slot] = pos | 0x8000;
                }
            }
        }
        if (gMode == 0x12 && D_800C1E30[0] < gNumCameras) {
            QueueVoiceJingle(gRacers[D_800C1E30[0]].chr, 3);
        }
        i = FindLastMusicSlot();
        if (i < 3) {
            t = gMode;
            if (t == 0x14) {
                pos = 0x1B;
                if (i == 0) {
                    D_800B0740 = -1;
                }
            } else {
                if (gCourse == 0x1D || t == 0xE) {
                    pos = PickRandomMusic(t);
                } else {
                    pos = D_800ACB34[gCourse].b3;
                }
                if (i == 0 && D_800B0740 == 0x1B) {
                    D_800B0740 = -1;
                }
            }
            if (pos != -1) {
                if (i > 0 || D_800B0740 == -1 || (D_800B0740 & 0x8000)) {
                    D_800B0744[i] = pos;
                }
            }
        }
    }
    gMenuCursor = 0;
    D_800B0E25 = 0;
    D_800B0E26 = 0;
    D_800B0E27 = 0;
    gSplitScreen = 0;
    if (D_800B07E4 != 0 && D_800C1E49 != 0 && gMode != 0) {
        if (D_800C1E4A == 2) {
            D_800B07CA = 1;
        } else {
            D_800B07CA = 0;
        }
    }
    if (D_800B07E6 != 0) {
        D_800B07CA = 0;
        gSplitScreen = 0;
    }
    if (gMode == 0) {
        if (D_800B080E != 0) {
            D_800B07CB = D_800B080E;
            InitPlayerSelect();
            D_800B080E = 0;
            D_800B0EA2 = 4;
        } else {
            if (D_800B07E4 != 0) {
                D_800B0EA2 = 4;
            } else if (D_800B0E38 < 7) {
                D_800B0EA2 = 0;
            } else if (gEvent == 2) {
                D_800B0EA2 = 0xC;
            } else {
                D_800B0EA2 = 0xB;
            }
            gMenuCursor = D_800E37D8[D_800B0EA2];
        }
        D_800B0BD2 = 0;
        D_800B07E8 = 0;
        D_800B07E6 = 0;
        D_800B07FE = -1;
        gModeFlags = 0;
        D_800B07CA = 0;
        gSplitScreen = 0;
    } else if (D_800B07CA != 0 && gCourse != 0x1E) {
        gSplitScreen = 1;
        D_800B0EB0 = D_800D7398;
        D_800B0EB4 = D_800D7398 - 0x10;
    }
    gNumCameras = gSplitScreen + 1;
    if (gSplitScreen == 0) {
        D_800B0EB0 = D_800D7378;
        D_800B0EB4 = D_800D7378;
    }
    if (gCourse == 0x1E && gMode == 0x10) {
        gMenuCursor = D_800E1B20[D_800B0E8A];
    }
    if (D_800B0E32 < 0 || D_800B0E38 < 0) {
        D_800B07E6 = 0;
    }
    if (D_800B07FE != -1) {
        D_800B07E6 = 0;
    }
    gDrawFlags = 0;
    gFadeLevel = 0;
    gNumExtraRacers = 0;
    gNumRacers = 0;
    if (gMode != 0xA && gMode != 0) {
        gNumExtraRacers = 0;
        gNumRacers = 0;
        if (gCourse == 0x1E) {
            if (gMode == 0x10) {
                gNumRacers = 3;
            } else if (gMode == 0xE) {
                gNumRacers = 3;
            }
        } else if (gCourse == 0x1D) {
            gNumRacers = 0;
        } else if (gModeFlags & 0x10) {
            gNumRacers = 2;
        } else if (D_800B07E6 != 0) {
            gNumRacers = 1;
        } else if (gEvent == 2 || (gModeFlags & 1)) {
            if (gSplitScreen != 0) {
                if (D_800B07E4 != 0) {
                    gNumRacers = 3;
                } else {
                    gNumRacers = 2;
                }
            } else if (gEvent == 2 && D_800B07E8 != 0) {
                gNumRacers = 1;
                if (D_800ACB34[gCourse].flags & 0x80) {
                    gNumExtraRacers = 1;
                }
                if (D_800ACB34[gCourse].flags & 0x100) {
                    gNumExtraRacers++;
                }
                if (D_800ACB34[gCourse].flags & 0x200) {
                    gNumExtraRacers++;
                }
            } else if (D_800B0E38 >= 7) {
                gNumRacers = 5;
            } else {
                gNumRacers = 6;
            }
        } else if (gSplitScreen != 0) {
            if (D_800B07E4 != 0) {
                gNumRacers = 3;
            } else {
                gNumRacers = 2;
            }
        } else if (gEvent == 3) {
            gNumRacers = 1;
        } else if (D_800B0E38 >= 7) {
            gNumRacers = 5;
        } else {
            gNumRacers = 6;
        }
        if (flag) {
            gNumLaps = 1;
            gNumRacers = D_800C1E4B;
        } else if (D_800B07E4 != 0) {
            if (D_800B0BD2 != 0) {
                gNumLaps = 10;
            } else {
                gNumLaps = D_800E0388[D_800C1E48];
                if (D_800C1E49 != 0) {
                    gNumRacers = D_800C1E49;
                }
            }
        } else if (D_800B0BD2 != 0) {
            gNumLaps = 10;
        } else if (gModeFlags & 0x10) {
            gNumLaps = 3;
        } else {
            gNumLaps = D_800E038B[gNumCameras];
        }
        if (gEvent == 2 || (gModeFlags & 1)) {
            D_800B0CD8 = gNumRacers + gNumExtraRacers;
        } else {
            D_800B0CD8 = 1;
        }
        for (i = 0; i < 6; i++) {
            D_800B0DF8[i] = -1;
        }
        u = 120;
        if (gMode == 1) {
            u = 300;
        }
        D_800B07F8 = u;
        if (D_800B07E6 != 0 || gCourse == 0x1E) {
            gCountdown = 0;
        } else {
            if (D_800B0BD2 == 0) {
                gCountdown = u + 180;
            } else {
                gCountdown = 60;
            }
        }
        gRaceTime = 0;
        D_800B0C20 = -1;
    }
    for (i = 0; i < 4; i++) {
        D_800DDC7E[i][0] = 0;
    }
    D_800B07F4 = -1;
    D_800C4FA4[1].b = -1;
    D_800C4FA4[0].a = -1;
    D_800C4FA4[0].d = 0;
    D_800C4FA4[0].c = 0;
    D_800C4FA4[0].b = -1;
    D_800C4FA4[1].a = -1;
    D_800C4FA4[1].d = 0;
    D_800C4FA4[1].c = 0;
    D_800C4FA4[1].b = -1;
    D_800B0AF4 = -1;
    D_800B0F10 = -1;
    gFrameCount = 0;
    D_800B0D98 = 0;
    D_800B0AF0 = 0;
    D_800B0DD0 = 0;
    if (gCourse == 0x1E) {
        n = gNumRacers;
        if (n != 0) {
            i = 0;
            if (gMode == 0xE) {
                i = D_800B0B28[0];
                pos = gCharacterIcons[i].kart;
                if (pos == 0xFF || D_800D1560[pos] == 0xFF) {
                    pos = PickKart();
                }
                InitRacer(&gRacers[0], i, pos, 5, 0);
            } else {
                pos = *gRandomBytes++ % n;
                for (; i < gNumRacers; i++) {
                    ch = PickChar(i);
                    c = gCharacterIcons[ch].kart;
                    if (c == 0xFF || D_800D1560[c] == 0xFF) {
                        c = PickKart();
                    }
                    InitRacer(&gRacers[i], ch, c, pos, 1);
                    pos = (pos + 1) % gNumRacers;
                }
            }
        }
    } else if (gMode != 0xA) {
        if (gMode == 0) {
            goto skip;
        }
        if (gNumRacers != 0) {
            if (gMode == 2 || gMode == 7 || (gMode == 0x14 && gEvent != 3)) {
                mod = 6;
            } else {
                mod = gNumRacers;
            }
            pos = *gRandomBytes++ % mod;
            if (flag) {
                for (i = 0; i < gNumRacers; i++) {
                    pos = D_800C1E30[i];
                    InitRacer(&gRacers[i], D_800C1DF8[pos], D_800C1DF0[pos], i, 1);
                }
            } else if (D_800B07E4 != 0 && D_800B0BD2 == 0) {
                if (D_800C1E49 != 0) {
                    k = 0;
                    for (i = 0; i < 6; i++) {
                        if (D_800C1E38[i] != 0) {
                            InitRacer(&gRacers[k], D_800C1DF8[i], D_800C1DF0[i], pos, i >= D_800C1DEF);
                            k++;
                            pos = (pos + 1) % gNumRacers;
                        }
                    }
                } else {
                    for (i = 0; i < gNumRacers; i++) {
                        InitRacer(&gRacers[i], D_800C1DF8[i], D_800C1DF0[i], pos, i >= gNumCameras);
                        pos = (pos + 1) % gNumRacers;
                    }
                }
            } else {
                k = 0;
                if (D_800B0BD2 == 0) {
                    if ((gModeFlags & 0x20) && D_800B0C7D[D_800B07F3 + 1] != -1 && D_800B0D2C[D_800B07F3] != -1) {
                        InitRacer(&gRacers[0], D_800B0C7D[D_800B07F3 + 1], D_800B0D2C[D_800B07F3], pos, 0);
                        k = 1;
                        pos = (pos + 1) % mod;
                    } else {
                        for (i = 0; i < gNumCameras; i++) {
                            ch = (gModeFlags & 0x100) ? 0x18 : D_800B0B28[i];
                            v = 8;
                            if (!(gModeFlags & 0x80)) {
                                if (gModeFlags & 0x100) {
                                    v = D_800B0A14[D_800B0A10];
                                    D_800B0A10 = (D_800B0A10 + 1) % 3;
                                } else {
                                    v = D_800B0C18[i];
                                }
                            }
                            InitRacer(&gRacers[i], ch, v, pos, 0);
                            pos = (pos + 1) % mod;
                            k++;
                        }
                    }
                }
                for (i = k; i < gNumRacers; i++) {
                    if (gModeFlags & 0x10) {
                        ch = D_800B07FE;
                    } else {
                        ch = 0x18;
                        if (!(gModeFlags & 0x100)) {
                            ch = PickChar(i);
                        }
                    }
                    v = 8;
                    if (!(gModeFlags & 0x80)) {
                        if (gModeFlags & 0x100) {
                            v = D_800B0A14[D_800B0A10];
                            D_800B0A10 = (D_800B0A10 + 1) % 3;
                        } else {
                            v = gCharacterIcons[ch].kart;
                        }
                    }
                    if (v == 0xFF || D_800D1560[v] == 0xFF) {
                        v = PickKart();
                    }
                    InitRacer(&gRacers[i], ch, v, pos, 1);
                    pos = (pos + 1) % mod;
                }
            }
            for (i = 0; i < gNumExtraRacers; i++) {
                InitRacer(&gRacers[gNumRacers + i], D_800B0C7D[i + 1], D_800B0D2C[i], pos, 1);
                pos = (pos + 1) % mod;
            }
            if (D_800B07E6 != 0 && D_800B0E38 < 6) {
                if (!(gCourseFlags[D_800B0E38][D_800B0E32].flags & 0x20)) {
                    InitRacer(&gRacers[gNumRacers], 0x18, D_800B0A14[D_800B0A10], 0, 0x41);
                    gNumRacers++;
                    D_800B0A10 = (D_800B0A10 + 1) % 3;
                }
                i = D_800ACB34[gCourse].b8;
                if (i != -1) {
                    bit = 1 << i;
                    if (!(D_800E02BC & bit)) {
                        pos = gCharacterIcons[i].kart;
                        if (pos == 0xFF || D_800D1560[pos] == 0xFF) {
                            pos = PickKart();
                        }
                        InitRacer(&gRacers[gNumRacers], i, pos, 0, 0x21);
                        gNumRacers++;
                    }
                }
            }
            InitAiModes(gRacers, gNumRacers + gNumExtraRacers);
        }
    }
    if (gMode != 0 && gNumRacers > 0) {
        gDrawFlags |= 1;
    }
skip:
    D_800B0BD0 = 0;
    InitBarrels();
    ch = D_800B0A58;
    for (i = 0; i < D_800B0EBC + D_800B0B98 + ch; i++) {
        if (D_800B07E6 != 0) {
            D_800E1B84[i + 0x30].f0 = 1;
        } else {
            D_800E1B84[i + 0x30].f0 = 2;
        }
        q = i;
        if (D_800E1B84[q + 0x30].f0 == 1) {
            if (q < D_800B0EBC) {
                if (gCourseFlags[D_800B0E38][D_800B0E32].flags & 4) {
                    D_800E1B84[q + 0x30].f0 = 2;
                }
            } else if (q < D_800B0EBC + D_800B0B98) {
                if (gCourseFlags[D_800B0E38][D_800B0E32].flags & 0x20) {
                    D_800E1B84[q + 0x30].f0 = 2;
                }
            }
            if (i == D_800B0EBC + D_800B0B98 && (gCourseFlags[D_800B0E38][D_800B0E32].flags & 0x80)) {
                D_800E1B84[D_800B0EBC + D_800B0B98 + 0x30].f0 = 2;
            }
        }
    }
    if (gMode == 0x12) {
        for (i = 0; i < 0xC0; i++) {
            D_800E1B84[i].f0 = 2;
            D_800C8B61[i + 6][0] = 0;
        }
    }
    switch (gMode) {
    case 12:
        gMenuCursor = D_800E0398;
        D_800B0E25 = D_800E0399;
        break;
    case 13:
        gMenuCursor = D_800E038E;
        D_800B0E25 = D_800E038F;
        InitMenuCrowd();
        break;
    case 14:
        D_800B0E25 = 0;
        D_800B0E27 = 0;
        break;
    case 7:
        w = -1;
        if (gNumExtraRacers != 0) {
            w = *gRandomBytes++ % gNumExtraRacers;
        }
        D_800B0DCC = w;
        break;
    }
    D_800B07D8 = D_800B07DA = (gMode == 0 || gMode == 0x11) ? 0x3C : 0;
    for (i = 0; i < 0x20; i++) {
        D_800B4558[i][0] = 0;
    }
    if (gMode == 0x14) {
        PlaceChicken();
        {
            s8 n = 10;

            if (gEvent == 3) {
                n = 5;
            }
            D_800B0EBD = n;
        }
    }
    if (gCourse == 0x1E) {
        gModeFlags = 8;
    }
}

void ResetTournaments(void) {
    short i;

    for (i = 0; i < 4; i++) {
        D_800E02B0[i].flags = i < 3;
        D_800E02B0[i].best = 15;
        D_800E0388[i] = 3;
    }
}
