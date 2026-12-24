#include "common.h"
/* ProjectModelVerts - projects the vertices of two key frames of an object (high and low byte of its frame
 * word 0x2C) to the scratchpad: screen xy to 0x1F800000 / 0x1F800180 and the summed depth to 0x1F800100. */
typedef struct { short vx, vy, vz, pad; } SVECTOR;
typedef struct { u16 n; u16 mtx; SVECTOR v[1]; } Frame;
typedef struct { u8 b[0x6C]; } Mtx6C;
typedef struct { u8 pad[0x2C]; u16 frames; } Obj;
extern Frame *D_800B3978[];
extern Mtx6C D_800BC6A0[];
extern void SetRotMatrix(Mtx6C *);
extern void SetTransMatrix(Mtx6C *);
extern int RotTransPers(SVECTOR *, int *, int *, int *);

void ProjectModelVerts(Obj *o) {
    int p, flag;
    int *sz;
    int *sxy;
    SVECTOR *v;
    int n;
    SetRotMatrix(&D_800BC6A0[(u16)(D_800B3978[(short)o->frames >> 8]->mtx / 100)]);
    SetTransMatrix(&D_800BC6A0[(u16)(D_800B3978[(short)o->frames >> 8]->mtx / 100)]);
    sz = (int *)0x1F800100;
    sxy = (int *)0x1F800000;
    n = D_800B3978[(short)o->frames >> 8]->n + 1;
    v = D_800B3978[(short)o->frames >> 8]->v;
    for (; n > 0; n--) {
        *sz = RotTransPers(v, sxy, &p, &flag);
        sxy++;
        sz++;
        v++;
    }
    SetRotMatrix(&D_800BC6A0[(u16)(D_800B3978[(u8)o->frames]->mtx / 100)]);
    SetTransMatrix(&D_800BC6A0[(u16)(D_800B3978[(u8)o->frames]->mtx / 100)]);
    sz = (int *)0x1F800100;
    sxy = (int *)0x1F800180;
    v = D_800B3978[(u8)o->frames]->v;
    n = D_800B3978[(short)o->frames >> 8]->n + 1;
    for (; n > 0; n--) {
        *sz += RotTransPers(v, sxy, &p, &flag);
        sxy++;
        v++;
        sz++;
    }
}
