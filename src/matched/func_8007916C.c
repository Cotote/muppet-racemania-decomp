#include "names.h"
/* UpdateRace - per-frame race update (main game-loop step while racing).
 * Marks racers that crossed the finish (rounds their time to a multiple of 3, records best times /
 * unlock flags in gBestTimes[track][mode]), decides when the race is over (gMode = 10) or the
 * game should leave the race (StartFade), polls pause/quit for both players, then runs every
 * racer's control/physics (UpdateRacer with their pad word D_800B0CE8[]), the camera, HUD,
 * sound and effects subsystems, and finally sets the fade value D_800B0A74.
 * Matches byte-for-byte with: GCC 2.7.2 -O2 -G8, maspsx 2.56, GNU as -G0
 * (tools/verify.py --asG 0): EXACT UpdateRace: all 4660 bytes identical at 0x8007916C
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;

typedef struct {
    int unk0;                 /* 0x000 */
    int unk4;
    int unk8;                 /* 0x008 */
    u8 pad00C[0x176 - 0x00C];
    short unk176;             /* 0x176 */
    u8 pad178[0x358 - 0x178];
    int unk358;               /* 0x358 */
    u8 pad35C[0x398 - 0x35C];
    int unk398;               /* 0x398 */
    u8 pad39C[0x442 - 0x39C];
    short unk442;             /* 0x442 */
    u8 pad444[0x496 - 0x444];
    u16 unk496;               /* 0x496 */
    u8 pad498[0x4B1 - 0x498];
    u8 unk4B1;
    u8 unk4B2;
    u8 pad4B3[0x4BE - 0x4B3];
    u8 unk4BE;
    u8 pad4BF[0x4C5 - 0x4BF];
    u8 unk4C5;
    u8 pad4C6;
    u8 unk4C7;
    u8 unk4C8;
    u8 pad4C9;
    u8 unk4CA;
    u8 pad4CB[0x4D6 - 0x4CB];
    s8 unk4D6;
    s8 unk4D7;
    u8 pad4D8[0x4DB - 0x4D8];
    s8 unk4DB;
    u8 pad4DC;
    s8 unk4DD;
    u8 pad4DE;
    s8 unk4DF;
    u8 pad4E0[0x4F9 - 0x4E0];
    s8 unk4F9;
    u8 pad4FA[0x504 - 0x4FA];
} Player;

typedef struct {
    int time;
    u8 unk4;
    u8 unk5;
    u16 flags;
} Record;

typedef struct {
    u8 unk0;
    u8 pad1[0x4A - 1];
    u8 unk4A;
    u8 pad4B[0x5A - 0x4B];
    u8 unk5A;
    u8 unk5B;
} Ctrl;

typedef struct { u8 pad[0x70]; } Cam;

extern short gFadeR;
extern short D_800B063C[];
extern s8 D_800B07CB;
extern s8 D_800B07CC;
extern s8 D_800B07CD;
extern s8 D_800B07CE;
extern int D_800B07D0;
extern short D_800B07D8;
extern short D_800B07DA;
extern short gModeFlags;
extern short D_800B07E4;
extern short D_800B07E6;
extern s8 D_800B07FE;
extern s8 D_800B07FF;
extern s8 D_800B0800;
extern s8 D_800B0801;
extern s8 D_800B0803;
extern u8 D_800B0816;
extern short D_800B0A64;
extern short D_800B0A74;
extern int gRaceTime;
extern int D_800B0AF0;
extern short D_800B0AF4;
extern short gEvent;
extern u16 gPadPrev[];
extern u8 *gRandomBytes;
extern short D_800B0BD0;
extern u8 D_800B0BD2;
extern short D_800B0C10;
extern int gCountdown;
extern short gNumExtraRacers;
extern s8 gSplitScreen;
extern s8 D_800B0CBC[];
extern s8 D_800B0CBD;
extern u8 D_800B0CD8;
extern short D_800B0CE0;
extern u16 D_800B0CE8[];
extern short gMode;
extern u16 gDrawFlags;
extern u16 gPadHeld[];
extern short gNumRacers;
extern u8 gMenuCursor[][2];
extern short gNumCameras;
extern s8 D_800B0E32;
extern s8 D_800B0E38;
extern s8 D_800B0E48;
extern s8 D_800B0E49;
extern s8 D_800B0E4A;
extern s8 D_800B0E4B;
extern short D_800B0E78;
extern short D_800B0F10;
extern s8 D_800B0F19;
extern u8 gFadeDone;
extern int gCourse;
extern Ctrl D_800C1DEF;
extern u8 D_800C3058[];
extern Player gRacers[];
extern Cam gCameras[];
extern Record gBestTimes[][4];
extern int D_800E02BC[];

