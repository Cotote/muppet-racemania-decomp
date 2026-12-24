#include "common.h"
/* OptionsInput - options screen input for the two players: left/right (D_800B0D34) toggles the
 * player's vibration or other option (depending on the selected row), with a click sound; a vibration
 * switched on gives a short test rumble. Confirm (D_800B0798, or the 60 s timeout) / back (D_800B0794)
 * leaves the screen, back also saving the options into the save data. */
typedef struct { s8 row; s8 pad; } Sel;
typedef struct { u8 d; u8 pad; } Delta;
typedef struct {
    u8 pad0[0x4B7];
    u8 rumble;          /* 0x4B7 */
    u8 pad4B8[0x32];
    s8 f4EA;
    s8 f4EB;
    u8 pad4EC[0x18];
} Racer;
extern Sel gMenuCursor[];
extern short D_800B0640[];
extern Delta D_800B0D34[];
extern s8 D_800B0DD4[];
extern s8 D_800B0C5A[];
extern s8 D_800B0798[];
extern s8 D_800B0794[];
extern int D_800B0AF0;
extern u8 D_800B07CC;
extern short D_800B0E8A;
extern u8 D_800E1B20[];
extern u8 *gRandomBytes;
extern Racer gRacers[];
extern u8 D_800E0392, D_800E0393, D_800E0394, D_800E0395;
extern void PlaySound(int, int, int, int);
extern void GetMenuSize(void);

void OptionsInput(void) {
    short i;
    s8 *opt;
    short old;
    short st;
    short changed;

    st = 0;
    for (i = 0; i < 2; i++) {
        changed = 0;
        if (gMenuCursor[i].row == 0)
            opt = &D_800B0DD4[i];
        else
            opt = &D_800B0C5A[i];
        old = *opt;
        if (gMenuCursor[i].row != 1 || D_800B0640[i] == 7) {
            *opt += D_800B0D34[i].d;
            if (*opt < 0)
                *opt = 0;
            else if (*opt >= 2)
                *opt = 1;
            if (*opt != old) {
                PlaySound(0xE, 0x1800, 0x40, 0x40);
                if (*opt != 0)
                    changed = 1;
            }
        }
        if (gMenuCursor[i].row == 1 && *opt != 0 && D_800B0640[i] == 7) {
            if (changed || (gRacers[i].f4EA == 0 && *gRandomBytes++ < 8)) {
                gRacers[i].rumble = changed ? 0xFF : (*gRandomBytes++ >> 1) + 0x80;
                gRacers[i].f4EB = 0x1F;
                gRacers[i].f4EA = 0x1F;
            }
        }
        if (D_800B0798[i] != 0 || D_800B0AF0 >= 1800)
            st = 1;
        else if (D_800B0794[i] != 0)
            st = 2;
    }
    if (st != 0) {
        D_800B07CC = 0;
        gMenuCursor[0].row = D_800E1B20[D_800B0E8A];
        GetMenuSize();
        if (st == 2) {
            D_800E0392 = D_800B0DD4[0];
            D_800E0394 = D_800B0C5A[0];
            D_800E0393 = D_800B0DD4[1];
            D_800E0395 = D_800B0C5A[1];
        }
    }
}
