#include "common.h"
/* LoadSelectAssets - loads all character and kart assets for the select screen: clears the slot tables and
 * sound-bank state, loads each listed character (LoadCharacter) and kart (LoadVehicle), then records
 * the totals. */
extern u8 D_800C3028[];
extern u8 D_800D1560[];
extern short D_800B0AFC, D_800B0AE6, D_800B0F36;
extern u8 gModelParts[];
extern int gModelGroups[], D_800D8E90[], D_800D8D08[];
extern s8 D_800AD28C[];
extern s8 D_800AD2A5[];
extern int D_800B0F58;
short D_800B0B38;
short D_800B0C88;
short D_800B0D30;
short D_800B0ED4;
short D_800B0F54;
short D_800B0F78;
extern void HeapInit(void);
extern void memset(u8 *, int, int);
extern void LoadCharacter(short, short *, int *, int);
extern void LoadVehicle(short, short *, int *, int);
extern void StepLoadingBar(void);

void LoadSelectAssets(int *a, int b) {
    short n;
    short i;
    for (n = 0; n < 48; n++)
        D_800C3028[n] = 0xFF;
    for (n = 0; n < 48; n++)
        D_800D1560[n] = 0xFF;
    HeapInit();
    D_800B0AFC = 0;
    D_800B0AE6 = 0;
    D_800B0F36 = 0;
    memset(gModelParts, 0, 0x5460);
    for (n = 0; n < 64; n++) {
        gModelGroups[n] = 0;
        D_800D8E90[n] = 0;
        D_800D8D08[n] = 0;
    }
    n = 0;
    D_800B0ED4 = 0;
    D_800B0F54 = 0;
    for (i = 0; i < 25; i++) {
        if (D_800AD28C[i] != -1) {
            LoadCharacter(D_800AD28C[i], &n, a, b);
            StepLoadingBar();
        }
    }
    for (i = 0; i < 25; i++) {
        if (D_800AD2A5[i] != -1) {
            LoadVehicle(D_800AD2A5[i], &n, a, b);
            StepLoadingBar();
        }
    }
    D_800B0D30 = n;
    if (*a > 200)
        D_800B0F58 = 1;
    D_800B0B38 = D_800B0AFC;
    D_800B0F78 = D_800B0F36;
    D_800B0C88 = *a;
}
