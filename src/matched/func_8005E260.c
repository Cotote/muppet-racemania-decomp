#include "names.h"
typedef struct { short x, y, w, h; } RECT;
typedef struct { RECT clip; short ofs[2]; RECT tw; unsigned short tpage; unsigned char dtd, dfe, isbg, r0, g0, b0; int dr_env[16]; } DRAWENV;
void LoadFile(void *, void *);
void func_800E85D0(void);
void SetDefDispEnv(DRAWENV *, int, int, int, int);
extern char D_80022670[];
int D_800B0B48;
int D_800B0B50;
char *gWorkBuffer;
extern char D_800E3DD8[];
extern char D_80103DE0[];
extern DRAWENV D_801AF050;
extern DRAWENV D_801D6D24;

void InitScreenOffset(int x, int y) {
    D_800B0B48 = x;
    D_800B0B50 = y;
    D_801AF050.ofs[0] = x;
    D_801D6D24.ofs[0] = x;
    D_801AF050.ofs[1] = y;
    D_801D6D24.ofs[1] = y;
}

void RunOverlay5E290(void) {
    LoadFile(D_80022670, D_800E3DD8);
    gWorkBuffer = D_80103DE0;
    func_800E85D0();
}

void SetScreenOffset(int top) {
    int y = top + 256;

    SetDefDispEnv(&D_801AF050, 0, y, 512, 240);
    SetDefDispEnv(&D_801D6D24, 512, y, 512, 240);
    D_801AF050.tw.y = 240 - top * 2;
    D_801D6D24.tw.y = 240 - top * 2;
    D_801AF050.ofs[0] = D_800B0B48;
    D_801D6D24.ofs[0] = D_800B0B48;
    D_801AF050.ofs[1] = D_800B0B50 + top;
    D_801D6D24.ofs[1] = D_800B0B50 + top;
}
