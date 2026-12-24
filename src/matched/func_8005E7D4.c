#include "common.h"
#include "libgpu.h"
typedef struct { u32 tag; u32 code[15]; } DR_ENV;
typedef struct { char pad[0x2E80]; u32 ot; DR_ENV env; } DrawBuf;
DrawBuf *gDrawBuf;
char *gPrimPtr;

void AddDrawEnvTop(void) {
    *(DR_ENV *)gPrimPtr = gDrawBuf->env;
    addPrim(&gDrawBuf->ot, gPrimPtr);
    gPrimPtr += sizeof(DR_ENV);
}
