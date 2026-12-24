/* The four routines that were assembly inside the C part of the game. */
#include "../src/port.h"

void FlipDisplay(void) __asm__(
#ifdef _WIN32
"_"
#endif
"func_80043304");
/* once per screen refresh: if the game has finished a picture, show it and start on the next */
void PSX(80020288, FlipIfReady)(void) {
    if (*(int *)0x800B0A90) { *(int *)0x800B0A90 = 0; FlipDisplay(); }
}
void PSX(80020150, FlipIfReadyBreak)(void) { FlipIfReady(); }

/* fades a light's colour with distance, on the 3D maths chip */
u32 PSX(800203BC, GteDepthCueLight)(u32 rgb, int r, int g, int b) {
    gte_mtc(6, rgb); gte_mtc(8, 0); gte_mtc(9, r); gte_mtc(10, g); gte_mtc(11, b);
    gte_op(0x4A680029);
    return gte_mfc(22);
}

/* unpacks a compressed file (RNC ProPack, method 2) */
#include "../../docs/rnc2_unpack.c"
int PSX(800203F0, RncUnpack)(const u8 *src, u8 *dst) { return rnc2_unpack(src, dst); }