extern void UpdateRacerPoses(Player *, int);
extern void ClearRacerDecals(void);
extern void UpdateStreaks(void);
extern void SpawnFlash(int, int, int, int, int);
extern void UpdateSkidMarks(Player *);
extern void UpdateFlashes(void);
extern void AnimateGateGrid(void);
extern void UpdateWobble(void);
extern void CollideAllRacers(void);
extern void PickAiTargets(void);
extern void SnapRacersToCameras(void);
extern void StopAllVoices(void);
extern void PlaySound(int, int, int, int);
extern void PauseMusic(int);
extern void QueueVoiceJingle(int, int);
extern void QueueRaceJingle(void);
extern void UpdateAmbientSounds(void);
extern void UpdateBlinkLights(void);
extern void UpdateRacer(Player *, int, int);
extern void UpdateProjectiles(void);
extern void PlaceMenuRacers(void);
extern void UpdateRacerStates(void);
extern void UpdateChicken(void);
extern void UpdateCamera(Cam *, Player *);
extern void GetMenuSize(void);
extern void VehicleSelectInput(int, int);
extern void MenuColumnInput(void);
extern void CheckPlayersReady(void);
extern void OptionsInput(void);
extern void VolumeInput(int);
extern void MenuInput(int);
extern void DrawFrame(void);
extern void PlayVoiceLines(int);
extern void AnimateTextures(void);
extern void UpdatePickups(void);
extern void StartFade(int, int);
extern void UpdateRumble(void);
extern void SpawnRacerParticles(void);
extern void AdjustLevel(int);
extern void SimulateBattle(void);
extern void UpdateRacePositions(void);
extern void UpdateWeather(void);
extern void UpdateAiAim(Player *);
extern void UpdateRacerParts(Player *, int);
extern void UpdateParticles(void);
extern void CheckUnlocks(void);
extern void FindRacerPath(Player *);
extern int AiFollowPath(Player *, int);
extern short GetAiPad(Player *);
extern void UpdateBarrels(void);

