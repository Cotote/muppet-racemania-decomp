#include "names.h"
/* LoadResourcePack - resource-pack loader. Decompresses each chunk of the pack (RncUnpack) into
 * the gWorkBuffer work buffer and dispatches on the chunk type: <0x20 4/8-bit textures + CLUTs
 * uploaded to VRAM (LoadImage/DrawSync, GetTPage) and recorded in gTextures[type], 0x20/0x25/0x28..
 * 16-bit images (gradient colours to D_800ABBA8[]), 0x24/0x58.. 8-bit images with a 256-colour CLUT
 * row taken from the cy counter, 0x21/0x22/0x26/0x30../0x101/0x102/0x103 tables of pointers into the
 * buffer; stops at an FF FF FF FF chunk (or after one chunk in streaming mode).
 *
 * verify.py: EXACT LoadResourcePack: all 6768 bytes identical at 0x800441D8
 *
 * Notes: the loop-entry setup uses one int temp for 0x280/0x100/D_800B0CF8 (forces all three into
 * $v0, so sched2 can't reorder the stores); the 0x24/0x58 blocks copy the counter with `y = cy--`
 * (the cy-- breaks cse's y==cy equivalence, keeping y in s0 and D_800B0D74's sign-extension separate)
 * and set `type` first so the late cy store wins sched1's tie-break.
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;

typedef struct { short x, y, w, h; } RECT;

typedef struct { u16 tpage; u16 clut; short x; short y; short mode; short pad[3]; } TexEnt;
typedef struct { int w, h, unk8, r0, g0, b0, r1, g1, b1, x, y; } Grad;
typedef struct { u8 r, g, b, pad3; short pad4; u16 flags; int pad8; } Col12;
typedef struct { u8 r, g, b, a; } Col4;

typedef struct { int type; u16 w, h; short n, mode; u16 data[1]; } TexHdr;      /* < 0x20, 0x58.. */
typedef struct { int type; int w; int h; int unkC; short data[1]; } ImgHdr;      /* 0x20, 0x25, 0x28.. */
typedef struct { int type; int unk4; u16 w, h; short n, mode; u8 data[1]; } Tex8Hdr; /* 0x24 */
typedef struct { int type; short idx; short f6; int pad8; int padC; short f10; short pad12; short f14; short f16; short f18; u16 f1A; } ObjHdr;
typedef struct { int type; short idx; short pad6; u8 data[1]; } IdxHdr;

void RncUnpack(u8 *, void *);
void ShrinkImage(void *, short, short, short);
void UploadFadedPalette(short, int, int, short, short, short, void *);
void UploadSoftPalette(short, int, int, void *);
int GetFileSize(int);
void LoadFile(int, void *);
void DrawSync(int);
void LoadImage(RECT *, void *);
u16 GetTPage(int, int, int, int);
void SetDrawMode(void *, int, int, short, RECT *);

extern Grad D_800ABBA8[2];
extern Col12 D_800ACB34[];
extern void *D_800B0664;
extern void *D_800B0B30;
extern int gCourse;
extern void *D_800BBB20[];
extern void *D_800CB680[];
extern void *gLevelSections;
extern void *gSlides[];
extern void *D_800D4BA0[];
extern u8 D_800D89B0[];
extern void *D_800D8D08[];
extern ObjHdr *D_800D8E08[];
extern void *D_800D8E90[];
extern void *D_800DDD70[];
extern TexEnt gTextures[];
extern short D_800E00D0[];
extern u8 gHeapArea[];
extern u8 D_801AEDE0[];
extern u8 D_801AF070[];
extern u8 D_801D6D44[];

u8 D_800B0638;
u8 *D_800B0A7C;
short D_800B0ACC;
u8 *gWorkBuffer;
short D_800B0C1A[1];
short D_800B0C9A[1];
int D_800B0CF8;
int D_800B0D74;
u8 *D_800B0D84;
int D_800B0E20;
int D_800B0FA0;

#define th ((TexHdr *)hdr)
#define ih ((ImgHdr *)hdr)
#define t8 ((Tex8Hdr *)hdr)
#define PAL ((u8 *)th->data)
#define BE32(p) (((p)[0] << 24) + ((p)[1] << 16) + ((p)[2] << 8) + (p)[3])
#define C5(c) (((c) & 0x1F) * 0xFF / 31)

