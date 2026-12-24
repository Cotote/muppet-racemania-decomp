#include "common.h"
/* InitFrameBuffers - sets up the two 320x240 frame buffers (draw/display environments, ordering tables,
 * draw-mode primitives), clears the screen area, shows two blank frames and points the per-frame
 * globals at the current buffer. (The original is one function; splat split its tail into
 * func_80042FA0/func_80042FA4.)
 * ClearVram - clears all of VRAM (1024x512) in four rectangles; its tail is func_80043068. */
typedef struct { short x, y, w, h; } RECT;
typedef struct {
    u8 draw[0x16];
    u8 dtd, dfe, isbg, r0, g0, b0;      /* 0x16 */
    u8 pad1C[0x254];
    u8 disp[8];                         /* 0x270 */
    short ofsx, ofsy;                   /* 0x278 */
    short pad27C;
    short f27E;
    u8 pad280[0x10];
    u8 mode[0x24];                      /* 0x290 */
    u8 ot[0x10];                        /* 0x2B4 */
    u8 f2C4[0x2BBC];                    /* 0x2C4 */
    u8 f2E80[0x144];                    /* 0x2E80 */
    u8 prims[0x24D10];                  /* 0x2FC4 */
} Screen;                               /* 0x27CD4 */
void ClearImage(RECT *, int, int, int);
void DrawSync(int);
void SetDefDrawEnv(void *, int, int, int, int);
void SetDefDispEnv(void *, int, int, int, int);
void ClearOTagR(void *, int);
void VSync(int);
void PutDispEnv(void *);
void DrawOTag(void *);
void SetDrawMode(void *, int, int, int, RECT *);
extern Screen D_801AEDE0[2];
extern char D_801BFCE0[];
extern char D_801E79B4[];
extern short D_800B0B08;
extern short D_800E00D0[];
u8 *D_800B0A70;
int D_800B0AD0;
int D_800B0AD4;
int D_800B0B48;
int D_800B0B50;
int D_800B0B5C;
short D_800B0C9A;
char *D_800B0D3C;
char *D_800B0D54;
Screen *gDrawBuf;
u8 *gPrimPtr;

void InitFrameBuffers(void) {
    RECT r;
    Screen *p;
    char *q;

    r.x = 0;
    r.y = 0x100;
    r.w = 0x280;
    r.h = 0xFF;
    ClearImage(&r, 0, 0, 0);
    r.x = 0;
    r.y = 0x1FF;
    r.w = 0x280;
    r.h = 1;
    ClearImage(&r, 0, 0, 0);
    DrawSync(0);
    SetDefDrawEnv(&D_801AEDE0[0], 0x140, 0x100, 0x140, 0xF0);
    SetDefDispEnv(D_801AEDE0[0].disp, 0, 0x100, 0x140, 0xF0);
    D_801AEDE0[0].isbg = 1;
    D_801AEDE0[0].dfe = 0;
    D_801AEDE0[0].dtd = 1;
    D_801AEDE0[0].r0 = 0x40;
    D_801AEDE0[0].g0 = 0x80;
    D_801AEDE0[0].b0 = 0x80;
    ClearOTagR(D_801AEDE0[0].ot, 0xAF4);
    SetDefDrawEnv(&D_801AEDE0[1], 0, 0x100, 0x140, 0xF0);
    SetDefDispEnv(D_801AEDE0[1].disp, 0x140, 0x100, 0x140, 0xF0);
    D_801AEDE0[1].isbg = 1;
    D_801AEDE0[1].dfe = 0;
    D_801AEDE0[1].dtd = 1;
    D_801AEDE0[1].r0 = 0x40;
    D_801AEDE0[1].g0 = 0x80;
    D_801AEDE0[1].b0 = 0x80;
    ClearOTagR(D_801AEDE0[1].ot, 0xAF4);
    D_801AEDE0[0].f27E = 0xF0;
    D_801AEDE0[1].f27E = 0xF0;
    D_801AEDE0[0].ofsx = D_800B0B48;
    D_801AEDE0[1].ofsx = D_800B0B48;
    D_801AEDE0[0].ofsy = D_800B0B50;
    D_801AEDE0[1].ofsy = D_800B0B50;

    VSync(0);
    p = &D_801AEDE0[0];
    if (gDrawBuf == p)
        p = &D_801AEDE0[1];
    gPrimPtr = p->prims;
    gDrawBuf = p;
    D_800B0A70 = p->f2C4;
    D_800B0B08 = -1;
    PutDispEnv(p->disp);
    DrawOTag(gDrawBuf->f2E80);
    DrawSync(0);

    VSync(0);
    p = &D_801AEDE0[0];
    if (gDrawBuf == p)
        p = &D_801AEDE0[1];
    gPrimPtr = p->prims;
    gDrawBuf = p;
    D_800B0A70 = p->f2C4;
    D_800B0B08 = -1;
    PutDispEnv(p->disp);
    DrawOTag(gDrawBuf->f2E80);
    DrawSync(0);

    r.x = 0;
    r.y = 0;
    r.w = 0x100;
    r.h = 0x100;
    SetDrawMode(D_801AEDE0[0].mode, 1, 1, D_800E00D0[0], &r);
    SetDrawMode(D_801AEDE0[1].mode, 1, 1, D_800E00D0[0], &r);
    if (gDrawBuf == &D_801AEDE0[0])
        D_800B0B5C = D_800B0AD0;
    else
        D_800B0B5C = D_800B0AD4;
    D_800B0C9A = 0;
    if (gDrawBuf == &D_801AEDE0[0]) {
        D_800B0D3C = D_801BFCE0;
        q = D_801E79B4;
    } else {
        D_800B0D3C = D_801E79B4;
        q = D_801BFCE0;
    }
    D_800B0D54 = q;
}
__asm__(".globl func_80042FA0\nfunc_80042FA0 = func_80042CC4 + 0x2DC");
__asm__(".globl func_80042FA4\nfunc_80042FA4 = func_80042CC4 + 0x2E0");

void ClearVram(void) {
    RECT r;

    r.x = 0;
    r.y = 0;
    r.w = 0x3FF;
    r.h = 0x1FF;
    ClearImage(&r, 0, 0, 0);
    r.x = 0;
    r.y = 0x1FF;
    r.w = 0x3FF;
    r.h = 1;
    ClearImage(&r, 0, 0, 0);
    r.x = 0x3FF;
    r.y = 0;
    r.w = 1;
    r.h = 0x1FF;
    ClearImage(&r, 0, 0, 0);
    r.x = 0x3FF;
    r.y = 0x1FF;
    r.w = 1;
    r.h = 1;
    ClearImage(&r, 0, 0, 0);
    DrawSync(0);
}
__asm__(".globl func_80043068\nfunc_80043068 = func_80043024 + 0x44");
