#include "common.h"
#include "libgpu.h"
typedef struct { u32 tag; u8 r0, g0, b0, code; short x0, y0; short w, h; } TILE;
typedef struct { short x, y, w, h; } RECT;
typedef struct { char pad[0x2B4]; u32 ot; } DrawEnv;
short gFadeR, gFadeB, gFadeG, D_800AFECE, D_800AFED4;
extern u32 *D_800B0A70;
extern char *gPrimEnd;
extern DrawEnv *gDrawBuf;
extern char *gPrimPtr;
void SetTile(void *);
int GetTPage(int, int, int, int);
void SetDrawMode(void *, int, int, int, RECT *);

#define T ((TILE *)gPrimPtr)

void DrawScreenFade(void) {
    RECT rc;
    int r, g, b;

    if (gFadeR == 0x80 && gFadeG == gFadeR && gFadeB == gFadeG) return;
    if (D_800AFED4 == 0) {
        if (!(gPrimPtr + 0x68 < gPrimEnd)) return;
    } else {
        D_800AFED4--;
    }
    if (D_800AFECE >= 0) {
        T->w = 0x200;
        T->x0 = 0;
        T->y0 = D_800AFECE;
        T->h = 0xF0 - D_800AFECE;
    } else {
        T->w = 0x200;
        T->x0 = 0;
        T->y0 = 0;
        T->h = 0xF0;
    }
    SetTile(gPrimPtr);
    setSemiTrans(T, 1);
    if (gFadeR > 0x80 || gFadeG > 0x80 || gFadeB > 0x80) {
        r = (gFadeR - 0x80) * 2;
        g = (gFadeG - 0x80) * 2;
        b = (gFadeB - 0x80) * 2;
        if (r < 0) r = 0; else if (r >= 0x100) r = 0xFF;
        if (g < 0) g = 0; else if (g >= 0x100) g = 0xFF;
        if (b < 0) b = 0; else if (b >= 0x100) b = 0xFF;
        T->r0 = r;
        T->g0 = g;
        T->b0 = b;
        if (D_800AFECE < 0) addPrim(&gDrawBuf->ot, gPrimPtr);
        else addPrim(D_800B0A70, gPrimPtr);
        rc.x = 0; rc.y = 0; rc.w = 0x100; rc.h = 0x100;
        gPrimPtr += sizeof(TILE);
        SetDrawMode(gPrimPtr, 1, 1, GetTPage(0, 1, 0, 0) & 0xFFFF, &rc);
        if (D_800AFECE < 0) addPrim(&gDrawBuf->ot, gPrimPtr);
        else addPrim(D_800B0A70, gPrimPtr);
        gPrimPtr += 0xC;
    } else {
        r = (0x80 - gFadeR) * 2;
        g = (0x80 - gFadeG) * 2;
        b = (0x80 - gFadeB) * 2;
        if (r < 0) r = 0; else if (r >= 0x100) r = 0xFF;
        if (g < 0) g = 0; else if (g >= 0x100) g = 0xFF;
        if (b < 0) b = 0; else if (b >= 0x100) b = 0xFF;
        T->r0 = r;
        T->g0 = g;
        T->b0 = b;
        if (D_800AFECE < 0) addPrim(&gDrawBuf->ot, gPrimPtr);
        else addPrim(D_800B0A70, gPrimPtr);
        rc.x = 0; rc.y = 0; rc.w = 0x100; rc.h = 0x100;
        gPrimPtr += sizeof(TILE);
        SetDrawMode(gPrimPtr, 1, 1, GetTPage(0, 2, 0, 0) & 0xFFFF, &rc);
        if (D_800AFECE < 0) addPrim(&gDrawBuf->ot, gPrimPtr);
        else addPrim(D_800B0A70, gPrimPtr);
        gPrimPtr += 0xC;
    }
}
