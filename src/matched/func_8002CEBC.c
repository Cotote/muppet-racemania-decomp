#include "common.h"
/* SetupViewCamera - sets up the camera for this frame from camera `c`: saves the old GTE matrix and
 * position (scratchpad) in D_800D4BC0 / D_800E0180, stores the camera angles, copies its matrix to
 * D_800C3008 and scales the first two rows for a 320x(240 - D_800B07D8) view, then writes the camera
 * position (full and /32) and the scaled matrix to the scratchpad. The angles at 0x800B0F08 are one
 * SVECTOR (that is what keeps their stores before the copies). `rot` is filled but never used. */
typedef struct { short vx, vy, vz, pad; } SVECTOR;
typedef struct { int vx, vy, vz, pad; } VECTOR;
typedef struct {
    MATRIX m;               /* 0x00 */
    u8 pad20[8];
    int x, y, z;            /* 0x28 */
    u8 pad34[0x1C];
    u16 rx, ry, rz;         /* 0x50 */
} Camera;
typedef struct {
    u8 pad0[0x374];
    VECTOR pos;             /* 0x374 */
    u8 pad384[0];
    int px, py, pz;         /* 0x384 */
    int pad390;
    MATRIX m;               /* 0x394 */
} Scratch;
#define SCRATCH ((Scratch *)0x1F800000)
SVECTOR D_800B0F08;
extern short D_800B07D8;
extern MATRIX D_800C3008;
extern MATRIX D_800D4BC0;
extern VECTOR D_800E0180;

void SetupViewCamera(Camera *c) {
    SVECTOR rot;
    int h;
    VECTOR *v = &SCRATCH->pos;

    D_800B0F08.vx = c->rx;
    D_800B0F08.vy = (0x1000 - c->ry) & 0xFFF;
    D_800B0F08.vz = c->rz;
    rot.vx = D_800B0F08.vx & 0xFFF;
    rot.vy = D_800B0F08.vy;
    rot.vz = D_800B0F08.vz & 0xFFF;
    D_800D4BC0 = SCRATCH->m;
    D_800E0180 = *v;
    D_800C3008 = c->m;
    h = 0xF0 - D_800B07D8;
    D_800C3008.m[0][0] = (D_800C3008.m[0][0] << 9) / 320;
    D_800C3008.m[0][1] = (D_800C3008.m[0][1] << 9) / 320;
    D_800C3008.m[0][2] = (D_800C3008.m[0][2] << 9) / 320;
    D_800C3008.m[1][0] = D_800C3008.m[1][0] * h / 240;
    D_800C3008.m[1][1] = D_800C3008.m[1][1] * h / 240;
    D_800C3008.m[1][2] = D_800C3008.m[1][2] * h / 240;
    v->vx = c->x;
    v->vy = c->y;
    v->vz = c->z;
    SCRATCH->px = c->x / 32;
    SCRATCH->py = c->y / 32;
    SCRATCH->pz = c->z / 32;
    SCRATCH->m = D_800C3008;
}
