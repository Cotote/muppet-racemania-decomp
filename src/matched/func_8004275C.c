#include "common.h"
/* InitDisplay - sets up the display: clears the VRAM border strips, builds both double-buffer
 * frames (draw environments for the 3D view and the two split-screen halves, display environment,
 * HUD draw environment and its texture page, cleared ordering table), positions the screen, flips
 * twice to show a clean frame, sets the HUD draw mode and picks the matching packet pools. */
typedef struct { short x, y, w, h; } RECT;
typedef struct {
    RECT clip;              /* 0x00 */
    short ofs[2];           /* 0x08 */
    RECT tw;                /* 0x0C */
    u16 tpage;              /* 0x14 */
    u8 dtd, dfe, isbg;      /* 0x16 */
    u8 r0, g0, b0;          /* 0x19 */
    u8 dr_env[0x40];        /* 0x1C */
} DRAWENV;                  /* 0x5C */
typedef struct { RECT disp; RECT screen; u8 isinter, isrgb24, pad0, pad1; } DISPENV;
typedef struct {
    DRAWENV draw;           /* 0x000 */
    DRAWENV hud;            /* 0x05C */
    u8 pad0B8[0xB8];
    u8 env0[0x40];          /* 0x170 */
    u8 env1[0x40];          /* 0x1B0 */
    u8 pad1F0[0x80];
    DISPENV disp;           /* 0x270 */
    u8 pad284[0xC];
    u8 mode[0x24];          /* 0x290 */
    u8 ot[0x2E80 - 0x2B4];  /* 0x2B4 */
    u8 f2E80[4];            /* 0x2E80 */
    u8 env2[0x40];          /* 0x2E84 */
    u8 env3[0xC0];          /* 0x2EC4 */
    u8 env4[0x40];          /* 0x2F84 */
    u8 rest[0x27CD4 - 0x2FC4];
} DB;
int D_800B0B48, D_800B0B50;
DB *gDrawBuf;
char *gPrimPtr;
char *D_800B0A70;
short D_800B0C9A;
int D_800B0AD0, D_800B0AD4, D_800B0B5C;
char *D_800B0D3C, *D_800B0D54;
extern DB D_801AEDE0[2];
extern short D_800B0B08;
extern short D_800E00D0[];
extern char D_801BFCE0[];
extern char D_801E79B4[];
extern int ClearImage(RECT *, int, int, int);
extern int DrawSync(int);
extern int SetDefDrawEnv(DRAWENV *, int, int, int, int);
extern int SetDrawEnv(void *, DRAWENV *);
extern int SetDefDispEnv(DISPENV *, int, int, int, int);
extern u16 GetTPage(int, int, int, int);
extern int ClearOTagR(void *, int);
extern int VSync(int);
extern int PutDispEnv(DISPENV *);
extern int DrawOTag(void *);
extern int SetDrawMode(void *, int, int, int, RECT *);

static inline void Flip(void) {
    DB *db;

    if (gDrawBuf == &D_801AEDE0[0])
        db = &D_801AEDE0[1];
    else
        db = &D_801AEDE0[0];
    gPrimPtr = (char *)db + 0x2FC4;
    gDrawBuf = db;
    D_800B0A70 = (char *)db + 0x2C4;
    D_800B0B08 = -1;
    PutDispEnv(&db->disp);
    DrawOTag(gDrawBuf->f2E80);
}

