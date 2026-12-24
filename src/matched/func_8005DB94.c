#include "names.h"
typedef struct { char d[256]; } Pal;
void memset(void *, int, int);
void UpdateCameraZone(void);
int D_800B0AC0;
int D_800B0F38;
int D_800B0F70[2];
extern Pal D_800C1AC8[];

void ResetCameraZones(int on) {
    if (on == 0) {
        memset(&D_800C1AC8[0], 0xFF, sizeof(Pal));
        memset(&D_800C1AC8[1], 0xFF, sizeof(Pal));
        D_800B0AC0 = -1;
        return;
    }
    D_800B0F70[0] = -1;
    D_800B0F70[1] = -1;
    D_800B0F38 = 1;
    UpdateCameraZone();
    D_800B0AC0 = 0;
}
