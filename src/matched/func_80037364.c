#include "common.h"
/* DrawRacerFlame - builds a 3D quad (the racer's turbo flame/glow sprite) behind racer `p`: width/height
 * grow with p->f468 for the first 32 ticks and shrink over the last 32 of 300; the 4 corners are turned
 * by the racer's matrix (RotateOffset -> gRotated) and the quad is queued with DrawFaces3D. */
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

/* Matching notes: each corner computes z into a variable right after the y store (the target
 * loads p->z and gRotated.z before the colour stores); the last corner keeps the unshifted sum in
 * its own variable zz; w/h are written scale * 50 * t. */
void DrawRacerFlame(Racer *p) {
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
    w = scale * 50 * t / 1024;
    h = scale * 19 * t / 1024;
    RotateOffset(w, -h * 2, 0xC0, &p->m);
    q->p[0].x = (p->x + gRotated.x) >> 5;
    q->p[0].y = (p->y + gRotated.y) >> 5;
    z = (p->z + gRotated.z) >> 5;
    q->c[0].u = 0x40;
    q->c[0].v = 0xAD;
    q->c[0].r = q->c[0].g = q->c[0].b = 0x80;
    q->p[0].z = z;
    RotateOffset(-w, -h * 2, 0xC0, &p->m);
    q->p[1].x = (p->x + gRotated.x) >> 5;
    q->p[1].y = (p->y + gRotated.y) >> 5;
    z = (p->z + gRotated.z) >> 5;
    q->c[1].u = 0x71;
    q->c[1].v = 0xAD;
    q->c[1].r = q->c[1].g = q->c[1].b = 0x80;
    q->p[1].z = z;
    RotateOffset(-w, 0, 0xC0, &p->m);
    q->p[2].x = (p->x + gRotated.x) >> 5;
    q->p[2].y = (p->y + gRotated.y) >> 5;
    z = (p->z + gRotated.z) >> 5;
    q->c[2].u = 0x71;
    q->c[2].v = 0xBF;
    q->c[2].r = q->c[2].g = q->c[2].b = 0x80;
    q->p[2].z = z;
    RotateOffset(w, 0, 0xC0, &p->m);
    q->p[3].x = (p->x + gRotated.x) >> 5;
    q->p[3].y = (p->y + gRotated.y) >> 5;
    zz = p->z + gRotated.z;
    q->c[3].u = 0x40;
    q->c[3].v = 0xBF;
    q->c[3].r = q->c[3].g = q->c[3].b = 0x80;
    q->unk44 = 0x15;
    q->unk46 = 9;
    q->unk48 = 0x60;
    q->unk4A = 0;
    q->unk4B = 1;
    q->p[3].z = zz >> 5;
    DrawFaces3D(q, 1, p->x >> 5, p->y >> 5, p->z >> 5, 0);
}
