#include "common.h"
#include "libgpu.h"
typedef struct { char pad[0x2C0]; u32 ot; } DrawEnv;
typedef struct { short tpage; char pad[14]; } TexInfo;
void SetDrawMode(void *, int, int, int, void *);
extern char D_800AFED8[];
extern short D_800B0B08;
extern char *gPrimEnd;
extern DrawEnv *gDrawBuf;
extern char *gPrimPtr;
extern TexInfo gTextures[];


void AddDrawMode(void) {
    if (gPrimPtr + 0x34 < gPrimEnd) {
        SetDrawMode(gPrimPtr, 1, 1, gTextures[D_800B0B08].tpage, D_800AFED8);
        addPrim(&gDrawBuf->ot, gPrimPtr);
        gPrimPtr += 12;
    }
}
