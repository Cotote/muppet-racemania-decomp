#include "common.h"
/* DrawRacerGlow - like DrawRacerFlame but a smaller glow quad (texture 0x14, 32x48 texels) above racer
 * `p`: size grows/shrinks with p->f468, corners turned by the racer's matrix and queued with
 * DrawFaces3D. Same shape as DrawRacerFlame (z computed right after the y store). */
typedef struct { int x, y, z, pad; } VECTOR;
typedef struct { int x, y, z; } Vec3;
typedef struct { u8 u, v, r, g, b; } QuadVtx;
typedef struct {
    Vec3 p[4];
    QuadVtx c[4];
    short unk44, unk46, unk48;
    u8 unk4A, unk4B;
} Quad;
typedef struct {
    u8 pad0[0x1EC];
    MATRIX m;               /* 0x1EC */
    u8 pad20C[0x118];
    int x, y, z;            /* 0x324 */
    u8 pad330[0x138];
    short f468;             /* 0x468 */
} Racer;
extern Quad D_800C2668;
extern VECTOR gRotated;
extern void RotateOffset(int, int, int, void *);
extern void DrawFaces3D(Quad *, short, int, int, int, int);

void DrawRacerGlow(Racer *p) {
    short t;
    short scale;
    short w, h;
    int z;
    int zz;
    Quad *q = &D_800C2668;

    t = p->f468;
    scale = 0x80;
    if (t >= 32) {
        t = 300 - t;
        if (t > 32)
            t = 32;
    }
    w = scale * 2 * t / 64;
    h = scale * 3 * t / 64;
    RotateOffset(w, -(h * 5) / 4, 0xC0, &p->m);
    q->p[0].x = (p->x + gRotated.x) >> 5;
    q->p[0].y = (p->y + gRotated.y) >> 5;
    z = (p->z + gRotated.z) >> 5;
    q->c[0].u = 0;
    q->c[0].v = 0x80;
    q->c[0].r = q->c[0].g = q->c[0].b = 0x80;
    q->p[0].z = z;
    RotateOffset(-w, -(h * 5) / 4, 0xC0, &p->m);
    q->p[1].x = (p->x + gRotated.x) >> 5;
    q->p[1].y = (p->y + gRotated.y) >> 5;
    z = (p->z + gRotated.z) >> 5;
    q->c[1].u = 0x1F;
    q->c[1].v = 0x80;
    q->c[1].r = q->c[1].g = q->c[1].b = 0x80;
    q->p[1].z = z;
    RotateOffset(-w, h * 3 / 4, 0xC0, &p->m);
    q->p[2].x = (p->x + gRotated.x) >> 5;
    q->p[2].y = (p->y + gRotated.y) >> 5;
    z = (p->z + gRotated.z) >> 5;
    q->c[2].u = 0x1F;
    q->c[2].v = 0xAF;
    q->c[2].r = q->c[2].g = q->c[2].b = 0x80;
    q->p[2].z = z;
    RotateOffset(w, h * 3 / 4, 0xC0, &p->m);
    q->p[3].x = (p->x + gRotated.x) >> 5;
    q->p[3].y = (p->y + gRotated.y) >> 5;
    zz = p->z + gRotated.z;
    q->c[3].u = 0;
    q->c[3].v = 0xAF;
    q->c[3].r = q->c[3].g = q->c[3].b = 0x80;
    q->unk44 = 0x14;
    q->unk46 = 8;
    q->unk48 = 0x60;
    q->unk4A = 0;
    q->unk4B = 1;
    q->p[3].z = zz >> 5;
    DrawFaces3D(q, 1, p->x >> 5, p->y >> 5, p->z >> 5, 0);
}