void InitDisplay(void) {
    RECT r;
    char *p;

    r.x = 0; r.y = 0x100; r.w = 0x3FF; r.h = 0xFF;
    ClearImage(&r, 0, 0, 0);
    r.x = 0; r.y = 0x1FF; r.w = 0x3FF; r.h = 1;
    ClearImage(&r, 0, 0, 0);
    r.x = 0x3FF; r.y = 0x100; r.w = 1; r.h = 0xFF;
    ClearImage(&r, 0, 0, 0);
    r.x = 0x3FF; r.y = 0x1FF; r.w = 1; r.h = 1;
    ClearImage(&r, 0, 0, 0);
    DrawSync(0);

    SetDefDrawEnv(&D_801AEDE0[0].draw, 0x200, 0x100, 0x200, 0xF0);
    D_801AEDE0[0].draw.isbg = 0;
    D_801AEDE0[0].draw.dfe = 0;
    D_801AEDE0[0].draw.dtd = 1;
    D_801AEDE0[0].draw.r0 = 0x40;
    D_801AEDE0[0].draw.g0 = 0x80;
    D_801AEDE0[0].draw.b0 = 0x80;
    D_801AEDE0[0].draw.clip.w = 0x200;
    D_801AEDE0[0].draw.clip.h = 0x78;
    SetDrawEnv(D_801AEDE0[0].env2, &D_801AEDE0[0].draw);
    D_801AEDE0[0].draw.clip.x = 0x200;
    D_801AEDE0[0].draw.clip.y = 0x178;
    SetDrawEnv(D_801AEDE0[0].env3, &D_801AEDE0[0].draw);
    D_801AEDE0[0].draw.clip.w = 0x200;
    D_801AEDE0[0].draw.clip.h = 0xF0;
    D_801AEDE0[0].draw.clip.x = 0x200;
    D_801AEDE0[0].draw.clip.y = 0x100;
    SetDrawEnv(D_801AEDE0[0].env4, &D_801AEDE0[0].draw);
    SetDefDrawEnv(&D_801AEDE0[0].hud, 0x200, 0, 0x200, 0x100);
    SetDefDispEnv(&D_801AEDE0[0].disp, 0, 0x100, 0x200, 0xF0);
    D_801AEDE0[0].hud.tpage = GetTPage(2, 1, 0x300, 0);
    SetDrawEnv(D_801AEDE0[0].env0, &D_801AEDE0[0].draw);
    SetDrawEnv(D_801AEDE0[0].env1, &D_801AEDE0[0].hud);
    D_801AEDE0[0].draw.isbg = 1;
    ClearOTagR(D_801AEDE0[0].ot, 0xAF4);

    SetDefDrawEnv(&D_801AEDE0[1].draw, 0, 0x100, 0x200, 0xF0);
    D_801AEDE0[1].draw.isbg = 0;
    D_801AEDE0[1].draw.dfe = 0;
    D_801AEDE0[1].draw.dtd = 1;
    D_801AEDE0[1].draw.r0 = 0x40;
    D_801AEDE0[1].draw.g0 = 0x80;
    D_801AEDE0[1].draw.b0 = 0x80;
    D_801AEDE0[1].draw.clip.w = 0x200;
    D_801AEDE0[1].draw.clip.h = 0x78;
    SetDrawEnv(D_801AEDE0[1].env2, &D_801AEDE0[1].draw);
    D_801AEDE0[1].draw.clip.x = 0;
    D_801AEDE0[1].draw.clip.y = 0x178;
    SetDrawEnv(D_801AEDE0[1].env3, &D_801AEDE0[1].draw);
    D_801AEDE0[1].draw.clip.w = 0x200;
    D_801AEDE0[1].draw.clip.h = 0xF0;
    D_801AEDE0[1].draw.clip.x = 0;
    D_801AEDE0[1].draw.clip.y = 0x100;
    SetDrawEnv(D_801AEDE0[1].env4, &D_801AEDE0[1].draw);
    SetDefDispEnv(&D_801AEDE0[1].disp, 0x200, 0x100, 0x200, 0xF0);
    SetDefDrawEnv(&D_801AEDE0[1].hud, 0x200, 0, 0x200, 0x100);
    D_801AEDE0[1].hud.tpage = GetTPage(2, 1, 0x300, 0);
    SetDrawEnv(D_801AEDE0[1].env0, &D_801AEDE0[1].draw);
    SetDrawEnv(D_801AEDE0[1].env1, &D_801AEDE0[1].hud);
    D_801AEDE0[1].draw.isbg = 1;
    ClearOTagR(D_801AEDE0[1].ot, 0xAF4);

    D_801AEDE0[0].disp.screen.h = 0xF0;
    D_801AEDE0[1].disp.screen.h = 0xF0;
    D_801AEDE0[0].disp.screen.x = D_800B0B48;
    D_801AEDE0[1].disp.screen.x = D_800B0B48;
    D_801AEDE0[0].disp.screen.y = D_800B0B50;
    D_801AEDE0[1].disp.screen.y = D_800B0B50;
    VSync(0);
    Flip();
    DrawSync(0);
    VSync(0);
    Flip();
    DrawSync(0);

    r.x = 0; r.y = 0; r.w = 0x100; r.h = 0x100;
    SetDrawMode(D_801AEDE0[0].mode, 1, 1, D_800E00D0[0], &r);
    SetDrawMode(D_801AEDE0[1].mode, 1, 1, D_800E00D0[0], &r);
    D_800B0C9A = 0;
    if (gDrawBuf == &D_801AEDE0[0])
        D_800B0B5C = D_800B0AD0;
    else
        D_800B0B5C = D_800B0AD4;
    if (gDrawBuf == &D_801AEDE0[0]) {
        D_800B0D3C = D_801BFCE0;
        p = D_801E79B4;
    } else {
        D_800B0D3C = D_801E79B4;
        p = D_801BFCE0;
    }
    D_800B0D54 = p;
}
