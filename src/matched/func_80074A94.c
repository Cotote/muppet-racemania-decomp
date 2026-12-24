#include "names.h"
/* verify-rodata: 0x8002317C */
/* MenuInput - front-end menu input handler for player p (D_800B0794/D_800B0798 = confirm/back pressed,
 * gMenuCursor[p<<1] = highlighted item).  Returns early if a fade is running (D_800B0CE0) or input is off.
 * D_800B0BD0 set: pause/in-race menu, switch on D_800B0E78 (13 pages, jtbl_8002317C); item memory in D_800E0C00.
 * gCourse == 0x1D: two-page screen on D_800B0F60 (jtbl_800231B4).  gCourse == 0x1E: gMode screens
 * 16 (options on D_800B0E8A, jtbl_800231D4/_800231F4/_8002320C, cheat-code entry into gCheatInput), 12 (cup/track
 * grid gCourseGrid), 13 (music/track test gCharacterGrid), 14 (racer select D_800C2FE8).  Otherwise gMode == 0:
 * main menu pages on D_800B0EA2 (jtbl_80023224 + three inner tables; value clamps 1..10 / 1..2 with tick sound),
 * then 18 / 10 / 17 (cup results / tie handling).  Common tail: if a new state (D_800B0AF4) or sub-state
 * (D_800B0F10) was chosen, start the fade (StartFade) and set D_800B0CE0; then GetMenuSize.
 * Matches byte-for-byte with: GCC 2.7.2 -O2 -G8, maspsx 2.56, GNU as -G0
 *   verify.py: EXACT MenuInput: all 15012 bytes identical at 0x80074A94, plus 300 bytes of rodata at 0x8002317C
 *   (python3 tools/verify.py src/matched/MenuInput.c MenuInput -G8 --asG 0 --rodata 0x8002317C)
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;

typedef struct { u16 flags; u16 pad[3]; } Cell;
typedef struct { u8 r, g, b; s8 unk3; short unk4; u16 flags; s8 unk8; s8 unk9; u8 padA[2]; } Ent12;
typedef struct { int unk0; int unk4; } Ent8;
typedef struct {
    u8 unk0[6];      /* 0x00 D_800C1DE8 */
    u8 unk6;         /* 0x06 D_800C1DEE */
    u8 unk7;         /* 0x07 D_800C1DEF */
    u8 pad8[0x10];
    u8 unk18[0x30];  /* 0x18 D_800C1E00 */
    u8 unk48[8];     /* 0x48 D_800C1E30 */
    u8 unk50[8];     /* 0x50 D_800C1E38 */
    u8 unk58[8];     /* 0x58 D_800C1E40 */
    u8 unk60;        /* 0x60 D_800C1E48 */
    u8 unk61;        /* 0x61 D_800C1E49 */
    u8 unk62;        /* 0x62 D_800C1E4A */
    u8 unk63;        /* 0x63 D_800C1E4B */
    u8 unk64;        /* 0x64 D_800C1E4C */
} Cup;
typedef struct { u8 pad[0x4B1]; u8 unk4B1; u8 pad4B2[0x4BE - 0x4B2]; u8 unk4BE; u8 pad4BF[0x504 - 0x4BF]; } Racer;

void InitScreenOffset(int, int);
void PlaySound(int, int, int, int);
void PlayMusicOnce(int);
void QueueVoiceJingle(int, int);
void InitPlayerSelect(void);
void GetMenuSize(void);
void StartFade(int, int);
short PickRandomCourse(void);
void BuildRivalList(int);
void SetRacerCharacter(Racer *, int);
void PickTournamentCourses(void);
void ResetCheatInput(void);
int MatchCheatCode(void); /* defined as returning short; the original caller evidently saw it as int (implicit decl) */
void ApplyCheat(int);
int memcmp(void *, void *, int);

extern s8 gCourseGrid[][4];
extern s8 gCharacterGrid[][5];
extern Ent12 D_800ACB34[];
extern short D_800B0740;
extern short D_800B0744;
extern short D_800B0746;
extern short D_800B0748;
extern s8 D_800B074A;
extern s8 D_800B074B;
extern u16 gMusicFlags;
extern s8 D_800B0794[4];
extern s8 D_800B0798[4];
extern s8 D_800B07CA;
extern s8 D_800B07CB;
extern s8 D_800B07CC;
extern s8 D_800B07CD;
extern s8 D_800B07CE;
extern short D_800B07DA;
extern u8 gStatusChanged;
extern short gSaveDataSize;
extern u16 gModeFlags;
extern short D_800B07E4;
extern short D_800B07E6;
extern short D_800B07E8;
extern s8 D_800B07EA;
extern s8 D_800B07ED;
extern s8 D_800B07EE[5];
extern s8 D_800B07F0[3];
extern s8 D_800B07F1;
extern s8 D_800B07F3;
extern s8 D_800B07FE;
extern s8 D_800B07FF;
extern s8 D_800B0802;
extern u8 D_800B0804;
extern short D_800B080C;
extern u8 D_800B080E;
extern s8 D_800B080F;
extern s8 D_800B0810;
extern s8 D_800B0811;
extern s8 D_800B0A1F;
extern s8 D_800B0A61;
extern short D_800B0A64;
extern u8 D_800B0A82;
extern u8 D_800B0AD8[8];
extern int gTicks;
extern int D_800B0AF0;
extern short D_800B0AF4;
extern u8 D_800B0B14;
extern u8 D_800B0B28[2];
extern s8 D_800B0B54;
extern s8 D_800B0B70;
extern short gEvent;
extern u8 *gRandomBytes;
extern short D_800B0BD0;
extern u8 D_800B0BD2;
extern u8 D_800B0C5A;
extern u8 D_800B0C5B;
extern u8 D_800B0C7C;
extern short D_800B0CE0;
extern u16 D_800B0CE8[2];
extern short D_800B0D34[2];
extern u8 D_800B0D44;
extern short gMode;
extern u8 D_800B0D48;
extern u8 D_800B0DD4;
extern u8 D_800B0DD5;
extern short gNumRacers;
extern u8 D_800B0E18;
extern u8 gMenuCursor[4];
extern u8 D_800B0E25[3];
extern u8 D_800B0E26;
extern u8 D_800B0E30;
extern u8 D_800B0E31;
extern u8 D_800B0E32;
extern u8 D_800B0E38;
extern short D_800B0E78;
extern short D_800B0E8A;
extern short D_800B0EA2;
extern short D_800B0F10;
extern short D_800B0F60;
extern u8 gFadeDone;
extern int gCourse;
extern Cup D_800C1DE8;
extern u8 D_800C2FE8[8];
extern Racer gRacers[];
extern u8 gCheatInput[10];
extern u8 gSavedTimes[];
extern Ent8 gRankOrder[];
extern u8 gBestTimes[];
extern Cell gCourseFlags[][4];
extern Cell D_800E0256[];
extern u16 D_800E025E;
extern u8 D_800E02B0[16];
extern s8 D_800E02B9;
extern int D_800E02BC;
extern u8 D_800E0388[4];
extern u8 D_800E038C[2];
extern s8 D_800E038E;
extern s8 D_800E038F[];
extern u8 gMusicSetting;
extern u8 D_800E0391;
extern u8 D_800E0392;
extern u8 D_800E0393;
extern u8 D_800E0394;
extern u8 D_800E0395;
extern s8 D_800E0396;
extern s8 D_800E0397;
extern s8 D_800E0398;
extern s8 D_800E0399[];
extern u8 D_800E0C00[16];
extern u8 D_800E1B20[8];
extern u8 D_800E37D8[16];

