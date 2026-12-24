#include "common.h"
#include "libgpu.h"
typedef struct { u32 tag; u32 code[15]; } DR_ENV;
typedef struct {
    char pad0[0x2C4];
    u32 ot2C4;
    char pad2C8[0x18A0 - 0x2C8];
    u32 ot18A0;
    char pad18A4[0x2E80 - 0x18A4];
    u32 ot2E80;
    DR_ENV env[5];
} DrawBuf;
DrawBuf *gDrawBuf;
char *gPrimPtr;

void AddDrawEnvBottom(void) {
    *(DR_ENV *)gPrimPtr = gDrawBuf->env[1];
    addPrim(&gDrawBuf->ot18A0, gPrimPtr);
    gPrimPtr += sizeof(DR_ENV);
}
