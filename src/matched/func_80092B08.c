#include "common.h"
/* LoadCharacter - loads one character asset (if present), records its slot, and adds it to the select
 * grid order (D_800AC6A4) when unlocked. FindSlot: position of the character in the 5x5 grid. */
typedef struct { u8 pad0[0xE]; u8 flags; u8 kart; u8 f10; u8 pad11[3]; } Chr20;
extern int D_800AD1CC[];
extern int D_800B0A3C;
extern int D_800B0D28, D_800B0E08;
extern u8 D_800C3028[];
extern s8 gCharacterGrid[5][5];
extern Chr20 gCharacterIcons[];
extern u8 D_800AC6A4[];
short D_800B0ED4;
extern int strcmp(int, int *);
extern void LoadModelSet(int, int, int, int, int *, int *);

static inline short FindSlot(short chr) {
    short i, j;
    for (i = 0; i < 5; i++)
        for (j = 0; j < 5; j++)
            if (gCharacterGrid[i][j] == chr)
                return i * 5 + j;
    return -1;
}

void LoadCharacter(short chr, short *count, int a2, int a3) {
    int *e;
    short k;
    if (strcmp(D_800AD1CC[chr], &D_800B0A3C) == 0)
        return;
    LoadModelSet(D_800AD1CC[chr], a2, a3, *count, &D_800B0D28, &D_800B0E08);
    D_800C3028[chr] = *count;
    (*count)++;
    k = FindSlot(chr);
    if (k != -1 && D_800B0ED4 < 25 && (gCharacterIcons[chr].flags & 1)) {
        D_800AC6A4[k] = chr;
        D_800B0ED4++;
    }
}
