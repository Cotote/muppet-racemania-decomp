#include "names.h"
/* LinkFaceEdges - re-links objects' face meshes to shared edge lists (exact purpose unknown).
 * 1) Rebuilds the slot table D_800B3978[] (one edge list per slot) from the linked list at D_800D7924,
 *    adding arg0-1 to the hundreds part of each list's id and tracking the next free slot.
 * 2) For every active object, finds which face edge matches an edge of its slot's list (vertex
 *    coordinates within 1 unit), rotating the face (FlipQuad) so the matching edge comes first;
 *    a reversed match sets unk2A.
 * 3) Reorders each object's faces (and per-face UV records when state == 10) so face i is the one
 *    touching list point i (or i+1 when reversed).
 * Matches byte-for-byte with: GCC 2.7.2 -O2 -G8, maspsx 2.56, GNU as -G0
 *   verify.py: EXACT LinkFaceEdges: all 5188 bytes identical at 0x800384B4
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef signed char s8;

typedef struct { short vx, vy, vz, pad; } SVECTOR;

typedef struct List {
    u16 n;
    u16 id;
    SVECTOR v[1];
} List;

typedef struct {
    u8 pad0[3];
    u8 flag;
    SVECTOR v[4];
    u8 pad24[12];
} Face;

typedef struct { short a, b, c, d; } UV;
typedef struct { short n; short pad; UV e[1]; } UVHdr;

typedef struct {
    u8 pad0[0xC];
    UVHdr *uv;
    u8 pad10[0x10];
    Face *faces;
    u8 pad24[4];
    short unk28;
    short unk2A;
    u16 unk2C;
    u8 pad2E[6];
    u16 unk34;
    s8 state;
    u8 pad37[0x35];
} Obj;

short D_800B0AE6;              /* first active object (index into D_800D3DD0) */
short D_800B0AFC;              /* end of active objects */
short D_800B0F36;              /* first free slot in D_800B3978 */
extern List *D_800B3978[];
extern Obj gModelParts[];
extern short D_800D3DD0[];
extern List *D_800D7924;

extern void FlipQuad(Obj *, Face *, UV *);

int abs(int);
#define ABS(x) abs(x)
#define NEAR(a, b) (ABS((a).vx - (b).vx) < 2 && ABS((a).vy - (b).vy) < 2 && ABS((a).vz - (b).vz) < 2)
#define HI(x) ((short)(x) >> 8)

