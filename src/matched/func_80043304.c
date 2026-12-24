#include "names.h"
void ProfileReset(void);
void UpdateSkyColor(char *);
void PutDrawEnv(char *);
void PutDispEnv(char *);
void DrawSkyImage(char *);
void DrawSkyTiles(void);
void DrawScreenFade(void);
void DrawOTag(char *);
void ReadPads(void);
void ClearOTagR(char *, int);
int D_800B062C;
char *D_800B0A70;
int D_800B0AD0;
int D_800B0AD4;
extern short D_800B0B08;
int D_800B0B5C;
short D_800B0C1A;
short D_800B0C9A;
char *D_800B0D3C;
char *D_800B0D54;
char *gPrimEnd;
char *gDrawBuf;
extern int D_800B0E14;
char *gPrimPtr;
extern char D_800D8CF0[];
extern char D_801AEDE0[];
extern char D_801BFCE0[];
extern char D_801E79B4[];

void FlipDisplay(void) {
    char *p;
    char *q;
    char *r;

    ProfileReset();
    UpdateSkyColor(gDrawBuf);
    PutDrawEnv(gDrawBuf);
    if (D_800B062C != 1) {
        PutDispEnv(gDrawBuf + 0x270);
    } else {
        PutDispEnv(D_800D8CF0);
    }
    if (D_800B0C1A + D_800B0C9A != 0) {
        if (D_800B0C9A == 1) {
            DrawSkyImage(gDrawBuf);
        } else {
            if (D_800B0C1A == 1) {
                DrawSkyImage(gDrawBuf);
            }
            if (D_800B0C1A == 2) {
                DrawSkyTiles();
            }
        }
    }
    DrawScreenFade();
    DrawOTag(gDrawBuf + 0x2E80);
    ReadPads();
    p = D_801AEDE0;
    q = p;
    if (gDrawBuf == p) {
        p += 0x27CD4;
    }
    gDrawBuf = p;
    if (p == q) {
        D_800B0B5C = D_800B0AD0;
    } else {
        D_800B0B5C = D_800B0AD4;
    }
    ClearOTagR(gDrawBuf + 0x2B4, 0xAF4);
    gPrimPtr = gDrawBuf + 0x2FC4;
    gPrimEnd = gDrawBuf + 0x1050C;
    if (gDrawBuf == D_801AEDE0) {
        D_800B0D3C = D_801BFCE0;
        r = D_801E79B4;
    } else {
        D_800B0D3C = D_801E79B4;
        r = D_801BFCE0;
    }
    D_800B0D54 = r;
    D_800B0B08 = -1;
    D_800B0A70 = gDrawBuf + 0x2C4;
    D_800B0E14 += 4;
}