void UpdateRace(void) {
    struct { int a, b; } unused;   /* never touched, but the original reserves 8 bytes of frame */
    Player *p;
    Player *q;
    short i;
    short j;
    s8 count;
    s8 flag;
    s8 a;
    s8 b;
    int t;
    u16 v;
    u16 w;

    count = 0;
    if (gCourse != 29 && gCourse != 30) {
        for (i = 0; i < gNumCameras; i++) {
            p = &gRacers[i];
            if (p->unk4C7 == 0) {
                if (D_800B07E6 != 0) {
                    if (i == 0 && D_800B0803 != 0) {
                        p->unk4C7 = 1;
                        p->unk4F9 = 0x80;
                        p->unk496 |= 1;
                    }
                } else if ((gMode == 2 || gMode == 7) && D_800B0CD8 == 1) {
                    p->unk4C7 = 1;
                    p->unk4BE = p->unk4CA = D_800B0CD8;
                    if (p->unk4D7 < gNumCameras) {
                        QueueVoiceJingle(p->unk4B2, 3);
                    } else {
                        p->unk4DD |= ((s8)*gRandomBytes++ < 0) ? 4 : 2;
                    }
                    if ((gModeFlags & 0x10) && p->unk4BE == 1 && p->unk4D7 == 0) {
                        D_800E02BC[0] |= 1 << D_800B07FE;
                    }
                    t = p->unk358 % 3;
                    p->unk358 = p->unk358 / 3 * 3;
                    if (t >= 2) {
                        p->unk358 += 3;
                    }
                    if (gEvent == 2 && gMode == gEvent && gModeFlags == 0 && gSplitScreen == 0 && !(p->unk496 & 1)) {
                        if (p->unk358 < gBestTimes[D_800B0E38][D_800B0E32].time) {
                            D_800B0816 = p->unk4D7;
                            gBestTimes[D_800B0E38][D_800B0E32].time = p->unk358;
                            gBestTimes[D_800B0E38][D_800B0E32].unk5 = p->unk4B1;
                            gBestTimes[D_800B0E38][D_800B0E32].unk4 = p->unk4B2;
                        }
                        if (!(gBestTimes[D_800B0E38][D_800B0E32].flags & 2)) {
                            gBestTimes[D_800B0E38][D_800B0E32].flags |= 2;
                            PlaySound(0x24, 5000, 0x80, 0x80);
                        }
                    }
                    if (gMode == 7 && p->unk4BE == 1 && p->unk4D7 < gNumCameras) {
                        gBestTimes[D_800B0E38][D_800B0E32].flags |= 0x100;
                        PlaySound(0x24, 5000, 0x80, 0x80);
                    }
                    p->unk4F9 = 0x80;
                    p->unk496 |= 1;
                }
            }
            if (p->unk4C7 != 0) {
                count++;
            }
        }
    }

    if (D_800B07E6 != 0 && D_800B07FE != -1) {
        if (gEvent == 3) {
            D_800B0AF4 = 30;
            D_800B07FF = 1;
            D_800E02BC[0] |= 1 << D_800B07FE;
        } else {
            gModeFlags = 0x10;
            D_800B0F10 = (gEvent == 2) ? 2 : 1;
        }
        StartFade(0, 8);
        D_800B0CE0 = 1;
    } else if ((gCourse != 29 && gCourse != 30 && gMode != 0 && gMode != 10 && gMode != 17 && count > 0 && D_800B0CE0 == 0)
               || (gCourse != 30 && D_800B0BD2 != 0 && gRaceTime > 18000)) {
        if (D_800B0BD2 == 0 && count != gNumCameras) {
        } else if (D_800B0BD2 != 0) {
            if (D_800B07E4 != 0) {
                D_800B0F10 = 0;
            } else {
                D_800B0AF4 = 30;
            }
            StartFade(0, 8);
            D_800B0CE0 = 1;
        } else {
            {
                if (gSplitScreen == 0 && gModeFlags == 0 && gMode == 1) {
                    AdjustLevel(gRacers[0].unk4BE);
                }
                if (D_800B07E4 != 0) {
                    if (gMode == 2 && gNumRacers > gNumCameras) {
                        SimulateBattle();
                    }
                    if (D_800B07E4 != 0 && D_800C1DEF.unk0 == 1) {
                        CheckUnlocks();
                        if (D_800B0800 != -1) {
                            D_800B0801 = D_800B0800;
                            D_800B0800 = -1;
                        }
                    }
                }
                QueueRaceJingle();
                gMode = 10;
                D_800B0A64 = 0;
                D_800B0AF0 = 0;
                D_800B0E48 = 1;
                D_800B0E49 = 1;
                D_800B0E4A = 1;
                D_800B0E4B = 1;
            }
        }
    } else if (D_800B07CC != 0) {
        VehicleSelectInput(0, 0);
        VehicleSelectInput(1, 1);
        OptionsInput();
    } else if (D_800B07CB != 0) {
        for (i = 0; i < D_800B07CB; i++) {
            VehicleSelectInput(i, i);
        }
        CheckPlayersReady();
    } else if (D_800B07CE != 0) {
        VehicleSelectInput(0, 0);
        MenuColumnInput();
    } else if (D_800B07CD != 0) {
        VehicleSelectInput(0, 0);
        VolumeInput(0);
    } else if ((gCourse == 29 || gCourse == 30 || gMode == 0 || gMode == 18 || gMode == 10 || gMode == 17)
               && (gFadeDone != 0 || D_800B0CE0 == 0)) {
        if (D_800B0CBC[0] != -1) {
            VehicleSelectInput(D_800B0CBC[0], 0);
            MenuInput(D_800B0CBC[0]);
        }
        if (D_800B0CBD != -1) {
            VehicleSelectInput(D_800B0CBD, 1);
            MenuInput(D_800B0CBD);
        }
    }

    if (gFadeR == 0x80 && gMode != 0 && gMode != 10 && gMode != 17 && gMode != 18
        && gCourse != 29 && gCourse != 30) {
        for (i = 0; i < 2; i++) {
            int n = i;   /* the original keeps (int)i in $a0 for the call below */
            if (D_800B0CBC[n] == -1) continue;
            if (D_800B0BD2 == 0 && gRacers[n].unk4C7 == 0
                && (((gPadHeld[n] & 8) && !(gPadPrev[n] & 8)) || D_800B063C[n] == 3)) {
                PauseMusic(n);
                StopAllVoices();
                PlaySound(15, 0x1800, 0x60, 0x60);
                D_800B0BD0 = 1;
                D_800B07DA = 60;
                D_800B0C10 = i;
                D_800B07D0 = 0;
                if (D_800B07E6 != 0) {
                    D_800B0E78 = 7;
                } else if ((gModeFlags & 0x10) || gMode == 7) {
                    D_800B0E78 = 9;
                } else if (D_800B07E4 != 0) {
                    D_800B0E78 = 4;
                } else {
                    D_800B0E78 = 0;
                }
                gMenuCursor[i][0] = 0;
                GetMenuSize();
            } else if (D_800B0BD2 != 0 && (gPadHeld[i] & 8) && !(gPadPrev[i] & 8)) {
                if (D_800B07E4 != 0 || (gBestTimes[D_800B0E38][D_800B0E32].flags & 1)) {
                    D_800B0F10 = 0;
                } else {
                    D_800B0AF4 = 30;
                }
                StartFade(0, 8);
                D_800B0CE0 = 1;
            }
        }
    }

    ClearRacerDecals();
    UpdateWobble();
    UpdateBlinkLights();
    if (gDrawFlags & 1) {
        CollideAllRacers();
        PickAiTargets();
        SnapRacersToCameras();
        if (gCountdown == 0) {
            FindRacerPath(&gRacers[D_800C3058[gNumRacers + gNumExtraRacers]]);
        }
        p = gRacers;
        for (i = 0; i < gNumRacers + gNumExtraRacers; i++, p++) {
            if (p->unk496 & 1) {
                j = 0;
                if (!(p->unk496 & 0x60)) {
                    j = GetAiPad(p);
                }
                UpdateRacer(p, j, -1);
            } else {
                q = p;
                /* "j = i" is written twice: this raises i's ref count so GCC's global allocator
                   gives i $s3 before a ($s4); cross-jumping merges the two copies again */
                if (i == 0 && D_800B07E4 != 0) {
                    if (D_800C1DEF.unk0 == 2 && D_800C1DEF.unk5A != 0
                        && D_800C1DEF.unk5B == 1 && D_800C1DEF.unk4A == D_800C1DEF.unk5B) {
                        q = gRacers;
                        j = 1;
                    } else {
                        j = i;
                    }
                } else {
                    j = i;
                }
                flag = 0;
                if (q->unk4F9 & 0x7F) {
                    flag = gMode == 1;
                }
                if (flag) {
                    v = D_800B0CE8[j];
                    /* re-reading the array stops fold from merging the two bit tests into one */
                    if (!(v & 0x2000) || (D_800B0CE8[j] & 0x4000)) {
                        a = 0;
                        b = 0;
                        if (v & 0x80) {
                            D_800B0CE8[j] = v - 0x80;
                            b = 1;
                        } else if (v & 0x20) {
                            D_800B0CE8[j] = v - 0x20;
                            a = 1;
                        }
                        D_800B0CE8[j] |= AiFollowPath(q, q->unk4DF);
                        if (b) {
                            w = D_800B0CE8[i];
                            if (!(w & 0xA0)) {
                                D_800B0CE8[i] = w | 0x80;
                            } else if (w & 0x20) {
                                D_800B0CE8[i] = w - 0x20;
                            }
                        } else if (a) {
                            w = D_800B0CE8[i];
                            if (!(w & 0xA0)) {
                                D_800B0CE8[i] = w | 0x20;
                            } else if (w & 0x80) {
                                D_800B0CE8[i] = w - 0x80;
                            }
                        }
                    }
                }
                UpdateRacer(q, (short)D_800B0CE8[j], j);
            }
            if (i < gNumCameras) {
                UpdateAiAim(p);
            }
        }
        UpdateRacerParts(gRacers, gNumRacers + gNumExtraRacers);
        UpdateRacePositions();
        UpdateRacerPoses(gRacers, gNumRacers + gNumExtraRacers);
    } else if (gMode == 17 || D_800B07CB != 0) {
        PlaceMenuRacers();
    }
    UpdateAmbientSounds();
    UpdateRacerStates();
    SpawnRacerParticles();
    AnimateTextures();
    UpdatePickups();
    UpdateProjectiles();
    if (gModeFlags & 0x40) {
        UpdateChicken();
    }
    PlayVoiceLines(D_800B07CB != 0 ? D_800B0F19 : gNumRacers + gNumExtraRacers);
    UpdateRumble();
    UpdateCamera(&gCameras[0], &gRacers[0]);
    if (gSplitScreen != 0) {
        UpdateCamera(&gCameras[1], &gRacers[1]);
    }
    if (gDrawFlags & 1) {
        p = gRacers;
        for (i = 0; i < gNumCameras; i++, p++) {
            if (p->unk4DB != 0 || ((p->unk4C8 != 0 || (p->unk4C5 != 0 && p->unk4D6 != 0)) && *gRandomBytes++ < 0x20)) {
                SpawnFlash(p->unk0, p->unk398, p->unk8, 0, p->unk176 * p->unk442 / 4096);
            }
            UpdateSkidMarks(p);
        }
    }
    if (gCourse == 30) {
        UpdateBarrels();
    }
    UpdateWeather();
    UpdateParticles();
    UpdateStreaks();
    UpdateFlashes();
    AnimateGateGrid();
    D_800B0A74 = 0x1000 - (D_800B07D8 << 10) / 60;
    DrawFrame();
}
