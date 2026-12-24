#include "common.h"
/* VehicleSelectInput - car-select screen input for player p on pad c: left/right picks the car, up/down the
 * colour (with key-repeat latches), confirm/back set the player's ready flags and play the menu sounds. */
typedef struct { s8 car, col; } Sel;
typedef struct { u8 lr, ud; } Latch;
typedef struct { char pad[0x4B7]; u8 f4B7; char pad4B8[0x4EA - 0x4B8]; u8 f4EA, f4EB; char pad4EC[0x504 - 0x4EC]; } Racer;

void InitScreenOffset(int, int);
void PlaySound(int, int, int, int);
void UseOwnVehicle(int, int);
void GetMenuSize(void);
void SetRacerVehicle(Racer *, int);
void SetRacerCharacter(Racer *, int);

s8 D_800B07AA;
s8 D_800B07AB;
extern s8 D_800AC6A4[];
extern s8 D_800AC6C0[];
extern short D_800B0640[];
extern s8 D_800B0794[];
extern s8 D_800B0798[];
extern s8 D_800B079C[];
extern s8 D_800B07A0[];
extern s8 D_800B07CB;
extern s8 D_800B07CC;
extern s8 D_800B07CE;
extern u16 gModeFlags;
extern u8 D_800B0A42;
extern short D_800B0A64;
extern int gTicks;
extern int D_800B0AF0;
extern s8 D_800B0C5A[];
extern short D_800B0CE0;
extern u16 D_800B0CE8[];
extern short D_800B0D34[];
extern s8 D_800B0D44;
extern short gMode;
extern s8 D_800B0D48;
extern s8 D_800B0DCE[];
extern Sel gMenuCursor[];
extern Latch D_800B0E48[];
extern short D_800B0E8A;
extern short D_800B0F28[];
extern short D_800B0F60;
extern u8 gFadeDone;
extern int gCourse;
extern Racer gRacers[];

