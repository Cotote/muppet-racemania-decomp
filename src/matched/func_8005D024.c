#include "names.h"
extern int gFlipReady[];
short D_800B0A62;  /* defined in this module ($gp) */
extern void EnterCriticalSection(void);
extern void ExitCriticalSection(void);
extern void VSync(int);
extern void PadStopCom(void);
void StopPads(void) {
    EnterCriticalSection();
    gFlipReady[0] = 0;
    D_800B0A62 = 0;
    ExitCriticalSection();
    VSync(0);
    VSync(0);
    PadStopCom();
    VSync(0);
    VSync(0);
}
