#include "memcard.h"
typedef struct {
    int size;
    short w, h, colours, depth;
    u16 pal[1];
} PICTURE;
typedef struct {
    short tpage, clut, x, y, depth, f0A, f0C, f0E;
} TEXTURE;
extern PICTURE *gSlides[];
extern short D_800B0C1A;
extern TEXTURE gTextures[];
int UploadFadedPalette(int, int, int, int, int, int, void *);
u16 GetTPage(int, int, int, int);
void LoadImage(RECT *, void *);

/* puts background picture N into video memory */
void LoadSlide(int n) {
    u16 pal[0x184];
    RECT r;
    PICTURE *p;
    short w, h, colours;
    int i;
    u32 x;

    x = 0x300;
    i = 12;
    p = gSlides[n];
    w = p->w;
    h = p->h;
    colours = p->colours;
    D_800B0C1A = 0;
    UploadFadedPalette(x, 0xE6, 0, 0x38, 0x38, 0x38, p->pal);
    r.x = gTextures[i].x;
    r.y = 0;
    r.w = w;
    r.h = h;
    if (p->depth == 0) {
        gTextures[i].depth = 0;
        gTextures[i].tpage = GetTPage(0, 0, gTextures[i].x, gTextures[i].y);
        r.w = r.w / 4;
    } else if (p->depth == 1) {
        r.w = w / 2;
        gTextures[i].depth = 1;
        gTextures[i].tpage = GetTPage(1, 0, gTextures[i].x, gTextures[i].y);
    }
    gTextures[i].clut = (x >> 4) | (0xE6 << 6);
    LoadImage(&r, p->pal + colours / 2);
}