void VehicleSelectInput(short p, short c) {
    u8 ok[2];
    s8 car, col;
    u16 pad;
    short v;

    col = gMenuCursor[p].col;
    car = gMenuCursor[p].car;
    pad = D_800B0CE8[c];
    if (D_800B0DCE[p] != 0)
        D_800B0F28[p] += gTicks;
    else
        D_800B0F28[p] = 0;
    GetMenuSize();
    if (D_800B0CE0 != 0 || gFadeDone == 0)
        return;
    ok[1] = 1;
    ok[0] = 1;
    if (gMode == 0xA && D_800B0A64 == 0) {
        ok[1] = 0;
    } else if (gMode != 0x11) {
        if (gMode == 0x10 && D_800B0E8A == 4) {
            if ((pad & 0xA0) == 0x20) {
                if (++D_800B0D44 > 0x20)
                    D_800B0D44 = 0x20;
            } else if ((pad & 0xA0) == 0x80) {
                if (--D_800B0D44 < 0)
                    D_800B0D44 = 0;
            }
            if ((pad & 0x50) == 0x40) {
                if (++D_800B0D48 > 0x20)
                    D_800B0D48 = 0x20;
            } else if ((pad & 0x50) == 0x10) {
                if (--D_800B0D48 < 0)
                    D_800B0D48 = 0;
            }
            InitScreenOffset(D_800B0D44, D_800B0D48);
        }
        if (gMenuCursor[p].car < 0)
            gMenuCursor[p].car = 0;
        else if (gMenuCursor[p].car >= D_800B07AB)
            gMenuCursor[p].car = D_800B07AB - 1;
        if (D_800B07CB == 0 || D_800B0DCE[p] == 0) {
            if ((pad & 0x50) == 0x10) {
                if (D_800B0E48[c].lr == 0) {
                    if (gMenuCursor[p].car > 0) {
                        gMenuCursor[p].car--;
                        PlaySound(0xE, 0x1800, 0x40, 0x40);
                    }
                    D_800B0E48[c].lr = 1;
                    D_800B0AF0 = 0;
                }
            } else if ((pad & 0x50) == 0x40) {
                if (D_800B0E48[c].lr == 0) {
                    if (gMenuCursor[p].car < D_800B07AB - 1) {
                        gMenuCursor[p].car++;
                        PlaySound(0xE, 0x1800, 0x40, 0x40);
                        if (D_800B07CC != 0 && D_800B0C5A[p] != 0 && gMenuCursor[p].car == 1 && D_800B0640[p] == 7) {
                            gRacers[p].f4B7 = 0xFF;
                            gRacers[p].f4EB = 0x1F;
                            gRacers[p].f4EA = 0x1F;
                        }
                    }
                    D_800B0E48[c].lr = 1;
                    D_800B0AF0 = 0;
                }
            } else {
                D_800B0E48[c].lr = 0;
            }
            D_800B0D34[p] = 0;
            if ((pad & 0xA0) == 0x80) {
                if (D_800B0E48[c].ud == 0) {
                    gMenuCursor[p].col--;
                    D_800B0E48[c].ud = 1;
                }
                D_800B0AF0 = 0;
                if (D_800B07A0[c] == 0) {
                    D_800B07A0[c] = 1;
                    D_800B0D34[p] = -1;
                }
            } else if ((pad & 0xA0) == 0x20) {
                if (D_800B0E48[c].ud == 0) {
                    gMenuCursor[p].col++;
                    D_800B0E48[c].ud = 1;
                }
                D_800B0AF0 = 0;
                if (D_800B07A0[c] == 0) {
                    D_800B07A0[c] = 1;
                    D_800B0D34[p] = 1;
                }
            } else {
                D_800B07A0[c] = 0;
                D_800B0D34[p] = 0;
                D_800B0E48[c].ud = 0;
            }
            if (D_800B07CB != 0) {
                if (gModeFlags & 0x80)
                    gMenuCursor[p].col = D_800B0A42;
                else if (gMenuCursor[p].col >= D_800B07AA)
                    gMenuCursor[p].col = D_800B07AA - 1;
                else if (gMenuCursor[p].col < 0)
                    gMenuCursor[p].col = 0;
                if (gMenuCursor[p].car != car) {
                    SetRacerVehicle(&gRacers[p], D_800AC6A4[gMenuCursor[p].car]);
                    UseOwnVehicle(p, 0);
                }
                if (gMenuCursor[p].col != col) {
                    SetRacerCharacter(&gRacers[p], D_800AC6C0[gMenuCursor[p].col]);
                    PlaySound(0xE, 0x1800, 0x40, 0x40);
                }
            }
        }
    }
    D_800B0798[p] = 0;
    D_800B0794[p] = 0;
    if ((gCourse == 0x1E && gMode == 0x10 && D_800B0E8A == 0) || (gMode == 0x15 && D_800B0F60 == 0) ||
        gMode == 0x12 || gMode == 0xE || (gMode == 0xA && D_800B0A64 == 0))
        v = 0;
    else
        v = 1;
    if ((v == 0 && (pad & 8)) || (v == 1 && (pad & 0x5000) == 0x4000)) {
        if (D_800B079C[c] == 0) {
            D_800B079C[c] = 1;
            D_800B0794[p] = 1;
            if (ok[0] != 0) {
                D_800B0AF0 = 0;
                if (gMode != 0xE && D_800B07CE == 0)
                    PlaySound(0xF, 0x1800, 0x60, 0x60);
            }
        }
    } else if ((pad & 0x5000) == 0x1000) {
        if (D_800B079C[c] == 0) {
            D_800B079C[c] = 1;
            D_800B0798[p] = 1;
            if (ok[1] != 0) {
                D_800B0AF0 = 0;
                if ((gMode != 0x10 || D_800B0E8A != 0) && (gMode != 0x15 || D_800B0F60 != 0))
                    PlaySound(0xF, 0x1800, 0x60, 0x60);
            }
        }
    } else {
        D_800B079C[c] = 0;
    }
}
