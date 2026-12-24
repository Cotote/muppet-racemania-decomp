#include "names.h"
void PlaySound(int, int, int, int);
void GetMenuSize(void);
signed char D_800B0798;
extern signed char D_800B07CE;
short D_800B07FA;
short D_800B07FC;
extern short D_800B0BD0;
short D_800B0D34;
extern short gMode;
extern unsigned char gMenuCursor;
extern short D_800B0E78;
extern short D_800B0E8A;
extern short D_800B0EA2;
extern int gCourse;
extern unsigned char D_800E0C00[];
extern unsigned char D_800E1B20[];
extern unsigned char D_800E37D8[];

void MenuColumnInput(void) {
    short old;

    if (D_800B0798 != 0) {
        D_800B07CE = 0;
    } else {
        old = D_800B07FA;
        D_800B07FC = (signed char)gMenuCursor;
        D_800B07FA += D_800B0D34;
        if (D_800B07FA < 0) {
            D_800B07FA = 0;
        } else if (D_800B07FA >= 4) {
            D_800B07FA = 3;
        }
        if (D_800B07FA != old) {
            PlaySound(14, 0x1800, 64, 64);
        }
    }
    if (D_800B07CE == 0) {
        if (D_800B0BD0 != 0) {
            gMenuCursor = D_800E0C00[D_800B0E78];
        } else if (gCourse == 30) {
            gMenuCursor = D_800E1B20[D_800B0E8A];
        } else if (gMode == 0) {
            gMenuCursor = D_800E37D8[D_800B0EA2];
        }
        GetMenuSize();
    }
}