void LinkFaceEdges(int arg0) {
    int k;
    u16 next;
    Obj *o;
    List *l;
    Face *f;
    Face *match;
    short *uvs;
    UV *uv;
    UV *uvmatch;
    int i;
    short found;

    uvs = 0;
    uv = 0;
    uvmatch = 0;
    for (k = D_800B0F36; k < 0x80; k++) {
        D_800B3978[k] = 0;
    }
    next = D_800B0F36;
    for (l = D_800D7924; l != 0; l = ((List **)l)[-1]) {
        l->id = (l->id / 100 + arg0 - 1) * 100 + l->id % 100;
        if (l->id % 100 + (short)D_800B0F36 >= (short)next) {
            next = D_800B0F36 + (u16)(l->id % 100 + 1);
        }
        if (D_800B3978[l->id % 100 + (short)D_800B0F36] != 0) {
            for (;;) {}
        }
        D_800B3978[l->id % 100 + (short)D_800B0F36] = l;
    }

    for (k = D_800B0AE6; k < D_800B0AFC; k++) {
        o = &gModelParts[D_800D3DD0[k]];
        if (o->state != 9 && o->state != 5) {
            o->state = 2;
        } else {
            uvs = (short *)o->uv;
            o->state++;
            uv = (UV *)(uvs + (uvs[0] * 4 + 2));
            uvs += 2;
        }
        o->unk28 = o->unk2A;
        o->unk2C = ((D_800B0F36 + HI(o->unk2C)) << 8) + (D_800B0F36 + (o->unk2C & 0xFF));
        if (o->unk28 < 2) {
            l = D_800B3978[HI(o->unk2C)];
            if (l != 0) {
                f = o->faces;
                o->unk2A = 0;
                for (; f->flag != 0; f++, uv++) {
                    found = 0;
                    for (i = 0; i < l->n; i++) {
                        if (NEAR(f->v[0], l->v[i]) && NEAR(f->v[1], l->v[i + 1])) {
                            i = l->n;
                            found = i + 1;
                        } else if (NEAR(f->v[1], l->v[i]) && NEAR(f->v[2], l->v[i + 1])) {
                            i = l->n;
                            found = i + 1;
                            FlipQuad(o, f, uv);
                            FlipQuad(o, f, uv);
                            FlipQuad(o, f, uv);
                        } else if (NEAR(f->v[2], l->v[i]) && NEAR(f->v[3], l->v[i + 1])) {
                            i = l->n;
                            found = i + 1;
                            FlipQuad(o, f, uv);
                            FlipQuad(o, f, uv);
                        } else if (NEAR(f->v[3], l->v[i]) && NEAR(f->v[0], l->v[i + 1])) {
                            i = l->n;
                            found = i + 1;
                            FlipQuad(o, f, uv);
                        }
                    }
                    if (found == 0) {
                        for (i = 0; i < l->n; i++) {
                            if (NEAR(f->v[0], l->v[i + 1]) && NEAR(f->v[1], l->v[i])) {
                                i = l->n;
                                found = -(i + 1);
                            } else if (NEAR(f->v[1], l->v[i + 1]) && NEAR(f->v[2], l->v[i])) {
                                i = l->n;
                                found = -(i + 1);
                                FlipQuad(o, f, uv);
                                FlipQuad(o, f, uv);
                                FlipQuad(o, f, uv);
                            } else if (NEAR(f->v[2], l->v[i + 1]) && NEAR(f->v[3], l->v[i])) {
                                i = l->n;
                                found = -(i + 1);
                                FlipQuad(o, f, uv);
                                FlipQuad(o, f, uv);
                            } else if (NEAR(f->v[3], l->v[i + 1]) && NEAR(f->v[0], l->v[i])) {
                                i = l->n;
                                found = -(i + 1);
                                FlipQuad(o, f, uv);
                            }
                        }
                    }
                    if (found < 0) {
                        o->unk2A = 1;
                    }
                }
            }
        } else {
            o->unk2A = 0;
            o->unk34 = D_800B0F36;
        }
    }

    for (k = D_800B0AE6; k < D_800B0AFC; k++) {
        o = &gModelParts[D_800D3DD0[k]];
        if (o->state == 10) {
            uvs = (short *)o->uv;
            uvs += 2;
        }
        if (o->unk28 < 2) {
            l = D_800B3978[HI(o->unk2C)];
            if (o->unk2A == 0) {
                for (i = 0; i < l->n; i++) {
                    f = o->faces;   /* the original computes base, then += i (needed for the match) */
                    if (o->state == 10) {
                        uv = (UV *)(uvs + uvs[-2] * 4);
                        uv += i;
                    }
                    match = 0;
                    for (f += i; f->flag != 0 && match == 0; uv++, f++) {
                        if (NEAR(f->v[0], l->v[i])) {
                            match = f;
                            uvmatch = uv;
                        }
                    }
                    if (match == 0) {
                        for (;;) {}
                    }
                    {   /* block-scoped temps: both swaps share the same stack slot */
                        Face tmp;
                        f = o->faces;
                        f += i;
                        tmp = *f;
                        *f = *match;
                        *match = tmp;
                    }
                    if (o->state == 10) {
                        UV tmp8;
                        uv = (UV *)(uvs + uvs[-2] * 4);
                        uv += i;
                        tmp8 = *uv;
                        *uv = *uvmatch;
                        *uvmatch = tmp8;
                    }
                }
            } else {
                for (i = 0; i < l->n; i++) {
                    f = o->faces;
                    if (o->state == 10) {
                        uv = (UV *)(uvs + uvs[-2] * 4);
                        uv += i;
                    }
                    match = 0;
                    for (f += i; f->flag != 0 && match == 0; uv++, f++) {
                        if (NEAR(f->v[0], l->v[i + 1])) {
                            match = f;
                            uvmatch = uv;
                        }
                    }
                    if (match == 0) {
                        for (;;) {}
                    }
                    {
                        Face tmp;
                        f = o->faces;
                        f += i;
                        tmp = *f;
                        *f = *match;
                        *match = tmp;
                    }
                    if (o->state == 10) {
                        UV tmp8;
                        uv = (UV *)(uvs + uvs[-2] * 4);
                        uv += i;
                        tmp8 = *uv;
                        *uv = *uvmatch;
                        *uvmatch = tmp8;
                    }
                }
            }
        }
    }
    D_800B0F36 = next;
    D_800B0AE6 = D_800B0AFC;
}
