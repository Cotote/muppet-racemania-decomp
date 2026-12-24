/* verify-rodata: 0x800E3FAC */
#include "fmv.h"
typedef struct {
    RECT disp, screen;
    u8 isinter, isrgb24, pad0, pad1;
} DISPENV;
typedef struct {
    int words[0x5C / 4];
} DRAWENV;
typedef struct {
    u8 left, leftToRight, right, rightToLeft;
} CdlATV;

int printf(char *, ...);
void free(void *);
int iso_open(char *, int);
int iso_fileloc(int);
int iso_filesize(int);
void iso_int_to_pos(u32, CdlLOC *);
void iso_close(int);
void *DAlloc(HEAP *, int);
void DecDCTReset(int);
void DecDCToutCallback(void (*)(void));
void StrCallback(void);
void StSetRing(void *, int);
void StSetStream(int, int, int, void *, void *);
void SetDispMask(int);
void PutDispEnv(DISPENV *);
void PutDrawEnv(DRAWENV *);
void SetDefDispEnv(DISPENV *, int, int, int, int);
void SetDefDrawEnv(DRAWENV *, int, int, int, int);
int DrawSync(int);
int VSync(int);
int CdControl(int, void *, void *);
int CdRead2(int);
int CdMix(CdlATV *);
void func_800A47E0(void);
void func_800A4840(void);
void SsSetSerialVol(int, short, short);
int StrNextVlc(DECENV *);
void StrSync(DECENV *, int);
void DecDCTin(u32 *, int);
void DecDCTout(void *, int);
void ReadPads(void);
void PlaySound(int, int, int, int);

extern HEAP *gHeap;
extern short gPPW; /* 2 = 16-bit picture, 3 = 24-bit */
extern short gFrameCount;
extern DECENV gDec;
extern CdlLOC gMovieLoc;
extern int gFirstSlice;
extern int gMovieEnded;
extern int gMovieSize;
extern int gBrightness; /* brightness, 8 = full */
extern int gFrame;      /* number of the current picture */
extern u8 gNoPicture;
extern short gMusicVolume;
extern short gPadHeld;
extern int D_800B0E84;

#define CDVOLUME(v)                                                                                                    \
    vol.left = (v), vol.leftToRight = vol.left, vol.right = vol.left, vol.rightToLeft = vol.left, CdMix(&vol)

/* plays a movie: START or X fades it out early */
void RunMovie(char *name, short frames, short depth, short x, short y, short screenY, int noSkip) {
    DISPENV disp;
    DRAWENV draw;
    u8 unused[0x828];
    CdlATV vol;
    void *ring;
    int fd, id, fade;
    u8 n;

    gBrightness = 8;
    gPPW = depth;
    gFrameCount = frames;
    gFirstSlice = 1;
    gMovieEnded = 0;
    fd = iso_open(name, 0);
    if (fd != -1) {
        printf("Found file - %s\n", name);
        iso_int_to_pos(iso_fileloc(fd), &gMovieLoc);
        gMovieSize = iso_filesize(fd);
        iso_close(fd);
    } else {
        printf("File not found - %s\n", name);
    }
    gDec.vlcbuf[0] = DAlloc(gHeap, 0x28000);
    gDec.vlcbuf[1] = DAlloc(gHeap, 0x28000);
    gDec.vlcid = 0;
    gDec.imgbuf = DAlloc(gHeap, gPPW << 13);
    gDec.rectid = 0;
    gDec.isdone = 0;
    gDec.rect[0].x = x * gPPW / 2;
    gDec.rect[0].y = y;
    gDec.rect[0].w = gPPW * 160;
    gDec.rect[0].h = 240;
    gDec.rect[1].x = x * gPPW / 2;
    gDec.rect[1].y = y + 240;
    gDec.rect[1].w = gPPW * 160;
    gDec.rect[1].h = 240;
    gDec.slice.x = x * gPPW / 2;
    gDec.slice.y = y;
    gDec.slice.w = gPPW * 8;
    gDec.slice.h = 240;
    DecDCTReset(0);
    DecDCToutCallback(StrCallback);
    ring = DAlloc(gHeap, 0x4000);
    StSetRing(ring, 32);
    StSetStream(gPPW == 3, 1, 0x0FFFFFFF, 0, 0);
    SetDispMask(0);
    disp.screen.x = 0;
    disp.screen.y = screenY;
    disp.screen.h = 240;
    if (gPPW == 3) {
        disp.isrgb24 = 1;
        disp.disp.w = disp.disp.w * 2 / 3;
    }
    PutDispEnv(&disp);
    PutDrawEnv(&draw);
    while (CdControl(0x15, &gMovieLoc, 0) == 0)
        ;
    while (CdRead2(0x1C0) == 0)
        ;
    CdControl(0xC, 0, 0);
    CDVOLUME(0);
    SsSetSerialVol(0, gMusicVolume, gMusicVolume);
    fade = 0;
    StrNextVlc(&gDec);
    while (gFrame < frames) {
        ReadPads();
        if (fade != 0) {
            n = (12 - fade++) * 112 / 12;
            CDVOLUME(n);
            gBrightness = (12 - fade) * 8 / 12;
        } else if (gFrame <= 16) {
            CDVOLUME(gFrame * 7);
        } else if (gFrame + 16 >= frames) {
            CDVOLUME((frames - gFrame) * 7);
            gBrightness = (frames - gFrame) / 2;
        }
        DecDCTin(gDec.vlcbuf[gDec.vlcid], gPPW);
        DecDCTout(gDec.imgbuf, bound(gDec.slice.w, 8 * PPW) * bound(gDec.slice.h, 16) / 2);
        StrNextVlc(&gDec);
        if (gNoPicture == 1)
            break;
        StrSync(&gDec, 0);
        VSync(0);
        id = gDec.rectid ? 0 : 1;
        SetDefDispEnv(&disp, gDec.rect[id].x - x * gPPW / 2, gDec.rect[id].y - y, gDec.rect[id].w, gDec.rect[id].h);
        disp.screen.x = 0;
        disp.screen.y = screenY;
        disp.screen.h = 240;
        SetDefDrawEnv(&draw, gDec.rect[id].x, gDec.rect[id].y, gDec.rect[id].w, gDec.rect[id].h);
        if (gPPW == 3) {
            disp.isrgb24 = 1;
            disp.disp.w = disp.disp.w * 2 / 3;
        }
        PutDispEnv(&disp);
        PutDrawEnv(&draw);
        SetDispMask(1);
        if (gFrame + 16 < frames && noSkip < gFrame && fade == 0 && (gPadHeld & 0x4008)) {
            PlaySound(0xF, 0x1800, 0x60, 0x60);
            fade = 1;
        }
        if (D_800B0E84 == 1 || fade == 12)
            break;
        if (gMovieEnded == 1) {
            CdControl(8, 0, 0);
            break;
        }
    }
    CdControl(0xB, 0, 0);
    SsSetSerialVol(0, 0, 0);
    CDVOLUME(0);
    func_800A47E0();
    func_800A4840();
    DecDCToutCallback(0);
    DrawSync(0);
    free(ring);
    free(gDec.vlcbuf[0]);
    free(gDec.vlcbuf[1]);
    free(gDec.imgbuf);
}
