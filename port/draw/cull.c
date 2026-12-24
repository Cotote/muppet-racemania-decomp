/* Works out which objects of the track the camera can see. Each object is a ball; results go into two lists of pointers. */
#include "draw.h"
typedef struct { s32 x, y, z; u16 radius; u8 type, pad; u32 more; } Obj;
#define gList1 ((const Obj **)0x800D1DD0)
#define gList2 ((const Obj **)0x800D6890) /* drawn in the simpler way */
#define gFarDist VAR(s32, 0x800B0CD0)
#define gNearDist VAR(s32, 0x800B0DE8)
#define gFarDist2 VAR(s32, 0x800B0B00)
#define gVisBits VAR(s8, 0x800B0BA8)
static s32 length2(s32 x, s32 r, s32 z) { set_ir(x >> 4, r >> 4, z >> 4); gte_op(SQR0); return d[MAC1] - d[MAC2] + d[MAC3]; }
static s32 square(s32 v) { d[IR1] = lo((v * 5) >> 4); gte_op(SQR0); return d[MAC1]; }

/* gVisBits picks a row of bits, one per object, saying what can be seen from this part of the track */
int PSX(80010000, FindVisible)(const Obj *o, const Mat3 *cam, const Vec3 *pos) {
    const u8 *bits = (const u8 *)0x800C1AC8 + gVisBits * 256; const Obj **l1 = gList1, **l2 = gList2; s32 near2, far2; int n1 = 0, n2 = 0, bit = 0x80;
    set_mat(ROT, cam); near2 = square(gNearDist); far2 = square(gFarDist);
    for (; o->type; o++) {
        int seen = *bits & bit; s32 x, y, z, r, dist; Vec3 v;
        if (!(bit >>= 1)) { bit = 0x80; bits++; }
        if (!seen) continue;
        x = o->x - pos->x; y = o->y - pos->y; z = o->z - pos->z; r = o->radius;
        dist = length2(x, r, z);
        if (dist - (o->type & 0x80 ? 0x600000 : far2) >= 0) continue;
        v = mul(0, 3, x, y, z);
        if (v.z + r <= 0 || v.z + r - iabs(v.x) < 0 || (v.z * 3 >> 2) + r - iabs(v.y) < 0) continue;
        if (!(o->type & 0x80)) {
            if (v.z - r - gFarDist * 4 >= 0 || o->type == 5) continue;
            if (!(o->type & 0x40)) { if (dist - near2 < 0) { *l1++ = o; n1++; } continue; }
        }
        *l2++ = o; n2++;
    }
    return n1 + (n2 << 16);
}
/* the same for the far-away scenery, which is stored at a quarter of its size: the bits are read backwards and there is one list */
int PSX(8001031C, FindVisibleFar)(const Obj *o, const Mat3 *cam, const Vec3 *pos) {
    const u8 *bits = (const u8 *)0x800C1BC7 + gVisBits * 256; const Obj **l = gList1; s32 nearz = (u32)gFarDist >> 2; int n = 0, bit = 0x80;
    set_mat(ROT, cam);
    for (; o->type; o++) {
        int seen = *bits & bit; s32 r = o->radius; Vec3 v;
        if (!(bit >>= 1)) { bit = 0x80; bits--; }
        if (!seen) continue;
        v = mul(0, 3, o->x - pos->x, o->y - pos->y, o->z - pos->z);
        if (o->type & 0x80) { if (v.z + r < 0 || v.z - 0x3E80 > 0) continue; } else if (v.z - (nearz - r) < 0) continue;
        if (v.z + r - iabs(v.x) < 0 || (v.z * 3 >> 2) + r - iabs(v.y) < 0 || v.z - r - gFarDist2 * 4 >= 0 || o->type == 5) continue;
        *l++ = o; n++;
    }
    return n;
}
/* the same for far-away scenery on courses made of areas seen through doorways: each area has its own view */
typedef struct { s16 on; u8 pad2; s8 own; u8 pad4[8]; u16 wide, high; u16 bytes1, bytes2; Mat3 view; u8 pad26[14]; } Area; /* 0x34 */
static void area_view(const Area *a, s32 wide) {
    if (a->own) { set_mat(ROT, &a->view); c[COLOUR + 1] = a->wide >> 2; gte_ctc(COLOUR + 4, a->high >> 2); }
    else { int k; for (k = 0; k < 5; k++) c[ROT + k] = c[LIGHT + k]; c[COLOUR + 1] = wide; c[COLOUR + 4] = 0xC00; }
}
static void areas_begin(const Mat3 *cam) { set_mat(LIGHT, cam); c[COLOUR] = c[COLOUR + 1] = c[COLOUR + 3] = c[COLOUR + 4] = 0; c[COLOUR + 2] = 0x10000000; }
int PSX(80011774, FindVisibleFarAreas)(const Obj *o, const Mat3 *cam, const Vec3 *pos) {
    const Area *a = (const Area *)0x800BBC38; const Obj **l = gList1; int n = 0, k = VAR(s32, 0x800B0E6C); s32 nearz;
    areas_begin(cam);
    nearz = d[MAC1]; /* a mistake in the original: whatever the chip was last used for, not the distance worked out just before */
    do {
        s32 left = (s16)a->bytes2;
        if (!a->on) o = (const Obj *)((const u8 *)o + left);
        else {
            area_view(a, 0x1999);
            for (left -= 0x14; left >= 0; left -= 0x14, o++) {
                s32 r = o->radius; Vec3 v = mul(0, 3, o->x - pos->x, o->y - pos->y, o->z - pos->z), w;
                if (o->type & 0x80) { if (v.z + r < 0 || v.z - 0x3E80 > 0) continue; } else if (v.z - (nearz - r) < 0) continue;
                gte_op(MVMVA(2, 3, 3)); w = mac(); /* how wide the view is at that distance */
                if (w.x + r - iabs(v.x) < 0 || w.z + r - iabs(v.y) < 0) continue;
                *l++ = o; n++;
            }
        }
        a++;
    } while (--k > 0);
    return n;
}
int PSX(8001136C, VectorLength)(s32 x, s32 y, s32 z) { /* (unused, like the area version of FindVisible that follows it in the original) */
    int psx_SquareRoot0(s32); set_ir(x, y, z); gte_op(SQR0); return psx_SquareRoot0(d[MAC1] + d[MAC2] + d[MAC3]);
}
