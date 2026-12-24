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
u32 *StrNext(DECENV *);
int StFreeRing(u32 *);
int DecDCTvlc(u32 *, u32 *);

/* unpacks the next picture; -1 if the disc didn't deliver one */
int StrNextVlc(DECENV *dec) {
    u32 *next;

    next = StrNext(dec);
    if (next == 0) {
        gNoPicture = 1;
        return -1;
    }
    dec->vlcid = dec->vlcid ? 0 : 1;
    DecDCTvlc(next, dec->vlcbuf[dec->vlcid]);
    StFreeRing(next);
    return 0;
}
