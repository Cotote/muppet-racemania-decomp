/* verify-rodata: 0x800E3F8C */
#include "fmv.h"
extern DECENV gDec;
extern short gPPW;
extern short gFrameCount;
extern int gFirstSlice;
extern int gMovieEnded;
extern int gBrightness;
extern int gFrame, gLastFrame;
extern u8 gNoPicture;
extern int gPictureWidth, gPictureHeight;
int ClearImage(RECT *, int, int, int);
int LoadImage(RECT *, void *);
int DecDCTout(void *, int);
int StCdInterrupt(void);
extern int StCdIntrFlag;

/* called when a strip of the picture has been decoded: draws it (darkened while fading) and
   starts on the next strip */
void StrCallback(void) {
    int i, n, mod;
    u32 *p;

    if (gPPW == 3 && StCdIntrFlag != 0) {
        StCdInterrupt();
        StCdIntrFlag = 0;
    }
    p = (u32 *)gDec.imgbuf;
    n = gDec.slice.w * gDec.slice.h / 2;
    switch (gBrightness) {
    case 0:
        for (i = 0; i < n; i++)
            *p++ = 0;
        break;
    case 1:
        for (i = 0; i < n; i++) {
            *p = (*p & 0x80808080) >> 7;
            p++;
        }
        break;
    case 2:
        for (i = 0; i < n; i++) {
            *p = (*p & 0xC0C0C0C0) >> 6;
            p++;
        }
        break;
    case 3:
        for (i = 0; i < n; i++) {
            *p = (*p & 0xE0E0E0E0) >> 5;
            p++;
        }
        break;
    case 4:
        for (i = 0; i < n; i++) {
            *p = (*p & 0xF0F0F0F0) >> 4;
            p++;
        }
        break;
    case 5:
        for (i = 0; i < n; i++) {
            *p = (*p & 0xF8F8F8F8) >> 3;
            p++;
        }
        break;
    case 6:
        for (i = 0; i < n; i++) {
            *p = (*p & 0xFCFCFCFC) >> 2;
            p++;
        }
        break;
    case 7:
        for (i = 0; i < n; i++) {
            *p = (*p & 0xFEFEFEFE) >> 1;
            p++;
        }
        break;
    }
    LoadImage(&gDec.slice, gDec.imgbuf);
    if (gFirstSlice != 0 && (mod = gDec.rect[gDec.rectid].w % (gPPW * 8)) != 0) {
        gFirstSlice = 0;
        gDec.slice.x += mod * gPPW / 2;
    } else {
        gDec.slice.x += gPPW * 8;
    }
    if (gDec.slice.x < gDec.rect[gDec.rectid].x + gDec.rect[gDec.rectid].w) {
        DecDCTout(gDec.imgbuf, bound(gDec.slice.w, 8 * PPW) * bound(gDec.slice.h, 16) / 2);
    } else {
        gDec.isdone = 1;
        gDec.rectid = gDec.rectid ? 0 : 1;
        gDec.slice.x = gDec.rect[gDec.rectid].x;
        gDec.slice.y = gDec.rect[gDec.rectid].y;
        gFirstSlice = 1;
    }
}
