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
/* header of each picture on the disc */
typedef struct {
    u16 id, type;
    u16 secCount, nSectors;
    int frameCount; /* 0x08 */
    int frameSize;
    u16 width, height; /* 0x10 */
    u32 headm, headv;  /* 0x14 */
} STHEADER;
int StGetNext(u32 **, u32 **);
int StFreeRing(u32 *, ...);

/* fetches the next picture from the disc (0 = none came) and notes its size */
u32 *StrNext(DECENV *dec) {
    RECT clear;
    u32 *addr;
    STHEADER *sector;
    int tries;

    tries = 0x800000;
    while (StGetNext(&addr, (u32 **)&sector)) {
        if (--tries == 0)
            return 0;
    }
    if (addr[0] != sector->headm || addr[1] != sector->headv) {
        StFreeRing(addr, sector);
        return 0;
    }
    gLastFrame = gFrame;
    gFrame = sector->frameCount;
    if (gFrame < gLastFrame)
        gMovieEnded = 1;
    if ((u32)sector->frameCount >= gFrameCount - 2)
        gMovieEnded = 1;
    if (gPictureWidth != sector->width || gPictureHeight != sector->height) {
        clear.x = 0;
        clear.y = 0;
        clear.w = 480;
        clear.h = 512;
        ClearImage(&clear, 0, 0, 0);
        gPictureWidth = sector->width;
        gPictureHeight = sector->height;
    }
    dec->rect[0].w = dec->rect[1].w = gPictureWidth * gPPW / 2;
    dec->rect[0].h = dec->rect[1].h = gPictureHeight;
    dec->slice.h = gPictureHeight;
    return addr;
}
