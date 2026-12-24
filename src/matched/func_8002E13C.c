/* verify-rodata: 0x80020DEC */
#include "common.h"
/* CountObjectPolys - counts the polygons of object `o`'s model by its type (frame byte without flags
 * 0x10/0x80): types 1/4 (+0x40) use the first model (CountModelPolys, and clamp the LOD byte 0x13 to 18),
 * 9/12 the second (byte 0x19); types 2/3 and 10/11 count the part lists of the first/second model.
 * Type 5 returns 0; other types return nothing. Count is an inline copy of CountModelFaces. */
typedef struct { u8 pad0[0x13]; u8 lod1; int *mdl1; u8 pad18; u8 lod2; u8 pad1A[2]; int *mdl2; } Model;
typedef struct { u8 pad[0x14]; Model *model; } Mtx;
typedef struct { u8 pad[0xE]; u8 frame; u8 padF; Mtx *m; } Obj;
extern int CountModelPolys(int *, u32 *);

static inline int Count(int *mdl) {
    int total;
    int n;
    int c;
    int *p;
    int *q;
    total = 0;
    p = mdl;
    n = p[0];
    q = p + 1;
    p = q + (n * 3);
    for (; n > 0; n--) {
        c = *p;
        p++;
        for (; c > 0; c--) {
            total++;
            p += 11;
        }
    }
    return total;
}

int CountObjectPolys(Obj *o) {
    Model *md;
    u32 lod;
    int n;

    md = o->m->model;
    switch (o->frame & 0xFF6F) {
    case 5:
        return 0;
    case 1:
    case 4:
    case 0x41:
    case 0x44:
        n = CountModelPolys(md->mdl1, &lod);
        lod = md->lod1 >> 3;
        if (lod > 18)
            lod = 18;
        md->lod1 = (md->lod1 & 7) + lod * 8;
        return n;
    case 9:
    case 12:
    case 0x49:
    case 0x4C:
        n = CountModelPolys(md->mdl2, &lod);
        lod = md->lod2 >> 3;
        if (lod > 18)
            lod = 18;
        md->lod2 = (md->lod2 & 7) + lod * 8;
        return n;
    case 2:
    case 3:
    case 0x42:
    case 0x43:
        return Count(md->mdl1);
    case 10:
    case 11:
    case 0x4A:
    case 0x4B:
        return Count(md->mdl2);
    }
}
