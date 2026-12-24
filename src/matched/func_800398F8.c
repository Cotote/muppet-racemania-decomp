#include "common.h"
/* FlipQuad - reverses the winding of a quad: rotates its 4 vertices/colours (keeping the code bytes)
 * and, for object type 10, rotates the 4 matching indices too. Works through a byte buffer. */
typedef struct { short vx, vy, vz, pad; } SVEC;
typedef struct {
    int c0;             /* 0x00 */
    SVEC v0, v1, v2, v3;/* 0x04 */
    int c1, c2, c3;     /* 0x24 */
} Quad;
typedef struct { short a, b, c, d; } Idx4;
typedef struct { u8 pad[0x36]; s8 type; } Obj;
typedef struct { short w[24]; } Raw;

void FlipQuad(Obj *obj, Quad *q, Idx4 *idx) {
    u8 tmp[48];
    *(Raw *)tmp = *(Raw *)q;
    q->v0 = *(SVEC *)(tmp + 0x1C);
    q->v1 = *(SVEC *)(tmp + 0x04);
    q->v2 = *(SVEC *)(tmp + 0x0C);
    q->v3 = *(SVEC *)(tmp + 0x14);
    *(int *)q = *(int *)(tmp + 0x2C);
    q->v0.pad = ((SVEC *)(tmp + 0x1C))->pad;
    *(int *)((char *)q + 0x24) = *(int *)(tmp + 0x00);
    q->v1.pad = ((SVEC *)(tmp + 0x04))->pad;
    *(int *)((char *)q + 0x2C) = *(int *)(tmp + 0x28);
    q->v3.pad = ((SVEC *)(tmp + 0x14))->pad;
    *(int *)((char *)q + 0x28) = *(int *)(tmp + 0x24);
    q->v2.pad = ((SVEC *)(tmp + 0x0C))->pad;
    ((u8 *)q)[3] = tmp[3];
    ((u8 *)q)[0x2F] = tmp[0x2F];
    if (obj->type == 10 && idx->a >= 0) {
        *(Idx4 *)tmp = *idx;
        idx->a = ((Idx4 *)tmp)->d;
        idx->b = ((Idx4 *)tmp)->a;
        idx->c = ((Idx4 *)tmp)->b;
        idx->d = ((Idx4 *)tmp)->c;
    }
}
