#include "common.h"
/* LoadVehicle - loads one kart asset (if present), records its slot, and adds it to the kart grid
 * order (D_800AC6C0) when unlocked; kart 8 also sets D_800B0A42. Same shape as LoadCharacter. */
typedef struct { u8 pad0[0xE]; u8 flags; u8 kart; u8 f10; u8 pad11[3]; } Chr20;
typedef struct { u8 pad0[3]; u8 flags; } Kart4;
extern int D_800AD10C[];
extern int D_800B0A3C;
extern int D_800B0D28, D_800B0E08;
extern u8 D_800D1560[];
extern s8 gCharacterGrid[5][5];
extern Chr20 gCharacterIcons[];
extern Kart4 gVehicleInfo[];
extern u8 D_800AC6C0[];
s8 D_800B0A42;
short D_800B0F54;
extern int strcmp(int, int *);
extern void LoadModelSet(int, int, int, int, int *, int *);

static inline short FindKartSlot(short kart) {
    short i, j;
    for (i = 0; i < 5; i++)
        for (j = 0; j < 5; j++)
            if (gCharacterIcons[gCharacterGrid[i][j]].kart == kart)
                return i * 5 + j;
    return -1;
}

void LoadVehicle(short kart, short *count, int a2, int a3) {
    short k;
    if (strcmp(D_800AD10C[kart], &D_800B0A3C) == 0)
        return;
    LoadModelSet(D_800AD10C[kart], a2, a3, *count, &D_800B0D28, &D_800B0E08);
    D_800D1560[kart] = *count;
    (*count)++;
    k = FindKartSlot(kart);
    if (k != -1 && D_800B0F54 < 25 && (gVehicleInfo[kart].flags & 1)) {
        D_800AC6C0[k] = kart;
        if (kart == 8)
            D_800B0A42 = k;
        D_800B0F54++;
    }
}
