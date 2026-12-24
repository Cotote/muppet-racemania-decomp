#include "common.h"
/* Notes: the frame ghost needs the for loop's own i = 0; e = &base[i]; End() ends with `p += 4; return (int)p;`. */
/* RegisterTextures - registers the textures of a loaded texture file (*pp points into it) starting at
 * texture slot `k`: copies each entry's rectangle/clut/sizes, its pixel data pointer, type (9 = font: also
 * stores its 8-byte info in D_800B0F80 and becomes type 12), counts its 0x34/0x3C primitive blocks,
 * applies the depth/semi-transparency type bits; ids >= 256 are data blocks linked through D_800D78A8.
 * Returns the number of textures added. */
typedef struct { short a, b, c, d; } Pair;
typedef struct { int x, y, w, h; } Rect;
typedef struct {
    Rect r;                 /* 0x00 */
    u8 pad10[0x10];
    u8 *data;               /* 0x20 */
    short nprims;           /* 0x24 */
    short pad26;
    u16 f28, f2A, f2C;      /* 0x28 */
    u8 pad2E[8];
    s8 type;                /* 0x36 */
    u8 pad37[0x35];
} Tex;                      /* 0x6C */
typedef struct {
    int n;                  /* 0x00 (first entry only: count) */
    int size;               /* 0x04 in shorts */
    Rect r;                 /* 0x08 (r.h = id) */
    u8 pad18[6];
    short depth;            /* 0x1E */
    u8 pad20[0x10];
    Pair info;              /* 0x30 */
    u8 pad38[6];
    u16 f3E;
    u8 pad40[6];
    u16 f46;
    u16 pad48;
    u16 flags;              /* 0x4A */
} Ent;                      /* 0x4C */
extern Tex gModelParts[];
extern Pair D_800B0F80;
extern int D_800D78A8[];

static inline int Count(u8 *p) {
    int n = 0;
    while (p[3] != 0) {
        switch (p[3] & 0x7C) {
        case 0x34:
            p += 0x24;
            n++;
            break;
        case 0x3C:
            p += 0x30;
            n++;
            break;
        }
    }
    return n;
}

static inline int End(u8 *p) {
    while (p[3] != 0) {
        switch (p[3] & 0x7C) {
        case 0x34:
            p = p + 0x24;
            break;
        case 0x3C:
            p = p + 0x30;
            break;
        }
    }
    p += 4;
    return (int)p;
}

int RegisterTextures(int k, short **pp) {
    int *hdr;
    Ent *base;
    Ent *e;
    int i;
    int added;
    int n;
    u8 *p;
    int *q;

    hdr = (int *)*pp;
    base = (Ent *)((short *)hdr + hdr[0]);
    *pp = (short *)(hdr + 1);
    D_800D78A8[0x1F] = 0;
    D_800D78A8[5] = 0;
    added = 0;
    for (i = 0; i < base->n; i++) {
        e = &base[i];
        {
            if (e->r.h < 0x100) {
                gModelParts[k].r = e->r;
                gModelParts[k].data = (u8 *)*pp;
                gModelParts[k].f28 = e->info.d;
                gModelParts[k].f2A = e->f46;
                gModelParts[k].f2C = e->f3E;
                gModelParts[k].type = e->r.h;
                added++;
                if (gModelParts[k].type == 9) {
                    D_800B0F80 = e->info;
                    gModelParts[k].type = 12;
                } else {
                    gModelParts[k].nprims = Count(gModelParts[k].data);
                }
                if (e->depth != 0) {
                    if (e->depth == 1)
                        gModelParts[k].type += 4;
                    else
                        gModelParts[k].type += 8;
                    gModelParts[k].r.h = End(gModelParts[k].data);
                }
                if (e->flags & 0x40)
                    gModelParts[k].type += 2;
                k++;
            } else {
                q = (int *)*pp;
                if (*q == 0x12345678) {
                    *q = D_800D78A8[e->r.h - 0x100];
                    D_800D78A8[e->r.h - 0x100] = (int)(*pp + 2);
                } else {
                    D_800D78A8[e->r.h - 0x100] = (int)q;
                }
            }
            *pp += e->size;
        }
    }
    return added;
}