void LoadResourcePack(int arg0) {
    RECT rect;
    RECT rect2;
    u8 *p;
    u8 *dst;
    u8 *hdr;
    int type;
    int i;
    u16 w, h;
    short n, mode;
    short cy;
    int done;
    short cx;
    short y2;
    short y;
    u8 *buf;

    cx = 0x300;
    if (!(D_800B0CF8 & 0x800) || D_800B0D84 == 0) {
        buf = D_801AEDE0 - ((GetFileSize(arg0) + 3) & 0xFFFFFC);
        LoadFile(arg0, buf);
        p = buf;
        D_800B0E20 = 0x80000000;
        D_800B0ACC = 0;
        D_800B0C1A[0] = 0;
        for (i = 0; i < 8; i++) {
            D_800D4BA0[i] = 0;
            D_800DDD70[i] = 0;
        }
        for (i = 0; i < 0x41; i++) {
            D_800BBB20[i] = 0;
            D_800CB680[i] = 0;
        }
        for (i = 0; i < 0x100; i += 4) {
            D_800D89B0[i] = 0x80;
            D_800D89B0[i + 1] = 0x80;
            D_800D89B0[i + 2] = 0x80;
            D_800D89B0[i + 3] = 0x80;
        }
    } else if (D_800B0638 == 0) {
        p = gHeapArea;
    } else {
        p = &gHeapArea[D_800B0FA0];
    }
    {
        int t;
        t = 0x280;
        rect2.x = t;
        t = 0x100;
        rect2.y = t;
        cy = 0xFF;
        rect.x = 0;
        rect.y = 0;
        t = D_800B0CF8;
        if ((t & 0x800) && D_800B0D84 != 0) {
            p = D_800B0D84;
        }
    }
    done = 0;
    dst = gWorkBuffer;
    while (!(p[0] == 0xFF && p[1] == 0xFF && p[2] == 0xFF && p[3] == 0xFF)) {
        if (done) break;
        RncUnpack(p, dst);
        type = *(int *)dst;
        hdr = dst;
        if (type < 0x20) {
            w = th->w;
            h = th->h;
            n = th->n;
            mode = th->mode;
            if (type < 5 && type != 4 && gCourse != 0x1E) {
                ShrinkImage(&th->data[n / 2], w, h, mode);
            }
            if (type == 0xD) {
                UploadFadedPalette(cx, 0xC0, 0, 0x38, 0x38, 0x38, th->data);
            } else if (type < 6) {
                UploadFadedPalette(cx, type + 0xC1, 0, 0, 0x38, 0, th->data);
                UploadFadedPalette(cx, type + 0xC7, 0, 0, 0x38, 0, th->data);
                if (D_800ACB34[gCourse].flags & 0x10) {
                    UploadSoftPalette(cx, type + 0xCD, 0x80, th->data);
                    UploadSoftPalette(cx, type + 0xD3, 0xE0, th->data);
                } else {
                    UploadFadedPalette(cx, type + 0xCD, 0x40, D_800ACB34[gCourse].r, D_800ACB34[gCourse].g, D_800ACB34[gCourse].b, th->data);
                    UploadFadedPalette(cx, type + 0xD3, 0x80, D_800ACB34[gCourse].r, D_800ACB34[gCourse].g, D_800ACB34[gCourse].b, th->data);
                    UploadFadedPalette(cx, type + 0xD9, 0xC0, D_800ACB34[gCourse].r, D_800ACB34[gCourse].g, D_800ACB34[gCourse].b, th->data);
                }
            } else {
                UploadFadedPalette(cx, cy--, 0, 0x38, 0x38, 0x38, th->data);
            }
            gTextures[type].x = rect.x;
            gTextures[type].y = rect.y;
            if (type == 0xD || type == 0xE) {
                gTextures[type].x = 0x3C0;
                if (type == 0xD) {
                    gTextures[0xD].y = 0x100;
                }
            }
            if (type < 7) {
                gTextures[type].clut = ((type + 0xC1) << 6) | ((cx >> 4) & 0x3F);
            } else {
                gTextures[type].clut = ((cy + 1) << 6) | ((cx >> 4) & 0x3F);
            }
            if (rect.x >= 0x2C1 && (short)h >= 0xC1) {
                h = 0xC0;
            }
            rect.w = w;
            rect.h = h;
            if ((mode & 3) == 0) {
                gTextures[type].mode = 0;
                gTextures[type].tpage = GetTPage(0, 0, gTextures[type].x, gTextures[type].y);
                rect.w /= 4;
            } else if ((mode & 3) == 1) {
                gTextures[type].mode = 1;
                gTextures[type].tpage = GetTPage(1, 0, gTextures[type].x, gTextures[type].y);
                rect.w /= 2;
            }
            if (type == 0xD || type == 0xE) {
                h = rect.x;
                w = rect.y;
                rect.x = 0x3C0;
                if (type != 0xD) {
                    rect.h = 0x80;
                } else {
                    rect.y = 0x100;
                }
                LoadImage(&rect, &th->data[n / 2]);
                DrawSync(0);
                rect.x = h;
                rect.y = w;
            } else {
                if (rect.x >= 0x300) {
                    rect.h = 0xC0;
                }
                LoadImage(&rect, &th->data[n / 2]);
                DrawSync(0);
                rect.x = (rect.x + rect.w + 0x3F) & ~0x3F;
            }
        }
        if (type == 0x20) {
            D_800B0C1A[0] = 1;
            if (D_800B0CF8 & 0x400) {
                rect2.w = ih->w;
                rect2.h = ih->h;
                D_800ABBA8[0].w = rect2.w;
                D_800ABBA8[0].x = rect2.x;
                D_800ABBA8[0].y = rect2.y;
                D_800ABBA8[0].h = rect2.h;
                D_800ABBA8[0].unk8 = ih->unkC;
                D_800ABBA8[0].r0 = C5(ih->data[0]);
                D_800ABBA8[0].g0 = C5(ih->data[0] / 32);
                D_800ABBA8[0].b0 = C5(ih->data[0] / 1024);
                D_800ABBA8[0].r1 = C5((ih->data + rect2.w * rect2.h)[-1]);
                D_800ABBA8[0].g1 = C5((ih->data + rect2.w * rect2.h)[-1] / 32);
                D_800ABBA8[0].b1 = C5((ih->data + rect2.w * rect2.h)[-1] / 1024);
                LoadImage(&rect2, ih->data);
                DrawSync(0);
                rect2.x += rect2.w;
            } else {
                rect.w = ih->w;
                rect.h = ih->h;
                D_800ABBA8[0].w = rect.w;
                D_800ABBA8[0].x = rect.x;
                D_800ABBA8[0].y = rect.y;
                D_800ABBA8[0].h = rect.h;
                D_800ABBA8[0].unk8 = ih->unkC;
                D_800ABBA8[0].r0 = C5(ih->data[0]);
                D_800ABBA8[0].g0 = C5(ih->data[0] / 32);
                D_800ABBA8[0].b0 = C5(ih->data[0] / 1024);
                D_800ABBA8[0].r1 = C5((ih->data + rect.w * rect.h)[-1]);
                D_800ABBA8[0].g1 = C5((ih->data + rect.w * rect.h)[-1] / 32);
                D_800ABBA8[0].b1 = C5((ih->data + rect.w * rect.h)[-1] / 1024);
                LoadImage(&rect, ih->data);
                DrawSync(0);
                rect.x += rect.w;
            }
        }
        if (type == 0x24) {
            type = 0xC;
            y = cy--;
            w = t8->w;
            h = t8->h;
            n = t8->n;
            mode = t8->mode;
            UploadFadedPalette(cx, y, 0, 0x38, 0x38, 0x38, t8->data);
            D_800B0C1A[0] = 2;
            D_800ABBA8[0].w = (short)w;
            D_800ABBA8[0].h = (short)h;
            D_800ABBA8[0].unk8 = t8->unk4;
            D_800ABBA8[0].r0 = t8->data[t8->data[n / 2 * 2] * 3];
            D_800ABBA8[0].g0 = t8->data[t8->data[n / 2 * 2] * 3 + 1];
            D_800ABBA8[0].b0 = t8->data[t8->data[n / 2 * 2] * 3 + 2];
            D_800ABBA8[0].r1 = t8->data[(t8->data + n / 2 * 2)[(short)w * (short)h - 1] * 3];
            D_800ABBA8[0].g1 = t8->data[(t8->data + n / 2 * 2)[(short)w * (short)h - 1] * 3 + 1];
            D_800ABBA8[0].b1 = t8->data[(t8->data + n / 2 * 2)[(short)w * (short)h - 1] * 3 + 2];
            gTextures[0xC].x = rect.x;
            gTextures[0xC].y = rect.y;
            gTextures[0xC].clut = ((cy + 1) << 6) | ((cx >> 4) & 0x3F);
            if (rect.x >= 0x2C1 && (short)h >= 0xC1) {
                h = 0xC0;
            }
            rect.w = w;
            rect.h = h;
            if ((mode & 3) == 0) {
                gTextures[type].mode = 0;
                gTextures[type].tpage = GetTPage(0, 0, rect.x, rect.y);
                rect.w /= 4;
            } else if ((mode & 3) == 1) {
                gTextures[type].mode = 1;
                gTextures[type].tpage = GetTPage(1, 0, rect.x, rect.y);
                rect.w /= 2;
            }
            if (rect.x >= 0x300) {
                rect.h = 0xC0;
            }
            LoadImage(&rect, &t8->data[n / 2 * 2]);
            DrawSync(0);
            rect.x += rect.w;
        }
        if (type == 0x25) {
            D_800B0C9A[0] = 1;
            rect2.w = ih->w;
            rect2.h = ih->h;
            D_800ABBA8[1].w = rect2.w;
            D_800ABBA8[1].x = rect2.x;
            D_800ABBA8[1].y = rect2.y;
            D_800ABBA8[1].h = rect2.h;
            D_800ABBA8[1].unk8 = ih->unkC;
            D_800ABBA8[1].r0 = C5(ih->data[0]);
            D_800ABBA8[1].g0 = C5(ih->data[0] / 32);
            D_800ABBA8[1].b0 = C5(ih->data[0] / 1024);
            D_800ABBA8[1].r1 = C5((ih->data + rect2.w * rect2.h)[-1]);
            D_800ABBA8[1].g1 = C5((ih->data + rect2.w * rect2.h)[-1] / 32);
            D_800ABBA8[1].b1 = C5((ih->data + rect2.w * rect2.h)[-1] / 1024);
            LoadImage(&rect2, ih->data);
            DrawSync(0);
            rect2.x += rect2.w;
        }
        if (type == 0x21) {
            dst += (BE32(p) + 3) & ~3;
            D_800D8E08[D_800B0ACC] = (ObjHdr *)hdr;
            D_800D8E08[D_800B0ACC]->f10 /= 4;
            D_800D8E08[D_800B0ACC]->f16 = D_800D8E08[D_800B0ACC]->f14 + gTextures[D_800D8E08[D_800B0ACC]->idx].y;
            D_800D8E08[D_800B0ACC]->f14 = D_800D8E08[D_800B0ACC]->f10 + gTextures[D_800D8E08[D_800B0ACC]->idx].x;
            D_800D8E08[D_800B0ACC]->f6 = D_800D8E08[D_800B0ACC]->f1A * (D_800D8E08[D_800B0ACC]->f18 / 2);
            D_800D8E08[D_800B0ACC]->f18 /= 4;
            D_800B0ACC++;
        }
        if (type == 0x22) {
            dst += (BE32(p) + 3) & ~3;
            D_800BBB20[((IdxHdr *)hdr)->idx] = ((IdxHdr *)hdr)->data;
            D_800CB680[((IdxHdr *)hdr)->idx] = 0;
        }
        if (type == 0x26) {
            dst += (BE32(p) + 3) & ~3;
            D_800CB680[((IdxHdr *)hdr)->idx] = ((IdxHdr *)hdr)->data;
            D_800BBB20[((IdxHdr *)hdr)->idx] = 0;
        }
        if ((u32)(type - 0x28) < 8) {
            D_800D4BA0[type - 0x28] = hdr;
            dst += (BE32(p) + 3) & ~3;
            if (D_800B0C1A[0] == 0) {
                D_800B0C1A[0] = 1;
                rect2.w = ih->w;
                rect2.h = ih->h;
                D_800ABBA8[0].w = rect2.w;
                D_800ABBA8[0].x = rect2.x;
                D_800ABBA8[0].y = rect2.y;
                D_800ABBA8[0].h = rect2.h;
                D_800ABBA8[0].unk8 = ih->unkC;
                D_800ABBA8[0].r0 = C5(ih->data[0]);
                D_800ABBA8[0].g0 = C5(ih->data[0] / 32);
                D_800ABBA8[0].b0 = C5(ih->data[0] / 1024);
                D_800ABBA8[0].r1 = C5((ih->data + rect2.w * rect2.h)[-1]);
                D_800ABBA8[0].g1 = C5((ih->data + rect2.w * rect2.h)[-1] / 32);
                D_800ABBA8[0].b1 = C5((ih->data + rect2.w * rect2.h)[-1] / 1024);
                LoadImage(&rect2, ih->data);
                DrawSync(0);
                D_800B0D74 = cy;
                cy--;
                rect2.x += 0x140;
            }
        }
        if ((u32)(type - 0x58) < 8) {
            D_800DDD70[type - 0x58] = hdr;
            dst += (BE32(p) + 3) & ~3;
            if (D_800B0C1A[0] == 0) {
                type = 5;
                D_800B0D74 = cy;
                y2 = cy--;
                w = th->w;
                h = th->h;
                n = th->n;
                mode = th->mode;
                UploadFadedPalette(cx, y2, 0, 0x38, 0x38, 0x38, th->data);
                D_800B0C1A[0] = 2;
                D_800ABBA8[0].unk8 = 0;
                D_800ABBA8[0].w = (short)w;
                D_800ABBA8[0].h = (short)h;
                D_800ABBA8[0].x = rect2.x;
                D_800ABBA8[0].y = rect2.y;
                D_800ABBA8[0].r0 = PAL[PAL[n / 2 * 2] * 3];
                D_800ABBA8[0].g0 = PAL[PAL[n / 2 * 2] * 3 + 1];
                D_800ABBA8[0].b0 = PAL[PAL[n / 2 * 2] * 3 + 2];
                D_800ABBA8[0].r1 = PAL[(PAL + n / 2 * 2)[(short)w * (short)h - 1] * 3];
                D_800ABBA8[0].g1 = PAL[(PAL + n / 2 * 2)[(short)w * (short)h - 1] * 3 + 1];
                D_800ABBA8[0].b1 = PAL[(PAL + n / 2 * 2)[(short)w * (short)h - 1] * 3 + 2];
                gTextures[5].x = rect2.x;
                gTextures[5].y = rect2.y;
                gTextures[5].clut = ((cy + 1) << 6) | ((cx >> 4) & 0x3F);
                rect2.w = w;
                rect2.h = h;
                if ((mode & 3) == 0) {
                    gTextures[type].mode = 0;
                    gTextures[type].tpage = GetTPage(0, 0, rect2.x, rect2.y);
                    rect2.w /= 4;
                } else if ((mode & 3) == 1) {
                    gTextures[type].mode = 1;
                    gTextures[type].tpage = GetTPage(1, 0, rect2.x, rect2.y);
                    rect2.w /= 2;
                }
                LoadImage(&rect2, &th->data[n / 2]);
                DrawSync(0);
                rect2.x += 0x140;
            }
        }
        if ((u32)(type - 0x30) < 0x28) {
            gSlides[type - 0x30] = hdr;
            dst += (BE32(p) + 3) & ~3;
        }
        if (type == 0x101) {
            dst += (BE32(p) + 3) & ~3;
            D_800D8E90[((IdxHdr *)hdr)->idx] = ((IdxHdr *)hdr)->data;
        }
        if (type == 0x102) {
            dst += (BE32(p) + 3) & ~3;
            D_800D8D08[((IdxHdr *)hdr)->idx] = ((IdxHdr *)hdr)->data;
        }
        if (type == 0x103) {
            dst += (BE32(p) + 3) & ~3;
            D_800B0B30 = hdr + 4;
        }
        p += 14 + (p[4] << 24) + (p[5] << 16) + (p[6] << 8) + p[7];
        if (D_800B0CF8 & 0x800) {
            D_800B0D84 = p;
            done = 1;
        }
    }
    D_800B0A7C = D_801AEDE0;
    rect.x = 0;
    rect.y = 0;
    rect.w = 0x100;
    rect.h = 0x100;
    gWorkBuffer = dst;
    SetDrawMode(D_801AF070, 1, 1, D_800E00D0[0], &rect);
    SetDrawMode(D_801D6D44, 1, 1, D_800E00D0[0], &rect);
    gLevelSections = &D_800B0664;
}
