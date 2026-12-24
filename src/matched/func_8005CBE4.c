#include "names.h"
void memset(void *, int, int);
int D_800B0624;
int D_800B0628;
int D_800B0684;
signed char gViewIndex;
short D_800B0C1A;
signed char gSplitScreen;
extern int D_800B0CB8;
extern char D_800D1C48[];
extern unsigned char D_800D89B0[];
typedef struct { short f0; char pad[58]; } S60;
extern S60 D_800E0C44[];

void ResetViewState(void) {
    int i;
    unsigned char *p;

    memset(D_800D1C48, 0, 0x180);
    memset((void *)0x1F800000, 0, 0x400);
    memset((void *)0x1F800000, 0, 0x400);
    {
        unsigned char c = 0x80;
        for (i = 255, p = &D_800D89B0[255]; i >= 0; i--) {
            *p-- = c;
        }
    }
    D_800B0684 = -1;
    D_800B0C1A = 0;
    D_800B0624 = -0x8000;
    D_800B0628 = -0x8000;
    D_800B0CB8 = 0;
    /* steps a byte offset through the 64 entries, last to first */
    for (i = 63 * sizeof(S60); i >= 0; i -= sizeof(S60)) {
        ((S60 *)((char *)D_800E0C44 + i))->f0 = 0;
    }
    gSplitScreen = 0;
    gViewIndex = 0;
}
