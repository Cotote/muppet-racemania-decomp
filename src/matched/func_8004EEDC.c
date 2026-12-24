#include "common.h"
/* DrawBattleScores - draws the battle score row: for each listed player a spinning character icon, the
 * score number under it (colour by rank/zero) and, for human players, a blinking "P1"/"P2" label. */
typedef struct { u8 pad[0xA]; u8 u, v, tex; u8 padD[7]; } Chr;
typedef struct { u8 pad[0x4B2]; u8 chr; u8 pad2[0x504 - 0x4B3]; } Racer;
void DrawSpriteRotated(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
void DrawText(char *s, int x, int y, int a3, int a4, int a5, int a6);
int sprintf(char *, char *, ...);
char *txtP1;
char *txtP2;
extern short gSinTable[];
extern Chr gCharacterIcons[];
extern char D_800B06E0[];
extern int D_800B07D4;
extern u8 D_800C1DEF;
extern u8 D_800C1E00[];
extern u8 D_800C1E30[];
extern u8 D_800C1E4B;
extern Racer gRacers[];
extern char gTextBuf[];

void DrawBattleScores(short y) {
    short i;
    short x;
    int ang;
    short id;
    int score;
    int step;
    int col;

    step = 0x40;
    ang = (D_800B07D4 & 0x1F) << 7;
    x = 0x100 - (D_800C1E4B - 1) * 32;
    for (i = 0; i < D_800C1E4B; i++) {
        id = D_800C1E30[i];
        score = D_800C1E00[id];
        if (id < D_800C1DEF && D_800B07D4 % 30 < 15) {
            DrawText(id == 0 ? txtP1 : txtP2, x, y + 0x1B, 1, 2, 4, 0x60);
        }
        DrawSpriteRotated(x, y - 1, 0x10, 0x10, 4, (gSinTable[ang] / 128) & 0xFFF,
                      gCharacterIcons[gRacers[id].chr].u, gCharacterIcons[gRacers[id].chr].v,
                      0x2F, 0x2F, 0x80, 0x80, 0x80, gCharacterIcons[gRacers[id].chr].tex, 0, 0x60);
        ang = (ang - 0x333) & 0xFFF;
        id = score;
        sprintf(gTextBuf, D_800B06E0, id);
        if (id == 0)
            col = 7;
        else if (i == 0)
            col = 5;
        else
            col = 6;
        DrawText(gTextBuf, x, y + 1, 1, 1, col, 0x60);
        x += step;
    }
}
