#include "names.h"
void DrawSync(int);
void ClearOTagR(char *, int);
extern char *D_800B0A70;
short D_800B0B08;
extern char *D_800B0D3C;
extern char *D_800B0D54;
extern char *gPrimEnd;
extern char *gDrawBuf;
int D_800B0E14;
extern char *gPrimPtr;
extern char D_801AEDE0[];
extern char D_801BFCE0[];
extern char D_801E79B4[];

void RestartDrawBuffer(void) {
    char *p;

    DrawSync(0);
    ClearOTagR(gDrawBuf + 0x2B4, 0xAF4);
    gPrimPtr = gDrawBuf + 0x2FC4;
    gPrimEnd = gDrawBuf + 0x1050C;
    if (gDrawBuf == D_801AEDE0) {
        D_800B0D3C = D_801BFCE0;
        p = D_801E79B4;
    } else {
        D_800B0D3C = D_801E79B4;
        p = D_801BFCE0;
    }
    D_800B0D54 = p;
    D_800B0B08 = -1;
    D_800B0A70 = gDrawBuf + 0x2C4;
    D_800B0E14 += 4;
}