s8 D_800B0790;
short D_800B07FA;
short D_800B07FC;
u8 D_800B0F12;

#define SFX_TICK() PlaySound(0xE, 0x1800, 0x40, 0x40)
#define SFX_OK() PlaySound(0xF, 0x1800, 0x60, 0x60)
#define FLAGS(a, b) gCourseFlags[(s8)(a)][(s8)(b)].flags

int MenuInput(short p) {
    short old;
    short sel;
    short v;
    short prev;
    short c;
    int t;
    u8 f;
    int x;
    short d;
    short e;
    u16 *pad;
    u16 *fp;

    if (D_800B0CE0 != 0) return;
    if (gFadeDone == 0) return;

    D_800B0AF4 = -1;
    D_800B0F10 = -1;
    if (D_800B0BD0 != 0) {
        old = D_800B0E78;
        switch (D_800B0E78) {
        case 7:
            if (D_800B0794[p]) {
                switch ((s8)gMenuCursor[p << 1]) {
                case 0:
                    D_800E0C00[D_800B0E78] = gMenuCursor[p << 1];
                    return 1;
                case 1:
                    D_800B0E78 = 8;
                    break;
                case 2:
                    D_800E0C00[D_800B0E78] = gMenuCursor[p << 1];
                    D_800B07FA = (s8)D_800B0E32;
                    D_800B07FC = (s8)D_800B0E38;
                    gMenuCursor[p << 1] = D_800B07FC;
                    D_800B07CE = 1;
                    break;
                case 3:
                    D_800E0C00[old] = gMenuCursor[p << 1];
                    gMenuCursor[p << 1] = D_800B0E18;
                    D_800B07CD = 1;
                    D_800B0E30 = gMusicSetting;
                    D_800B0E31 = D_800E0391;
                    break;
                }
            }
            break;
        case 4:
            if (D_800B0794[p]) {
                switch ((s8)gMenuCursor[p << 1]) {
                case 0:
                    D_800E0C00[D_800B0E78] = gMenuCursor[p << 1];
                    return 1;
                case 1:
                    D_800B0E78 = 6;
                    break;
                case 2:
                    D_800E0C00[old] = gMenuCursor[p << 1];
                    gMenuCursor[p << 1] = D_800B0E18;
                    D_800B07CD = 1;
                    D_800B0E30 = gMusicSetting;
                    D_800B0E31 = D_800E0391;
                    break;
                case 3:
                    D_800B0E78 = 5;
                    break;
                }
            }
            break;
        case 6:
            if (D_800B0798[p]) D_800B0E78 = 4;
            break;
        case 9:
            if (D_800B0794[p]) {
                switch ((s8)gMenuCursor[p << 1]) {
                case 0:
                    D_800E0C00[D_800B0E78] = gMenuCursor[p << 1];
                    return 1;
                case 1:
                    D_800B0E78 = 10;
                    break;
                case 2:
                    D_800E0C00[old] = gMenuCursor[p << 1];
                    gMenuCursor[p << 1] = D_800B0E18;
                    D_800B07CD = 1;
                    D_800B0E30 = gMusicSetting;
                    D_800B0E31 = D_800E0391;
                    break;
                }
            }
            break;
        case 0:
            if (D_800B0794[p]) {
                switch ((s8)gMenuCursor[p << 1]) {
                case 0:
                    D_800E0C00[D_800B0E78] = gMenuCursor[p << 1];
                    return 1;
                case 1:
                    D_800B0E78 = 1;
                    break;
                case 2:
                    D_800B0E78 = 11;
                    break;
                case 3:
                    D_800E0C00[old] = gMenuCursor[p << 1];
                    gMenuCursor[p << 1] = D_800B0E18;
                    D_800B07CD = 1;
                    D_800B0E30 = gMusicSetting;
                    D_800B0E31 = D_800E0391;
                    break;
                }
            }
            break;
        case 12:
            if (D_800B0794[p]) {
                if ((s8)gMenuCursor[p << 1] == 0) {
                    D_800E0C00[D_800B0E78] = gMenuCursor[p << 1];
                    return 1;
                }
            }
            break;
        case 1:
            if (D_800B0794[p]) {
                switch ((s8)gMenuCursor[p << 1]) {
                case 0:
                    D_800B0F10 = 0;
                    break;
                case 1:
                    D_800B0E78 = 0;
                    break;
                }
            } else if (D_800B0798[p]) {
                D_800B0E78 = 0;
            }
            break;
        case 11:
            if (D_800B0794[p]) {
                switch ((s8)gMenuCursor[p << 1]) {
                case 0:
                    D_800B0F10 = gMode;
                    break;
                case 1:
                    D_800B0E78 = 0;
                    break;
                }
            } else if (D_800B0798[p]) {
                D_800B0E78 = 0;
            }
            break;
        case 5:
            if (D_800B0794[p]) {
                switch ((s8)gMenuCursor[p << 1]) {
                case 0:
                    D_800B07E4 = 0;
                    if ((s8)D_800B0E38 == 6 && !(D_800E0256[(s8)D_800B0E32].flags & 1)) {
                        D_800B0AF4 = 0x1E;
                    } else {
                        D_800B0F10 = 0;
                    }
                    break;
                case 1:
                    D_800B0E78 = 4;
                    break;
                }
            } else if (D_800B0798[p]) {
                D_800B0E78 = 4;
            }
            break;
        case 10:
            if (D_800B0794[p]) {
                switch ((s8)gMenuCursor[p << 1]) {
                case 0:
                    D_800B0F10 = 0;
                    break;
                case 1:
                    D_800B0E78 = 9;
                    break;
                }
            } else if (D_800B0798[p]) {
                D_800B0E78 = 9;
            }
            break;
        case 8:
            if (D_800B0794[p]) {
                switch ((s8)gMenuCursor[p << 1]) {
                case 0:
                    D_800B0F10 = 0;
                    break;
                case 1:
                    D_800B0E78 = 7;
                    break;
                }
            } else if (D_800B0798[p]) {
                D_800B0E78 = 7;
            }
            break;
        }
        if (!D_800B07CE && !D_800B07CD) {
            D_800E0C00[old] = gMenuCursor[p << 1];
            if (D_800B0E78 != old) {
                if (D_800B0E78 == 1 || D_800B0E78 == 11 || D_800B0E78 == 5 || D_800B0E78 == 8 || D_800B0E78 == 10) {
                    gMenuCursor[p << 1] = 1;
                } else {
                    gMenuCursor[p << 1] = D_800E0C00[D_800B0E78];
                }
            }
        }
    } else if (gCourse == 0x1D) {
        D_800B0AD8[D_800B0F60] = gMenuCursor[p << 1];
        old = D_800B0F60;
        switch (D_800B0F60) {
        case 0:
            if (D_800B0794[p]) {
                D_800B0F60 = 1;
                D_800B07DA = 60;
            }
            break;
        case 1:
            if (D_800B0794[p]) {
                v = (s8)gMenuCursor[p << 1];
                if (v < 3) {
                    prev = D_800E02B9 & 1;
                } else if (v < 6) {
                    prev = D_800E02B9 & 2;
                }
                switch (v) {
                case 0:
                    if (prev) D_800B0AF4 = 0;
                    break;
                case 1:
                    if (prev) D_800B0AF4 = 0x20;
                    break;
                case 2:
                    if (prev) D_800B0AF4 = 0x21;
                    break;
                case 3:
                    if (prev) D_800B0AF4 = 0x22;
                    break;
                case 4:
                    if (prev) D_800B0AF4 = 0x23;
                    break;
                case 5:
                    if (prev) D_800B0AF4 = 0x24;
                    break;
                case 6:
                    D_800B0AF4 = 0x1E;
                    break;
                }
            } else if (D_800B0798[p]) {
                D_800B0F60 = 0;
                D_800B07DA = 0;
            }
            break;
        }
        if (D_800B0F60 != old) {
            gMenuCursor[p << 1] = D_800B0AD8[D_800B0F60];
        }
    } else if (gCourse == 0x1E) {
        if (gMode == 16 && D_800B0AF0 >= 0x708) {
            D_800B0BD2 = 1;
            D_800B0AF4 = PickRandomCourse();
            D_800B0A82 = 1;
            D_800B0790 = 1;
        } else {
            switch (gMode) {
            case 16:
                old = D_800B0E8A;
                switch (D_800B0E8A) {
                case 0:
                    D_800B080F -= gTicks;
                    if (D_800B080F < 0) D_800B080F = 0;
                    t = (short)D_800B0CE8[0] & 0xF000;
                    if (t != 0) {
                        if (D_800B0810 == 0) {
                            switch (t) {
                            case 0x8000:
                                v = 0;
                                break;
                            case 0x1000:
                                v = 1;
                                break;
                            case 0x2000:
                                v = 2;
                                break;
                            case 0x4000:
                                v = 3;
                                break;
                            default:
                                v = -1;
                                break;
                            }
                            if (v != -1) {
                                for (sel = 9; sel > 0; sel--) {
                                    gCheatInput[sel] = gCheatInput[sel - 1];
                                }
                                gCheatInput[0] = v;
                                prev = MatchCheatCode();
                                if (prev != -1) {
                                    ResetCheatInput();
                                    D_800B0811 = prev;
                                    ApplyCheat(D_800B0811);
                                    D_800B080F = 60;
                                    PlaySound(0x24, 0x1388, 0x80, 0x80);
                                    if (memcmp(gBestTimes, gSavedTimes, gSaveDataSize)) {
                                        gStatusChanged = 1;
                                    }
                                }
                            }
                            D_800B0810 = 1;
                        }
                    } else {
                        D_800B0810 = 0;
                    }
                    if (D_800B0794[p]) {
                        if (D_800B0790 == 0) {
                            D_800B0E8A = 6;
                            D_800B0790 = 1;
                        } else {
                            D_800B0E8A = 1;
                        }
                        D_800B07DA = 60;
                    }
                    break;
                case 6:
                    if (D_800B0794[p]) {
                        switch ((s8)gMenuCursor[p << 1]) {
                        case 0:
                            D_800B0E8A = 1;
                            break;
                        case 1:
                            D_800B0AF4 = 10;
                            D_800B07EA = 30;
                            break;
                        }
                    }
                    break;
                case 1:
                    if ((s8)gMenuCursor[p << 1] == 3) {
                        prev = D_800B07ED;
                        D_800B07ED += D_800B0D34[p];
                        if (D_800B07ED <= 0) {
                            D_800B07ED = 1;
                        } else if (D_800B07ED >= 3) {
                            D_800B07ED = 2;
                        }
                        if (D_800B07ED != prev) SFX_TICK();
                    }
                    if (D_800B0794[p]) {
                        switch ((s8)gMenuCursor[p << 1]) {
                        case 0:
                            D_800B0F10 = 13;
                            D_800B074A = -1;
                            D_800B074B = 60;
                            D_800B0BD2 = 0;
                            break;
                        case 1:
                            D_800E1B20[D_800B0E8A] = gMenuCursor[p << 1];
                            gMenuCursor[p << 1] = D_800B07FC;
                            D_800B07CE = 1;
                            break;
                        case 2:
                            D_800B0F10 = 12;
                            D_800B0802 = 1;
                            break;
                        case 3:
                            D_800C1DE8.unk7 = D_800B07ED;
                            if (D_800C1DE8.unk7 == 1) {
                                D_800C1DE8.unk63 = 6;
                            } else {
                                D_800C1DE8.unk63 = 3;
                            }
                            D_800B0E8A = 2;
                            break;
                        case 4:
                            D_800B0E8A = 3;
                            break;
                        case 5:
                            D_800B0AF4 = 10;
                            D_800B07EA = 30;
                            break;
                        }
                    } else if (D_800B0798[p]) {
                        D_800B0E8A = 0;
                        D_800B07DA = 0;
                        ResetCheatInput();
                    }
                    break;
                case 2:
                    D_800B07E4 = 0;
                    D_800C1DE8.unk61 = 0;
                    sel = (s8)gMenuCursor[p << 1];
                    f = D_800E02B0[sel * 2];
                    c = f & 1;
                    if (c) {
                        if (sel != 2) {
                            v = D_800E0388[sel];
                            if ((f & 3) == 3) {
                                prev = v;
                                v = prev + D_800B0D34[p];
                                if (v <= 0) {
                                    v = 1;
                                } else if (v >= 11) {
                                    v = 10;
                                }
                                if (v != prev) SFX_TICK();
                            }
                            D_800E0388[sel] = v;
                        }
                    }
                    if (c && D_800B0794[p]) {
                        D_800C1DE8.unk60 = sel;
                        D_800B07E4 = 1;
                        PickTournamentCourses();
                        D_800B0AF4 = D_800C1DE8.unk0[0];
                        D_800B080E = D_800C1DE8.unk7;
                    } else if (D_800B0798[p]) {
                        D_800B0E8A = 1;
                    }
                    break;
                case 3:
                    D_800B07CC = 0;
                    if (D_800B0794[p]) {
                        switch ((s8)gMenuCursor[p << 1]) {
                        case 0:
                            D_800E1B20[old] = gMenuCursor[p << 1];
                            gMenuCursor[p << 1] = D_800B0E18;
                            D_800B07CD = 1;
                            D_800B0E30 = gMusicSetting;
                            D_800B0E31 = D_800E0391;
                            break;
                        case 1:
                            D_800E1B20[old] = gMenuCursor[p << 1];
                            gMenuCursor[0] = 0;
                            D_800B0E26 = 0;
                            D_800B07CC = 1;
                            D_800B0DD4 = D_800E0392;
                            D_800B0C5A = D_800E0394;
                            D_800B0DD5 = D_800E0393;
                            D_800B0C5B = D_800E0395;
                            break;
                        case 2:
                            D_800B0E8A = 4;
                            D_800B0D44 = D_800E0396;
                            D_800B0D48 = D_800E0397;
                            break;
                        case 3:
                            D_800B0AF4 = 10;
                            D_800B07EA = 30;
                            break;
                        case 4:
                            if (D_800E02B9) D_800B0AF4 = 0x1D;
                            break;
                        }
                    } else if (D_800B0798[p]) {
                        D_800B0E8A = 1;
                    }
                    break;
                case 4:
                    if (D_800B0798[p] || D_800B0AF0 >= 0x708) {
                        D_800B0E8A = 3;
                        InitScreenOffset(D_800E0396, D_800E0397);
                    } else if (D_800B0794[p]) {
                        D_800B0E8A = 3;
                        D_800E0396 = D_800B0D44;
                        D_800E0397 = D_800B0D48;
                    }
                    break;
                }
                if (!D_800B07CB && !D_800B07CC && !D_800B07CE && !D_800B07CD) {
                    D_800E1B20[old] = gMenuCursor[p << 1];
                    if (D_800B0E8A != old) {
                        gMenuCursor[p << 1] = D_800E1B20[D_800B0E8A];
                    }
                }
                break;
            case 12:
                if (D_800B0AF0 < 0x1C20) {
                    if ((s8)D_800B0E25[p << 1] < 0) {
                        D_800B0E25[p << 1] = 0;
                    } else if ((s8)D_800B0E25[p << 1] >= 4) {
                        D_800B0E25[p << 1] = 3;
                    }
                    v = (s8)gMenuCursor[p << 1];
                    sel = (s8)D_800B0E25[p << 1];
                    if (sel != D_800E0399[0]) SFX_TICK();
                    D_800E0398 = v;
                    D_800E0399[0] = sel;
                    c = gCourseGrid[v][sel];
                    if (c != -1 && ((short)D_800B0CE8[0] & 0x8000) && D_800B0802 == 0 && (gCourseFlags[v][sel].flags & 0x80) && D_800ACB34[c].unk9 != -1) {
                        SFX_OK();
                        D_800B0804 = D_800ACB34[c].unk9;
                        D_800B080C = 12;
                        D_800B0AF4 = gCourse;
                    } else if (D_800B0794[p]) {
                        if (c != -1 && (gCourseFlags[v][sel].flags & 1)) {
                            D_800B0B14 = v;
                            D_800B0C7C = sel;
                            D_800B0AF4 = c;
                        }
                    } else if (D_800B0798[p]) {
                        D_800B0F10 = 16;
                        ResetCheatInput();
                    }
                    if (D_800B0CE8[0] & 0x2000) {
                        prev = D_800ACB34[c].unk3;
                        if (D_800B0802 == 0 && prev != -1 && (gCourseFlags[v][sel].flags & 1) && (!(gMusicFlags & 1) || D_800B0740 != prev)) {
                            SFX_OK();
                            D_800B0740 = prev;
                            PlayMusicOnce(prev & 0x3FFF);
                            D_800B0748 = -1;
                            D_800B0746 = -1;
                            D_800B0744 = -1;
                            D_800B0AF0 = 0;
                        }
                        D_800B0802 = 1;
                    } else if (D_800B0CE8[0] & 0x8000) {
                        D_800B0802 = 1;
                    } else {
                        D_800B0802 = 0;
                    }
                } else {
                    goto c14_timeout;
                }
                if (D_800B0F10 == 16) {
                    D_800B0E8A = 0;
                    ResetCheatInput();
                }
                break;
            case 13:
                if (D_800B0AF0 < 0x708) {
                    if ((s8)D_800B0E25[p << 1] < 0) {
                        D_800B0E25[p << 1] = 0;
                    } else if ((s8)D_800B0E25[p << 1] >= 5) {
                        D_800B0E25[p << 1] = 4;
                    }
                    if ((s8)D_800B0E25[p << 1] != D_800E038F[0]) SFX_TICK();
                    v = (s8)gMenuCursor[p << 1];
                    D_800E038E = v;
                    sel = (s8)D_800B0E25[p << 1];
                    D_800E038F[0] = sel;
                    if (D_800B0794[p]) {
                        c = gCharacterGrid[v][sel];
                        if (c != -1 && ((t = D_800E02BC & (1 << c)) != 0)) {
                            D_800B0B28[p] = c;
                            BuildRivalList(c);
                            D_800B0B54 = 0;
                            D_800B0F10 = 14;
                            if (!(gMusicFlags & 1)) {
                                if (c == 13) {
                                    d = 1;
                                } else if (c == 14 || c == 23) {
                                    d = 0;
                                } else {
                                    d = -1;
                                }
                                if (d != -1) QueueVoiceJingle(c, d);
                            }
                        }
                    } else if (D_800B0798[p]) {
                        D_800B0F10 = 16;
                        ResetCheatInput();
                    }
                } else {
                    D_800B0F10 = 16;
                    ResetCheatInput();
                }
                if (D_800B0F10 != 16) {
                    v = (s8)gMenuCursor[p << 1];
                    sel = (s8)D_800B0E25[p << 1];
                    if (!(gMusicFlags & 1)) {
                        D_800B074B -= gTicks;
                        if (D_800B074B < 0) D_800B074B = 0;
                    }
                    c = gCharacterGrid[v][sel];
                    if (!(gMusicFlags & 1) && D_800B074B == 0 && D_800B0AF0 >= 61 && c != -1 && c != D_800B074A && ((t = D_800E02BC & (1 << c)) != 0)) {
                        if (c == 13) {
                            d = 0;
                        } else if (c == 14 || c == 23) {
                            d = 1;
                        } else {
                            d = *gRandomBytes++ >> 7;
                        }
                        QueueVoiceJingle(c, d);
                        D_800B074A = c;
                        D_800B074B = 60;
                    }
                } else {
                    D_800B0E8A = 0;
                    ResetCheatInput();
                }
                break;
            case 14:
                if (D_800B0AF0 >= 0x1C20) {
                c14_timeout:
                    D_800B0F10 = 16;
                    ResetCheatInput();
                } else {
                    fp = D_800B0CE8;
                    pad = &fp[p];
                    if (*pad & 9) {
                        if (D_800B0A1F == 0) {
                            prev = gRacers[0].unk4B1;
                            if (*pad & 8) {
                                D_800B0B54 = (D_800B0B54 + 1) % D_800B0B70;
                            }
                            if (*pad & 1) {
                                D_800B0B54 = (D_800B0B54 + (D_800B0B70 - 1)) % D_800B0B70;
                            }
                            if ((s8)D_800C2FE8[D_800B0B54] != prev) {
                                SetRacerCharacter(gRacers, (s8)D_800C2FE8[D_800B0B54]);
                                SFX_OK();
                            }
                            D_800B0A1F = 1;
                        }
                    } else {
                        D_800B0A1F = 0;
                    }
                    if (D_800B0798[p]) {
                        D_800B0F10 = 13;
                        D_800B074A = -1;
                        D_800B074B = 60;
                        D_800B0BD2 = 0;
                    }
                }
                if (D_800B0F10 == 16) {
                    D_800B0E8A = 0;
                    ResetCheatInput();
                }
                break;
            }
        }
    } else if (gMode == 0) {
        old = D_800B0EA2;
        if (D_800B0AF0 >= 0xE10) {
            if ((u16)gEvent < 2) {
                D_800B0BD2 = 1;
                D_800B0F10 = 1;
                if (gCourse == 0x1F) gModeFlags = 8;
                D_800B07CA = 0;
            } else if (gEvent == 3) {
                D_800B0AF4 = 0x1E;
            } else if (gEvent == 2) {
                D_800B0BD2 = 1;
                D_800B0F10 = 2;
                D_800B07CA = 0;
            }
        } else {
            switch (old) {
            case 0:
                D_800B07E8 = 0;
                sel = (s8)gMenuCursor[p << 1];
                if (sel < 2 && (u16)gEvent < 2) {
                    v = D_800E038C[sel];
                    if ((FLAGS(D_800B0E38, D_800B0E32) & 3) == 3) {
                        prev = v;
                        v = prev + D_800B0D34[p];
                        if (v <= 0) {
                            v = 1;
                        } else if (v >= 11) {
                            v = 10;
                        }
                        if (v != prev) SFX_TICK();
                    }
                    D_800E038C[sel] = v;
                }
                if (D_800B0794[p]) {
                    switch (sel) {
                    case 0:
                    case 1:
                        D_800B07CB = sel + 1;
                        D_800B07CA = sel;
                        D_800E37D8[old] = sel;
                        D_800B0BD2 = 0;
                        InitPlayerSelect();
                        break;
                    case 2:
                        switch (gEvent) {
                        case 0:
                        case 1:
                            D_800B0EA2 = 8;
                            break;
                        case 2:
                            D_800B0EA2 = 9;
                            break;
                        case 3:
                            D_800B0EA2 = 10;
                            break;
                        }
                        break;
                    case 3:
                        D_800B0EA2 = 6;
                        break;
                    case 4:
                        D_800B0AF4 = 0x1E;
                        break;
                    case 5:
                        D_800B0AF4 = 10;
                        D_800B07EA = gCourse;
                        break;
                    }
                }
                break;
            case 11:
                gModeFlags = 0;
                sel = (s8)gMenuCursor[p << 1];
                if (sel < 2) {
                    v = D_800E038C[sel];
                    prev = v;
                    v += D_800B0D34[p];
                    if (v <= 0) {
                        v = 1;
                    } else if (v >= 11) {
                        v = 10;
                    }
                    if (v != prev) SFX_TICK();
                    D_800E038C[sel] = v;
                } else if (sel < 5) {
                    prev = D_800B07EE[sel];
                    D_800B07EE[sel] += D_800B0D34[p];
                    if (D_800B07EE[sel] <= 0) {
                        D_800B07EE[sel] = 1;
                    } else if (D_800B07EE[sel] >= 3) {
                        D_800B07EE[sel] = 2;
                    }
                    if (D_800B07EE[sel] != prev) SFX_TICK();
                }
                if (D_800B0794[p]) {
                    switch (sel) {
                    case 0:
                    case 1:
                        D_800B07CB = sel + 1;
                        D_800B07CA = sel;
                        D_800E37D8[old] = sel;
                        D_800B0BD2 = 0;
                        InitPlayerSelect();
                        break;
                    case 2:
                    case 3:
                    case 4:
                    case 5:
                        switch (sel) {
                        case 2:
                            gModeFlags = 2;
                            break;
                        case 3:
                            gModeFlags = 1;
                            break;
                        case 4:
                            gModeFlags = 8;
                            break;
                        case 5:
                            gModeFlags = 0x40;
                            break;
                        }
                        D_800B07CB = !(gModeFlags & 0x40) ? D_800B07EE[sel] : 2;
                        D_800B07CA = D_800B07CB - 1;
                        D_800E37D8[old] = sel;
                        D_800B0BD2 = 0;
                        InitPlayerSelect();
                        break;
                    case 6:
                        D_800B0AF4 = 0x1D;
                        break;
                    case 7:
                        D_800B0AF4 = 10;
                        D_800B07EA = gCourse;
                        break;
                    }
                }
                break;
            case 12:
                gModeFlags = 0;
                sel = (s8)gMenuCursor[p << 1];
                if (sel < 2) {
                    v = D_800E038C[sel];
                    prev = v;
                    v += D_800B0D34[p];
                    if (v <= 0) {
                        v = 1;
                    } else if (v >= 11) {
                        v = 10;
                    }
                    if (v != prev) SFX_TICK();
                    D_800E038C[sel] = v;
                }
                if (D_800B0794[p]) {
                    switch (sel) {
                    case 0:
                    case 1:
                        D_800B07CB = sel + 1;
                        D_800B07CA = sel;
                        D_800E37D8[old] = sel;
                        D_800B0BD2 = 0;
                        InitPlayerSelect();
                        break;
                    case 2:
                        gModeFlags = 0x40;
                        D_800B07CB = 2;
                        D_800B07CA = D_800B07CB - 1;
                        D_800E37D8[old] = sel;
                        D_800B0BD2 = 0;
                        InitPlayerSelect();
                        break;
                    case 3:
                        D_800B0AF4 = 0x1D;
                        break;
                    case 4:
                        D_800B0AF4 = 10;
                        D_800B07EA = gCourse;
                        break;
                    }
                }
                break;
            case 8:
                gModeFlags = 0;
                sel = (s8)gMenuCursor[p << 1];
                x = sel;
                if (x == 0 && (FLAGS(D_800B0E38, D_800B0E32) & 8)) {
                    prev = 1;
                } else if (x == 1 && (FLAGS(D_800B0E38, D_800B0E32) & 0x10)) {
                    prev = 1;
                } else if (x == 2 && (FLAGS(D_800B0E38, D_800B0E32) & 4)) {
                    prev = 1;
                } else if (x != 3 || !(FLAGS(D_800B0E38, D_800B0E32) & 0x80)) {
                    prev = 0;
                } else {
                    prev = 1;
                }
                if (sel < 3 && prev) {
                    e = D_800B07F0[sel];
                    D_800B07F0[sel] += D_800B0D34[p];
                    if (D_800B07F0[sel] <= 0) {
                        D_800B07F0[sel] = 1;
                    } else if (D_800B07F0[sel] >= 3) {
                        D_800B07F0[sel] = 2;
                    }
                    if (D_800B07F0[sel] != e) SFX_TICK();
                }
                if (D_800B0794[p]) {
                    if (prev) {
                        switch (sel) {
                        case 0:
                        case 1:
                        case 2:
                            if (sel == 0) {
                                x = 2;
                                if (gCourse == 0x1F) x = 10;
                                gModeFlags = x;
                            } else if (sel == 1) {
                                gModeFlags = 1;
                            } else if (sel == 2) {
                                x = 8;
                                if (gCourse == 0x1F) x = 0x40;
                                gModeFlags = x;
                            }
                            D_800B07CB = !(gModeFlags & 0x40) ? D_800B07F0[sel] : 2;
                            D_800B07CA = D_800B07CB - 1;
                            D_800E37D8[old] = sel;
                            D_800B0BD2 = 0;
                            InitPlayerSelect();
                            break;
                        case 3:
                            if (FLAGS(D_800B0E38, D_800B0E32) & 0x80) {
                                if (D_800ACB34[gCourse].unk9 != -1) {
                                    D_800B0804 = D_800ACB34[gCourse].unk9;
                                    D_800B0AF4 = gCourse;
                                }
                            }
                            break;
                        }
                    }
                } else if (D_800B0798[p]) {
                    D_800B0EA2 = 0;
                }
                break;
            case 9:
                gModeFlags = 0;
                D_800B07E8 = 0;
                sel = (s8)gMenuCursor[p << 1];
                prev = 0;
                if (gCourse == 0x1B) {
                    x = sel;
                    if ((x == 0 && (FLAGS(D_800B0E38, D_800B0E32) & 8)) || (x == 1 && (FLAGS(D_800B0E38, D_800B0E32) & 0x10))) {
                        prev = 1;
                    }
                } else {
                    x = sel;
                    if ((x == 0 && (FLAGS(D_800B0E38, D_800B0E32) & 0x18) == 0x18) || (x == 1 && (FLAGS(D_800B0E38, D_800B0E32) & 0x100))) {
                        prev = 1;
                    }
                }
                x = sel;
                if ((x == 2 && (FLAGS(D_800B0E38, D_800B0E32) & 4)) || (x == 3 && (FLAGS(D_800B0E38, D_800B0E32) & 0x80))) {
                    prev = 1;
                }
                if (gCourse == 0x1B) {
                    if (sel < 2 && prev) {
                        e = D_800B07F0[sel];
                        D_800B07F0[sel] += D_800B0D34[p];
                        if (D_800B07F0[sel] <= 0) {
                            D_800B07F0[sel] = 1;
                        } else if (D_800B07F0[sel] >= 3) {
                            D_800B07F0[sel] = 2;
                        }
                        if (D_800B07F0[sel] != e) SFX_TICK();
                    }
                } else if (sel == 1 && prev) {
                    D_800B07F3 += D_800B0D34[p];
                    if (D_800B07F3 < 0) {
                        D_800B07F3 = 0;
                    } else if (D_800B07F3 > D_800B0A61 - 1) {
                        D_800B07F3 = D_800B0A61 - 1;
                    }
                }
                if (D_800B0794[p]) {
                    if (prev) {
                        switch (sel) {
                        case 0:
                            if (gCourse != 0x1B) {
                                D_800B07E8 = 1;
                                D_800B07CB = 1;
                                D_800B07CA = 0;
                                D_800E37D8[old] = sel;
                            } else {
                                gModeFlags = 0x80;
                                D_800B07CB = D_800B07F0[0];
                                D_800B07CA = D_800B07CB - 1;
                                D_800E37D8[old] = sel;
                            }
                            D_800B0BD2 = 0;
                            InitPlayerSelect();
                            break;
                        case 1:
                            if (gCourse != 0x1B) {
                                gModeFlags = 0x20;
                                D_800B0F10 = 2;
                                D_800B07CA = 0;
                            } else {
                                gModeFlags = 0x100;
                                D_800B0F10 = 2;
                                D_800B07CA = D_800B07F1 - 1;
                            }
                            break;
                        case 2:
                            gModeFlags = 0x40;
                            D_800B07CB = 2;
                            D_800B07CA = 1;
                            D_800E37D8[old] = sel;
                            D_800B0BD2 = 0;
                            InitPlayerSelect();
                            break;
                        case 3:
                            if (FLAGS(D_800B0E38, D_800B0E32) & 0x80) {
                                if (D_800ACB34[gCourse].unk9 != -1) {
                                    D_800B0804 = D_800ACB34[gCourse].unk9;
                                    D_800B0AF4 = gCourse;
                                }
                            }
                            break;
                        }
                    }
                } else if (D_800B0798[p]) {
                    D_800B0EA2 = 0;
                }
                break;
            case 10:
                gModeFlags = 0;
                sel = (s8)gMenuCursor[p << 1];
                x = sel;
                if (x == 0 && (FLAGS(D_800B0E38, D_800B0E32) & 8)) {
                    prev = 1;
                } else if (x == 1 && (FLAGS(D_800B0E38, D_800B0E32) & 0x10)) {
                    prev = 1;
                } else if (x == 2 && (FLAGS(D_800B0E38, D_800B0E32) & 4)) {
                    prev = 1;
                } else if (x != 3 || !(FLAGS(D_800B0E38, D_800B0E32) & 0x80)) {
                    prev = 0;
                } else {
                    prev = 1;
                }
                if (sel == 0) {
                    if (prev) {
                        e = D_800B07F0[sel];
                        D_800B07F0[sel] += D_800B0D34[p];
                        if (D_800B07F0[sel] <= 0) {
                            D_800B07F0[sel] = 1;
                        } else if (D_800B07F0[sel] >= 3) {
                            D_800B07F0[sel] = 2;
                        }
                        if (D_800B07F0[sel] != e) SFX_TICK();
                    }
                }
                if (D_800B0794[p]) {
                    if (prev) {
                        switch (sel) {
                        case 0:
                        case 1:
                            c = 2;
                            if (sel == 0) {
                                gModeFlags = 4;
                                c = D_800B07F0[sel];
                            } else {
                                gModeFlags = 1;
                            }
                            D_800B07CB = c;
                            D_800B07CA = c - 1;
                            D_800E37D8[old] = sel;
                            D_800B0BD2 = 0;
                            InitPlayerSelect();
                            break;
                        case 2:
                            gModeFlags = 0x40;
                            D_800B07CB = 2;
                            D_800B07CA = 1;
                            D_800E37D8[old] = sel;
                            D_800B0BD2 = 0;
                            InitPlayerSelect();
                            break;
                        case 3:
                            if (FLAGS(D_800B0E38, D_800B0E32) & 0x80) {
                                if (D_800ACB34[gCourse].unk9 != -1) {
                                    D_800B0804 = D_800ACB34[gCourse].unk9;
                                    D_800B0AF4 = gCourse;
                                }
                            }
                            break;
                        }
                    }
                } else if (D_800B0798[p]) {
                    D_800B0EA2 = 0;
                }
                break;
            case 6:
                D_800B07FE = -1;
                D_800B07E6 = 0;
                if ((s8)gMenuCursor[p << 1] == 3) {
                    prev = D_800B07ED;
                    D_800B07ED += D_800B0D34[p];
                    if (D_800B07ED <= 0) {
                        D_800B07ED = 1;
                    } else if (D_800B07ED >= 3) {
                        D_800B07ED = 2;
                    }
                    if (D_800B07ED != prev) SFX_TICK();
                }
                if (D_800B0794[p]) {
                    switch ((s8)gMenuCursor[p << 1]) {
                    case 0:
                        D_800B07E6 = 1;
                        D_800B07CB = 1;
                        InitPlayerSelect();
                        break;
                    case 1:
                        D_800E37D8[D_800B0EA2] = gMenuCursor[p << 1];
                        D_800B07FA = (s8)D_800B0E32;
                        D_800B07FC = (s8)D_800B0E38;
                        gMenuCursor[p << 1] = D_800B07FC;
                        D_800B07CE = 1;
                        break;
                    case 2:
                        D_800B0EA2 = 1;
                        break;
                    case 3:
                        D_800C1DE8.unk7 = D_800B07ED;
                        if (D_800C1DE8.unk7 == 1) {
                            D_800C1DE8.unk63 = 6;
                        } else {
                            D_800C1DE8.unk63 = 3;
                        }
                        D_800B0EA2 = 7;
                        break;
                    }
                } else if (D_800B0798[p]) {
                    D_800B0EA2 = 0;
                }
                break;
            case 1:
                if (D_800B0794[p]) {
                    D_800B0F12 = gMenuCursor[p << 1];
                    D_800B0EA2 = 2;
                } else if (D_800B0798[p]) {
                    D_800B0EA2 = 6;
                }
                break;
            case 2:
                if (D_800B0794[p]) {
                    v = (s8)D_800B0F12;
                    sel = (s8)gMenuCursor[p << 1];
                    c = gCourseGrid[v][sel];
                    if (c != -1 && (FLAGS(D_800B0F12, gMenuCursor[p << 1]) & 1)) {
                        D_800B0AF4 = c;
                        if (c == gCourse) D_800B0AF4 = -1;
                    }
                } else if (D_800B0798[p]) {
                    D_800B0EA2 = 1;
                }
                break;
            case 7:
                D_800B07E4 = 0;
                D_800C1DE8.unk61 = 0;
                sel = (s8)gMenuCursor[p << 1];
                f = D_800E02B0[sel * 2];
                c = f & 1;
                if (c) {
                    if (sel != 2) {
                        v = D_800E0388[sel];
                        if ((f & 3) == 3) {
                            prev = v;
                            v = prev + D_800B0D34[p];
                            if (v <= 0) {
                                v = 1;
                            } else if (v >= 11) {
                                v = 10;
                            }
                            if (v != prev) SFX_TICK();
                        }
                        D_800E0388[sel] = v;
                    }
                }
                if (c && D_800B0794[p]) {
                    switch (sel) {
                    case 0:
                    case 1:
                    case 2:
                    case 3:
                        D_800C1DE8.unk60 = sel;
                        D_800B07E4 = 1;
                        PickTournamentCourses();
                        D_800B07CB = D_800C1DE8.unk7;
                        InitPlayerSelect();
                        break;
                    }
                } else if (D_800B0798[p]) {
                    D_800B0EA2 = 6;
                }
                break;
            case 4:
                if (D_800B0794[p]) {
                    switch ((s8)gMenuCursor[p << 1]) {
                    case 0:
                        if (D_800C1DE8.unk6 == 6) {
                            if (D_800C1DE8.unk64 == 0) {
                                v = 0x1A;
                            } else {
                                v = 0x1B;
                            }
                        } else {
                            v = D_800C1DE8.unk0[D_800C1DE8.unk6];
                        }
                        if (gCourse == v) {
                            switch (gEvent) {
                            case 0:
                            case 1:
                                D_800B0F10 = 1;
                                break;
                            case 2:
                                if (D_800B07E8) {
                                    D_800B0F10 = 7;
                                } else {
                                    D_800B0F10 = 2;
                                }
                                break;
                            case 3:
                                D_800B0F10 = 3;
                                break;
                            }
                            D_800B07CA = D_800C1DE8.unk7 - 1;
                        } else {
                            D_800B0AF4 = v;
                        }
                        break;
                    case 1:
                        D_800B0EA2 = 3;
                        break;
                    case 2:
                        D_800B0EA2 = 5;
                        break;
                    }
                }
                break;
            case 3:
                if (D_800B0798[p]) D_800B0EA2 = 4;
                break;
            case 5:
                if (D_800B0794[p]) {
                    switch ((s8)gMenuCursor[p << 1]) {
                    case 0:
                        D_800B07E4 = 0;
                        if ((s8)D_800B0E38 == 6 && !(D_800E0256[(s8)D_800B0E32].flags & 1)) {
                            D_800B0AF4 = 0x1E;
                        } else {
                            D_800B0EA2 = 0;
                        }
                        break;
                    case 1:
                        D_800B0EA2 = 4;
                        break;
                    }
                } else if (D_800B0798[p]) {
                    D_800B0EA2 = 4;
                }
                break;
            }
        }
        if (!D_800B07CB && !D_800B07CE) {
            D_800E37D8[old] = gMenuCursor[p << 1];
            if (D_800B0EA2 != old) {
                if (D_800B0EA2 == 5) {
                    gMenuCursor[p << 1] = 1;
                } else {
                    gMenuCursor[p << 1] = D_800E37D8[D_800B0EA2];
                }
            }
        }
    } else if (gMode == 18) {
        if (D_800B0794[p] || D_800B0AF0 >= 0x1C20) {
            if (D_800C1DE8.unk61) {
                fp = &D_800E025E;
                if (D_800C1DE8.unk64 == 0) fp = &D_800E0256[0].flags;
                *fp |= 1;
                D_800B0F10 = 0;
            } else if (D_800C1DE8.unk64 == 0 ? D_800E0256[0].flags & 1 : D_800E025E & 1) {
                D_800B0F10 = 0;
            } else {
                D_800B0AF4 = 0x1E;
            }
            D_800B07E4 = 0;
            D_800C1DE8.unk61 = 0;
        }
    } else if (gMode == 10) {
        if (D_800B0A64 == 0 && (D_800B0794[p] || D_800B0AF0 >= 0xE10)) {
            if (D_800B07E4 != 0) {
                if (D_800C1DE8.unk6 == 6 && D_800C1DE8.unk61 != 0) {
                    for (v = 0; v < gNumRacers; v++) {
                        D_800C1DE8.unk48[v] = D_800C1DE8.unk58[gRankOrder[v].unk0];
                    }
                    D_800B0F10 = 18;
                } else {
                    D_800B0F10 = 17;
                }
            } else if ((gModeFlags & 0x10) && gRacers[0].unk4BE == 1) {
                D_800B0AF4 = 0x1E;
                D_800B07FF = 1;
            } else {
                D_800B0F10 = 0;
            }
        }
    } else if (gMode == 17) {
        switch (D_800B0A64) {
        case 1:
            if (D_800B0794[p] || D_800B0AF0 >= 0xE10) {
                D_800B0A64 = 2;
                D_800B0AF0 = 0;
            }
            break;
        case 2:
            if (D_800B0794[p] || D_800B0AF0 >= 0xE10) {
                D_800C1DE8.unk6++;
                if (D_800C1DE8.unk6 < 6) {
                    D_800B0AF4 = D_800C1DE8.unk0[D_800C1DE8.unk6];
                } else {
                    if (D_800C1DE8.unk64) {
                        D_800B0AF4 = 0x1B;
                    } else {
                        D_800B0AF4 = 0x1A;
                    }
                    c = 0;
                    v = D_800C1DE8.unk18[D_800C1DE8.unk48[0]];
                    D_800C1DE8.unk62 = 0;
                    for (sel = 0; sel < gNumRacers; sel++) {
                        if (D_800C1DE8.unk18[sel] == v) {
                            D_800C1DE8.unk50[sel] = 1;
                            D_800C1DE8.unk58[c] = sel;
                            c++;
                            if (sel < D_800C1DE8.unk7) D_800C1DE8.unk62++;
                        } else {
                            D_800C1DE8.unk50[sel] = 0;
                        }
                    }
                    if (c >= 2 && D_800C1DE8.unk62) {
                        D_800C1DE8.unk61 = c;
                    } else {
                        D_800C1DE8.unk61 = 0;
                    }
                }
            } else if (D_800B0798[p]) {
                D_800B0A64 = 1;
            }
            break;
        }
    }
    if (D_800B0AF4 != -1 || D_800B0F10 != -1) {
        StartFade(0, 8);
        D_800B0CE0 = 1;
    }
    GetMenuSize();
    return 0;
}
