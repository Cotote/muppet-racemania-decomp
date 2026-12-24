#include "common.h"
/* DrawFlashes - draws the 32 effect quads of the ring gFlashes (sparks/flashes, see SpawnFlash)
 * that are within 0x40000 of the camera: puts the effect's position (in camera space, /0x20000) into
 * the GTE translation, scales its 4 corners by f2E/128, and draws it through DrawQuad3D either as
 * one quad or (flag 0x80) split into 4 quads around the centre, each showing the whole texture. */
typedef struct { short vx, vy, vz, pad; } SVECTOR;
typedef struct { int vx, vy, vz, pad; } VECTOR;
typedef struct { u8 u, v; } UV;
typedef struct {
    int x, y, z;                /* 0x00 */
    short c[4][3];              /* 0x0C */
    u8 u, v, w, h;              /* 0x24 */
    short tpage;                /* 0x28 */
    short fade;                 /* 0x2A */
    u8 tex, clut, scale, flags; /* 0x2C */
    u8 pad30[4];
} Fx;
typedef struct {
    int x, y, z;
    u8 pad0C[0x20 - 0xC];
    MATRIX m;               /* 0x20 */
} Cam;
extern Fx gFlashes[];
extern char *gPrimPtr;
extern char *gPrimEnd;
extern void TransMatrix(MATRIX *, VECTOR *);
extern void SetTransMatrix(MATRIX *);
extern void DrawQuad3D(SVECTOR *, SVECTOR *, SVECTOR *, SVECTOR *, UV *, UV *, UV *, UV *, Fx *);

void DrawFlashes(void) {
    VECTOR t;
    SVECTOR rot;
    SVECTOR v[9];
    SVECTOR w[5];           /* unused leftovers; only w[2].vz/pad are cleared */
    UV uv[9];
    short i;
    Fx *f;
    Cam *cam;
    int dx, dy, dz;
    u8 u0, v0, u1, v1;

    cam = (Cam *)0x1F800374;
    f = gFlashes;
    i = 0;
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    w[2].vz = 0;
    w[2].pad = 0;
    do {
        if (f->fade != 0) {
            dx = f->x - cam->x;
            if ((u32)(dx + 0x40000) <= 0x80000) {
                dz = f->z - cam->z;
                if ((u32)(dz + 0x40000) <= 0x80000) {
                    dy = f->y - cam->y;
                    if ((u32)(dy + 0x40000) <= 0x80000) {
                        t.vx = (dx * cam->m.m[0][0] + dy * cam->m.m[0][1] + dz * cam->m.m[0][2]) / 0x20000;
                        t.vy = (dx * cam->m.m[1][0] + dy * cam->m.m[1][1] + dz * cam->m.m[1][2]) / 0x20000;
                        t.vz = (dx * cam->m.m[2][0] + dy * cam->m.m[2][1] + dz * cam->m.m[2][2]) / 0x20000;
                        TransMatrix(&cam->m, &t);
                        SetTransMatrix(&cam->m);
                        v[0].vx = f->c[0][0] * f->scale / 128;
                        v[0].vy = f->c[0][1] * f->scale / 128;
                        v[0].vz = f->c[0][2] * f->scale / 128;
                        v[1].vx = f->c[1][0] * f->scale / 128;
                        v[1].vy = f->c[1][1] * f->scale / 128;
                        v[1].vz = f->c[1][2] * f->scale / 128;
                        v[2].vx = f->c[2][0] * f->scale / 128;
                        v[2].vy = f->c[2][1] * f->scale / 128;
                        v[2].vz = f->c[2][2] * f->scale / 128;
                        v[3].vx = f->c[3][0] * f->scale / 128;
                        v[3].vy = f->c[3][1] * f->scale / 128;
                        v[3].vz = f->c[3][2] * f->scale / 128;
                        if (f->flags & 0x80) {
                            v[4].vx = (v[0].vx + v[1].vx) / 2;
                            v[4].vy = (v[0].vy + v[1].vy) / 2;
                            v[4].vz = (v[0].vz + v[1].vz) / 2;
                            v[5].vx = (v[1].vx + v[2].vx) / 2;
                            v[5].vy = (v[1].vy + v[2].vy) / 2;
                            v[5].vz = (v[1].vz + v[2].vz) / 2;
                            v[6].vx = (v[2].vx + v[3].vx) / 2;
                            v[6].vy = (v[2].vy + v[3].vy) / 2;
                            v[6].vz = (v[2].vz + v[3].vz) / 2;
                            v[7].vx = (v[3].vx + v[0].vx) / 2;
                            v[7].vy = (v[3].vy + v[0].vy) / 2;
                            v[7].vz = (v[3].vz + v[0].vz) / 2;
                            v[8].vx = (v[0].vx + v[2].vx) / 2;
                            v[8].vy = (v[0].vy + v[2].vy) / 2;
                            v[8].vz = (v[0].vz + v[2].vz) / 2;
                            u0 = f->u;
                            v0 = f->v;
                            u1 = (u8)(f->u - 1) + f->w;
                            v1 = (u8)(f->v - 1) + f->h;
                            if (gPrimPtr + 0xD0 < gPrimEnd) {
                                uv[0].u = u0; uv[0].v = v0;
                                uv[4].u = u1; uv[4].v = v0;
                                uv[8].u = u1; uv[8].v = v1;
                                uv[7].u = u0; uv[7].v = v1;
                                DrawQuad3D(&v[0], &v[4], &v[7], &v[8], &uv[0], &uv[4], &uv[7], &uv[8], f);
                                uv[4].u = u1; uv[4].v = v0;
                                uv[1].u = u0; uv[1].v = v0;
                                uv[5].u = u0; uv[5].v = v1;
                                uv[8].u = u1; uv[8].v = v1;
                                DrawQuad3D(&v[4], &v[1], &v[8], &v[5], &uv[4], &uv[1], &uv[8], &uv[5], f);
                                uv[8].u = u1; uv[8].v = v1;
                                uv[5].u = u0; uv[5].v = v1;
                                uv[2].u = u0; uv[2].v = v0;
                                uv[6].u = u1; uv[6].v = v0;
                                DrawQuad3D(&v[8], &v[5], &v[6], &v[2], &uv[8], &uv[5], &uv[6], &uv[2], f);
                                uv[7].u = u0; uv[7].v = v1;
                                uv[8].u = u1; uv[8].v = v1;
                                uv[6].u = u1; uv[6].v = v0;
                                uv[3].u = u0; uv[3].v = v0;
                                DrawQuad3D(&v[7], &v[8], &v[3], &v[6], &uv[7], &uv[8], &uv[3], &uv[6], f);
                            }
                        } else if (gPrimPtr + 0x34 < gPrimEnd) {
                            uv[0].u = f->u;
                            uv[0].v = f->v;
                            uv[1].u = (u8)(f->u - 1) + f->w;
                            uv[1].v = f->v;
                            uv[2].u = (u8)(f->u - 1) + f->w;
                            uv[2].v = (u8)(f->v - 1) + f->h;
                            uv[3].u = f->u;
                            uv[3].v = (u8)(f->v - 1) + f->h;
                            DrawQuad3D(&v[0], &v[1], &v[3], &v[2], &uv[0], &uv[1], &uv[3], &uv[2], f);
                        }
                    }
                }
            }
        }
        f++;
    } while (++i < 32);
}
