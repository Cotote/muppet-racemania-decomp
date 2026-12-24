#include "names.h"
extern int gFlipReady[];
short D_800B0A62;  /* defined in this module ($gp) */
extern char D_800DFEA0[];
extern void VSync(int);
extern void PadInitDirect(char *, char *);
extern void PadStartCom(void);
extern void InitPads(void);
void StartPads(void) {
    gFlipReady[0] = 0;
    VSync(0);
    VSync(0);
    PadInitDirect(D_800DFEA0, D_800DFEA0 + 0x22);
    PadStartCom();
    InitPads();
    VSync(0);
    VSync(0);
    VSync(0);
    VSync(0);
    VSync(0);
    D_800B0A62 = 1;
}
