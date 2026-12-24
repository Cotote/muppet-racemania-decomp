/* Draws the track, its objects and the far-away scenery. The original is 12,500 hand-written instructions: one copy of the same
 * steps for every kind of shape. Here the kinds are options of one routine.
 *
 * Every shape on screen keeps a "slot" between pictures: a ready-made drawing command with its colours and texture position. There
 * are two tables of slots (one for the picture being shown, one for the picture being made), so colours are only worked out when a
 * shape comes into view; after that only its corners change. Slots are handed out from one list and given back to another. */
#include "draw.h"
#include "split.h"
void psx_VectorNormal(const Vec3 *, Vec3 *);
/* working values, kept where the original keeps them (some carry over from one model to the next) */
#define S(T, off) VAR(T, SCRATCH + (off))
#define sClut S(u32, 0x20)          /* clut << 16 */
#define sTpage S(u32, 0x24)         /* texture page << 16 */
#define sQuadCode S(u32, 0x30)
#define sTriCode S(u32, 0x34)
#define sNearest S(s32, 0x38)
#define sOt S(u8 *, 0x40)
#define sTab S(u8 *, 0x44)          /* slots of the picture being made */
#define sTab2 S(u8 *, 0x48)         /* slots of the other one */
#define sFree S(u16 *, 0x4C)        /* slots given back */
#define sNew S(u16 *, 0x50)         /* slots to hand out; 0 = none left */
#define sPlainClut S(u16, 0x80)     /* 1: the texture has one palette; 0: 16, picked by position */
#define sHasSmall S(s16, 0x82)      /* 1: the texture has half and quarter size copies for the distance */
#define sSmall1 S(s16, 0x88)
#define sSmall2 S(s16, 0x8A)
#define sMoved S(u8, 0xA4)          /* texture positions changed: split pieces must be redone too */
#define sTint(i) S(s32, 0xAC + (i) * 4)
#define sShineTpage S(u32, 0xBC)
#define sShineClut S(u32, 0xC0)
#define SHINE_CACHE ((s32 *)0x800C54B8) /* texture position for each corner of a shiny model, -1 = not worked out */

typedef struct { u32 xy; s32 z; const SVec *v; } Pt;
static const u8 *sDepth; static u8 *sList; static s32 sNear, sNearSum; /* distance table for this model; how near is "near" (shapes nearer than this are split) */

/* fields of a slot: tag, then colour, xy and (textured) uv of each corner; +0x26 texture size, +0x27 split state */
#define STEP(tex) ((tex) ? 12 : 8)
static inline u32 *f_rgb(u8 *s, int k, int tex) { return (u32 *)(s + 4 + k * STEP(tex)); }
static inline u32 *f_xy(u8 *s, int k, int tex) { return (u32 *)(s + 8 + k * STEP(tex)); }
static inline u16 *f_uv(u8 *s, int k) { return (u16 *)(s + 12 + k * 12); }
#define SPLIT(s) (*(s8 *)((s) + 0x27))
#define SIZE(s) ((s)[0x26])

static void release(u8 *s, int tex) { if (SPLIT(s)) sFree = free_split(s, sTab, sTab2, sFree, tex); }
static void emit(u8 *s, s32 depth, int n, int tex, const u32 *xy) {
    int k; for (k = 0; k < n; k++) *f_xy(s, k, tex) = xy[k];
    link_prim((u32 *)(sList + *(const u16 *)(sDepth + depth)), (u32 *)s, n * STEP(tex) / 4);
}
/* ---- splitting ---- */
static u32 avg_xy(u32 a, u32 b) { u32 s = (a & 0xFFFEFFFE) + (b & 0xFFFEFFFE), at = s & 0x8000; return (u32)((s32)(s & 0xFFFEFFFE) >> 1) + at; }
static void middle(SVec *o, const SVec *a, const SVec *b) { *(u32 *)o = avg_xy(*(const u32 *)a, *(const u32 *)b); o->z = (a->z + b->z) >> 1; }
static u32 avg_rgb(u32 a, u32 b) { return (a + b) >> 1; } /* both already have their lowest bits cleared */
static u32 avg_uv(u32 a, u32 b) { return (((a & 0xFEFE) + (b & 0xFEFE)) >> 1) & 0xFEFE; }
#define CARRY(a, b) ((a) & (b) & 0x101)

/* which points are on the same outer side of the screen as the middle point: bits, first point highest; x in the high byte */
static u32 sides(const u32 *p, int n, u32 mid, u32 ymid) {
    int i, x_in = (mid & 0xFFFF) < 0x200, y_in = mid < 0xF00000; u32 x = 0, y = 0;
    if (x_in && y_in) return 0xFFFF;
    for (i = 0; i < n; i++) {
        s32 px = (s32)(p[i] << 16), py = (s32)p[i];
        x = x << 1 | ((s32)(mid << 16) < 0 ? px >= 0 : px < 0x2000000); y = y << 1 | ((s32)ymid < 0 ? py >= 0 : py < 0xF00000);
    }
    return (x_in ? 0xFF : x) << 8 | (y_in ? 0xFF : y);
}
#define SEEN(bits, m) (((bits) & (m)) && ((bits) >> 8 & (m)))

/* the four children of a split slot. mode 1: four smaller copies; 2: a fan round the middle, one piece per edge */
static void child(u8 *s, int k, u32 *rgbs, int tex, const u16 *uvs, u32 clut, u32 tpage, u32 code) {
    int i; (void)k;
    for (i = 0; i < 4; i++) if (rgbs[i] != ~0u) *f_rgb(s, i, tex) = i ? rgbs[i] : rgbs[0] + code;
    if (!tex) return;
    *(u32 *)f_uv(s, 0) = uvs[0] + clut; *(u32 *)f_uv(s, 1) = uvs[1] + tpage; *f_uv(s, 2) = uvs[2]; if (rgbs[3] != ~0u) *f_uv(s, 3) = uvs[3];
}
static void fill_quad(u8 *node, u8 *const *kid, int full, int tex) {
    u32 r[4], code = *f_rgb(node, 0, tex) & 0xFF000000, clut = 0, tpage = 0, m01, m12, m23, m30, mid; u16 u[4] = {0}, u01 = 0, u12 = 0, u23 = 0, u30 = 0, um = 0; int k;
    static const u8 at[4] = {0, 1, 3, 2}; /* corner k is field at[k]: the drawing command goes 0,1,3,2 */
    for (k = 0; k < 4; k++) r[k] = *f_rgb(node, at[k], tex) & 0xFEFEFE;
    m01 = avg_rgb(r[0], r[1]); m12 = avg_rgb(r[1], r[2]); m23 = avg_rgb(r[2], r[3]); m30 = avg_rgb(r[3], r[0]); mid = avg_rgb(r[3], r[1]);
    if (tex) {
        for (k = 0; k < 4; k++) u[k] = *f_uv(node, at[k]);
        clut = *(u32 *)f_uv(node, 0) & 0xFFFF0000; tpage = *(u32 *)f_uv(node, 1) & 0xFFFF0000;
        u01 = avg_uv(u[0], u[1]) + CARRY(u[0], u[1]); u12 = avg_uv(u[1], u[2]) + CARRY(u[1], u[2]); u23 = avg_uv(u[2], u[3]) + CARRY(u[2], u[3]); u30 = avg_uv(u[3], u[0]) + CARRY(u[3], u[0]); um = avg_uv(u[1], u[3]) + CARRY(u[1], u[3]);
    }
#define CH(i, a, b, d_, e, ua, ub, ud, ue) { u32 q[4] = {a, b, d_, e}; u16 w[4] = {ua, ub, ud, ue}; child(kid[i], i, q, tex, w, clut, tpage, code); }
    if (full) {
        CH(0, r[0], m01, m30, mid, u[0], u01, u30, um) CH(1, m01, r[1], mid, m12, u01, u[1], um, u12)
        CH(2, m30, mid, r[3], m23, u30, um, u[3], u23) CH(3, mid, m12, m23, r[2], um, u12, u23, u[2])
    } else {
        CH(0, r[0], mid, m01, r[1], u[0], um, u01, u[1]) CH(1, r[1], mid, m12, r[2], u[1], um, u12, u[2])
        CH(2, r[3], mid, m30, r[0], u[3], um, u30, u[0]) CH(3, r[2], mid, m23, r[3], u[2], um, u23, u[3])
    }
}
static void fill_tri(u8 *node, u8 *const *kid, int full, int tex) {
    u32 r[3], code = *f_rgb(node, 0, tex) & 0xFF000000, clut = 0, tpage = 0, m01, m12, m20, mid; u16 u[3] = {0}, u01 = 0, u12 = 0, u20 = 0; int k; const u32 none = ~0u;
    for (k = 0; k < 3; k++) r[k] = *f_rgb(node, k, tex) & 0xFEFEFE;
    m01 = avg_rgb(r[0], r[1]); m12 = avg_rgb(r[1], r[2]); m20 = avg_rgb(r[2], r[0]); mid = avg_rgb(m01 & 0xFEFEFE, r[2]);
    if (tex) {
        for (k = 0; k < 3; k++) u[k] = *f_uv(node, k);
        clut = *(u32 *)f_uv(node, 0) & 0xFFFF0000; tpage = *(u32 *)f_uv(node, 1) & 0xFFFF0000; u01 = avg_uv(u[0], u[1]) + CARRY(u[0], u[1]);
    }
    if (full) {
        if (tex) { u12 = avg_uv(u[1], u[2]) + CARRY(u[1], u[2]); u20 = avg_uv(u[2], u[0]) + CARRY(u[2], u[0]); }
        CH(0, r[0], m01, m20, none, u[0], u01, u20, 0) CH(1, m01, r[1], m12, none, u01, u[1], u12, 0)
        CH(2, m20, m12, r[2], none, u20, u12, u[2], 0) CH(3, m01, m12, m20, none, u01, u12, u20, 0)
    } else {
        u32 page = tpage; u16 um = 0; code |= 0x08000000;
        if (tex) { /* the two carries are swapped here in the original, and the middle is put together with "or" */
            u32 base = tpage + (u[2] & 0x101), w;
            u12 = avg_uv(u[1], u[2]) + CARRY(u[0], u[2]); u20 = avg_uv(u[2], u[0]) + CARRY(u[1], u[2]);
            w = avg_uv(u01, u[2]) | base | (base & u01); um = (u16)w; page = w & 0xFFFF0000;
        }
        tpage = page;
        CH(0, r[0], mid, m01, r[1], u[0], um, u01, u[1]) CH(1, r[1], mid, m12, r[2], u[1], um, u12, u[2]) CH(2, r[2], mid, m20, r[0], u[2], um, u20, u[0])
    }
}
/* finds or makes the children for this mode; 0 = there are no slots left */
static int children(u8 *node, int full, int quad, int tex, u8 *kid[4]) {
    int k, mode = SPLIT(node), want = full ? 1 : 2; u8 *twin = sTab2 + (node - sTab); u32 *a = (u32 *)(node + 8), *b = (u32 *)(node + 8 + STEP(tex));
    void (*fill)(u8 *, u8 *const *, int, int) = quad ? fill_quad : fill_tri;
    if (!mode) {
        const u16 *n = sNew; u8 *c2[4];
        if (!n[0] || !n[1] || !n[2] || !n[3]) return 0;
        *a = n[0] | (u32)n[1] << 16; *b = n[2] | (u32)n[3] << 16; sNew += 4;
        for (k = 0; k < 4; k++) { kid[k] = sTab + n[k] * SLOT; c2[k] = sTab2 + n[k] * SLOT; }
        SPLIT(node) = want; SPLIT(twin) = -want;
        for (k = 0; k < 4; k++) SIZE(kid[k]) = SPLIT(kid[k]) = SIZE(c2[k]) = SPLIT(c2[k]) = 0;
        fill(node, kid, full, tex); fill(node, c2, full, tex); return 1;
    }
    if (mode < 0) { *a = *(u32 *)(twin + 8); *b = *(u32 *)(twin + 8 + STEP(tex)); SPLIT(node) = mode = -mode; } /* it was split for the other picture */
    for (k = 0; k < 4; k++) kid[k] = sTab + ((k < 2 ? *a : *b) >> (k & 1) * 16 & 0xFFFF) * SLOT;
    if (mode != want || (s8)sMoved > 0) { SPLIT(node) = want; fill(node, kid, full, tex); }
    return 1;
}
/* one piece of a fan: a triangle, or a quad if its outer edge has a point in the middle */
static void fan(u8 *s, int has_mid, int tex, s32 depth, u32 a, u32 mid, u32 edge, u32 b) {
    u32 xy[4]; int is4 = s[7] & 8;
    if (!is4 != !has_mid) {
        u32 t = *f_rgb(s, 2, tex); *f_rgb(s, 2, tex) = *f_rgb(s, 3, tex); *f_rgb(s, 3, tex) = t;
        if (tex) { u16 w = *f_uv(s, 2); *f_uv(s, 2) = *f_uv(s, 3); *f_uv(s, 3) = w; }
        s[7] ^= 8;
    }
    xy[0] = a; xy[1] = mid; xy[2] = has_mid ? edge : b; xy[3] = b; emit(s, depth, has_mid ? 4 : 3, tex, xy);
}
#define DEPTH4(a, b, e, f) ((u32)((a) + (b) + (e) + (f)) >> 2 & 0xFFFFFFFC)

/* returns 0 if the shape is not near enough to need it. Corner z values that are stored as 16 bits in the original get (s16) */
static int split_quad(u8 *node, const Pt p[4], s32 near_, int level, int tex) {
    SVec v[5]; u32 xy[9]; s32 z[5], z0 = (s16)p[0].z, z1 = (s16)p[1].z, z2 = (s16)p[2].z, z3 = (s16)p[3].z; int mask, i; u32 bits; u8 *kid[4];
    if (level >= 3) return 0;
    mask = (p[1].z + p[0].z - near_ < 0) << 3 | (p[3].z + p[0].z - near_ < 0) << 2 | (p[1].z + p[2].z - near_ < 0) << 1 | (p[3].z + p[2].z - near_ < 0);
    if (!mask) return 0;
    if (p[0].z < 0x32 && p[1].z < 0x32 && p[2].z < 0x32 && p[3].z < 0x32) { release(node, tex); return mask; } /* behind the camera */
    enum { M01, M30, M12, M23, MID };
    middle(&v[M01], p[0].v, p[1].v); middle(&v[M30], p[3].v, p[0].v); middle(&v[MID], p[1].v, p[3].v); middle(&v[M12], p[1].v, p[2].v); middle(&v[M23], p[2].v, p[3].v);
    load_v(0, &v[M01]); load_v(1, &v[M30]); load_v(2, &v[MID]); gte_op(RTPT);
    xy[M01] = d[SXY0]; xy[M30] = d[SXY1]; { u32 m = d[SXY2]; z[M01] = d[17]; z[M30] = d[18]; z[MID] = d[19];
    load_v(0, &v[M12]); load_v(1, &v[M23]); gte_op(RTPT); xy[M12] = d[SXY0]; xy[M23] = d[SXY1]; z[M12] = d[17]; z[M23] = d[18];
    for (i = 0; i < 4; i++) xy[4 + i] = p[i].xy;
    bits = sides(xy, 8, m, m); xy[8] = m; }
#define XM xy[8]
    if (!children(node, mask == 15, 1, tex, kid)) return mask;
    if (mask == 15) { /* four smaller quads */
        const Pt P0 = p[0], P1 = p[1], P2 = p[2], P3 = p[3];
#define PT(i, zz) {xy[(i) == MID ? 8 : (i)], zz, &v[i]}
        const Pt q[4][4] = {{{P0.xy, z0, P0.v}, PT(M01, z[M01]), PT(MID, z[MID]), PT(M30, z[M30])}, {PT(M01, z[M01]), {P1.xy, z1, P1.v}, PT(M12, z[M12]), PT(MID, z[MID])},
                            {PT(M30, z[M30]), PT(MID, z[MID]), PT(M23, z[M23]), {P3.xy, z3, P3.v}}, {PT(MID, z[MID]), PT(M12, z[M12]), {P2.xy, z2, P2.v}, PT(M23, z[M23])}};
        static const u8 m[4] = {0xC8, 0xA4, 0x51, 0x32};
        for (i = 0; i < 4; i++) {
            if (!SEEN(bits, m[i])) { release(kid[i], tex); continue; }
            if (q[i][0].z - (sNear >> 2 * (level + 1)) < 0 && split_quad(kid[i], q[i], near_ >> 2, level + 1, tex)) continue;
            release(kid[i], tex);
            { u32 o[4] = {q[i][0].xy, q[i][1].xy, q[i][3].xy, q[i][2].xy}; emit(kid[i], DEPTH4(q[i][0].z, q[i][1].z, q[i][2].z, q[i][3].z), 4, tex, o); }
        }
    } else { /* one piece per edge; edges that touch a far shape keep it straight so no gaps show */
#define EDGE(i, m, bit, za, zb, e, a, b) if (SEEN(bits, m)) { release(kid[i], tex); fan(kid[i], mask & (bit), tex, DEPTH4(za, z[MID], zb, z[e]), p[a].xy, XM, xy[e], p[b].xy); }
        EDGE(0, 0x8C, 8, z0, z1, M01, 0, 1) EDGE(1, 0x26, 2, z1, z2, M12, 1, 2) EDGE(2, 0x49, 4, z3, z0, M30, 3, 0) EDGE(3, 0x13, 1, z2, z3, M23, 2, 3)
    }
    return 1;
}
static int split_tri(u8 *node, const Pt p[3], s32 near_, int level, int tex) {
    SVec v[4]; u32 xy[6], xm; s32 z[4], z0 = (s16)p[0].z, z1 = (s16)p[1].z, z2 = (s16)p[2].z; int mask, i; u32 bits; u8 *kid[4];
    enum { M01, M20, M12, MID };
    if (level >= 3) return 0;
    mask = (p[1].z + p[0].z - near_ < 0) << 2 | (p[2].z + p[0].z - near_ < 0) << 1 | (p[1].z + p[2].z - near_ < 0);
    if (!mask) return 0;
    if (p[0].z < 0x32 && p[1].z < 0x32 && p[2].z < 0x32) { release(node, tex); return mask; }
    middle(&v[M01], p[0].v, p[1].v); middle(&v[MID], &v[M01], p[2].v); middle(&v[M20], p[2].v, p[0].v); middle(&v[M12], p[1].v, p[2].v);
    load_v(0, &v[M01]); load_v(1, &v[MID]); load_v(2, &v[M20]); gte_op(RTPT);
    xy[M01] = d[SXY0]; xm = d[SXY1]; xy[M20] = d[SXY2]; z[M01] = d[17]; z[MID] = d[18]; z[M20] = d[19];
    load_v(0, &v[M12]); gte_op(RTPS); xy[M12] = d[SXY2]; z[M12] = d[19];
    for (i = 0; i < 3; i++) xy[3 + i] = p[i].xy;
    bits = sides(xy, 6, xm, xy[M20]); /* (tests a different point for up and down, as in the original) */
    if (!children(node, mask == 7, 0, tex, kid)) return mask;
    if (mask == 7) {
#define PM(i) {xy[i], z[i], &v[i]}
        const Pt q[4][3] = {{{p[0].xy, z0, p[0].v}, PM(M01), PM(M20)}, {PM(M01), {p[1].xy, z1, p[1].v}, PM(M12)}, {PM(M20), PM(M12), {p[2].xy, z2, p[2].v}}, {PM(M01), PM(M12), PM(M20)}};
        static const u8 m[4] = {0x34, 0x2A, 0x19, 0x38};
        for (i = 0; i < 4; i++) {
            if (!SEEN(bits, m[i])) { release(kid[i], tex); continue; }
            if (q[i][0].z - (sNear >> 2 * (level + 1)) < 0 && split_tri(kid[i], q[i], near_ >> 2, level + 1, tex)) continue;
            gte_mtc(19, q[i][0].z); gte_mtc(18, q[i][1].z); gte_mtc(17, q[i][2].z); gte_op(AVSZ3);
            release(kid[i], tex);
            { u32 o[3] = {q[i][0].xy, q[i][1].xy, q[i][2].xy}; emit(kid[i], d[OTZ] * 4, 3, tex, o); }
        }
    } else {
        release(kid[3], tex);
#undef XM
#define XM xm
        EDGE(0, 0x26, 4, z0, z1, M01, 0, 1) EDGE(1, 0x0B, 1, z1, z2, M12, 1, 2) EDGE(2, 0x15, 2, z2, z0, M20, 2, 0)
    }
    return 1;
}
static int split(u8 *s, const Pt *p, int quad, int tex) { return quad ? split_quad(s, p, sNearSum , 0, tex) : split_tri(s, p, sNearSum, 0, tex); }

/* ---- shapes ---- */
enum { TRI = 1, TWO_SIDED = 2, SHINY = 8, PLAIN = 16 }; /* bits of a group's kind; 24 and up = end of the model */
static u32 colour(const SVec *v) { u32 q = (u16)v->w; return (q >> 10 & 31) << 3 | (q >> 5 & 31) << 11 | q << 19; } /* the top byte is junk; nothing reads it except for corner 0 */
static int off_screen(const u32 *p, int n) { /* all corners past the same edge of the view */
    s32 x0 = S(s32, 0x60), x1 = S(s32, 0x64), y0 = S(s32, 0x68), y1 = S(s32, 0x6C); int i, l = 1, r = 1, t = 1, b = 1;
    for (i = 0; i < n; i++) { s32 x = (s32)(p[i] << 16), y = (s32)p[i]; if (x - x0 >= 0) l = 0; if (x - x1 < 0) r = 0; if (y - y0 >= 0) t = 0; if (y - y1 < 0) b = 0; }
    return l | r | t | b;
}
static u32 clut_of(u32 uv) { return sPlainClut ? sClut : sClut + (((uv >> 6 & 3) + (uv >> 12 & 12)) << 16); }
/* texture positions of the corners, in drawing order (0,1,3,2). r: the shape's 12 bytes */
static void uvs_of(const u32 *r, int quad, u16 *u) { if (quad) { u[0] = r[1]; u[1] = r[1] >> 16; u[2] = r[2] >> 16; u[3] = r[2]; } else { u[0] = r[1] >> 16; u[1] = r[2]; u[2] = r[2] >> 16; } }
static const u8 order4[4] = {0, 1, 3, 2};

/* fills in the parts of a slot that stay the same. layer: 0 the picture, 1 the shine on top of it */
static void fill_slot(u8 *s, const SVec *const *v, const u32 *r, int kind, int layer) {
    int k, quad = !(kind & TRI), n = quad ? 4 : 3, tex = !(kind & PLAIN); u32 code = quad ? sQuadCode : sTriCode;
    if (!tex) code -= 0x04000000; else if ((kind & SHINY) && !layer) code &= 0xFD000000;
    for (k = 0; k < n; k++) {
        u32 q = colour(v[quad ? order4[k] : k]); if (!k) q = (q & 0xFFFFFF) + code;
        if (layer) { d[IR0] = 0; set_ir(sTint(0), sTint(1), sTint(2)); d[RGBC] = q; gte_op(DPCL); q = d[RGB2]; }
        *f_rgb(s, k, tex) = q;
    }
    if (layer) { f_uv(s, 0)[1] = sShineClut >> 16; f_uv(s, 1)[1] = sShineTpage >> 16; }
    else if (tex) { u16 u[4] = {0}; uvs_of(r, quad, u); *(u32 *)f_uv(s, 0) = u[0] + clut_of(u[0]); *(u32 *)f_uv(s, 1) = u[1] + sTpage; for (k = 2; k < n; k++) *f_uv(s, k) = u[k]; }
    SIZE(s) = SPLIT(s) = 0;
}
/* takes new slots for a shape. 0 = none left */
static int take(s16 *slot, int layers, const SVec *const *v, const u32 *r, int kind) {
    const u16 *n = sNew; int l;
    for (l = 0; l < layers; l++) if (!n[l]) return 0;
    for (l = 0; l < layers; l++) { slot[l] = n[l]; fill_slot(sTab2 + n[l] * SLOT, v, r, kind, l); fill_slot(sTab + n[l] * SLOT, v, r, kind, l); }
    sNew += layers; return 1;
}
static void drop(s16 *slot, int layers, int tex, int far_) { /* the shape has gone out of view */
    int l;
    if (slot[0] <= 0) return;
    for (l = 0; l < layers; l++) { int i = slot[l]; slot[l] = 0; *sFree++ = i; if (!far_) release(sTab + i * SLOT, tex); }
}
/* picks the full, half or quarter size texture by distance */
static void pick_size(u8 *s, const u32 *r, int quad, u32 dist, int always_full, int tell) {
    int want = always_full || (s32)(dist - sSmall1) <= 0 ? 0 : (s32)(dist - sSmall2) <= 0 ? 1 : 2, k; u16 u[4];
    if (want == SIZE(s) && !always_full) return;
    uvs_of(r, quad, u);
    for (k = 0; k < (quad ? 4 : 3); k++) *f_uv(s, k) = want == 0 ? u[k] : want == 1 ? (u[k] & 0xFEFE) >> 1 : (u[k] & 0xFCFC) >> 2;
    SIZE(s) = want; if (tell) sMoved = 1;
}
/* where the shine picture sits on a corner: it follows the direction the surface faces and the place on screen */
static u16 shine_uv(const SVec *v, const SVec *base, const s8 *normals, u32 xy) {
    u32 off = (const u8 *)v - (const u8 *)base; s32 *memo = (s32 *)((u8 *)SHINE_CACHE + off), u, w; const s8 *n = normals + (off >> 1); int mid = 0x40;
    if (*memo >= 0) return *memo;
    set_v(0, ((n[0] * 32) & 0xFFFF) + ((u32)n[1] << 21), n[2] * 32); gte_op(MVMVA(2, 0, 3)); u = d[MAC1];
    if ((s32)d[MAC3] <= 0) { mid = u < 0 ? 0x20 : 0x5F; u = -u >> 1; } /* facing away */
    u = (((u + ((s32)(xy & 0xFFFF) - 256) * 8) >> 7) + mid) & 0xFF; w = ((((s32)d[MAC2] + (((s32)xy >> 16) - 120) * 8) >> 7) + 0x40) & 0xFF;
    *memo = w << 8 | u; return *memo;
}
/* turns the camera's matrix into one for the shine: each row made length 1, the last one turned round */
void PSX(8001F780, ShineView)(void) {
    s16 m[3][3]; int i;
    for (i = 0; i < 9; i++) m[i / 3][i % 3] = c[ROT + i / 2] >> (i & 1) * 16;
    for (i = 0; i < 3; i++) { Vec3 a = {m[i][0], m[i][1], m[i][2]}, b; if (i == 2) { a.x = -a.x; a.y = -a.y; a.z = -a.z; } psx_VectorNormal(&a, &b); m[i][0] = b.x; m[i][1] = b.y; m[i][2] = b.z; }
    set_mat(COLOUR, (Mat3 *)m);
}
void PSX(8001F8B4, ShinePosition)(const SVec *n, u16 *o, u32 xy) { /* (unused) an earlier version of shine_uv */
    s32 u, mid = 0x40; load_v(0, n); gte_op(MVMVA(2, 0, 3)); u = d[MAC1];
    if ((s32)d[MAC3] <= 0) { mid = u < 0 ? 0x20 : 0x5F; u = -u >> 1; }
    *o = ((((s32)d[MAC2] + ((s32)(xy >> 16) - 120) * 32 >> 7) + 0x40) & 0xFF) << 8 | (((u + ((s32)(xy & 0xFFFF) - 256) * 16 >> 7) + mid) & 0xFF);
}
static void begin_group(s32 g) {
    const u16 *t; s32 off;
    if (g < 0) return; /* same texture as the group before */
    off = g >> 4 & 0x1F0; t = (const u16 *)(0x800DFF00 + off); sHasSmall = off < 0x40;
    sClut = *(const u32 *)t & 0xFFFF0000; sPlainClut = t[4]; S(u16, 0x26) = t[0] + (g & 0x60); S(u32, 0x2C) = (g + 0x20) & 0x60;
    sQuadCode = S(u32, 0x2C) ? 0x3E000000 : 0x3C000000; sTriCode = S(u32, 0x2C) ? 0x36000000 : 0x34000000;
}
static int corners(const u32 *r, const SVec *base, int quad, const SVec **v) { int k; for (k = 0; k < (quad ? 4 : 3); k++) v[k] = &base[r[0] >> k * 8 & 255]; return k; }

/* a model: number of corners (negative: shiny, with a direction for each corner), the corners, then groups of shapes.
 * returns 1 if nothing of it was drawn */
int PSX(80012390, DrawModel)(const s32 *model, s32 near_, s32 bias, const s32 *cam) {
    s32 n = *model; const SVec *base = (const SVec *)(model + 1); const s8 *normals = NULL; const u32 *r; s16 *slot = VAR(s16 *, 0x800B0B58); s32 far = gFarOtz * 4, near4 = near_ * 4 + 0x5DC; int nothing = 1;
    sNearest = cam[3];
    if (n <= 0) {
        int i; s32 t; n = -n; ShineView();
        for (i = 0; i < (n + 3) >> 2 || i == 0; i++) SHINE_CACHE[i * 8] = SHINE_CACHE[i * 8 + 2] = SHINE_CACHE[i * 8 + 4] = SHINE_CACHE[i * 8 + 6] = -1;
        S(s32 *, 0xB8) = SHINE_CACHE;
        t = *(const s16 *)(base + n); sTint(0) = sTint(1) = sTint(2) = t; normals = (const s8 *)(base + n) + 4;
        sShineClut = VAR(u16, 0x800DFFE2) << 16; sShineTpage = VAR(u16, 0x800DFFE0) << 16; r = (const u32 *)(normals + n * 4);
    } else r = (const u32 *)(base + n);
    S(u16, 0x88) = VAR(s32, 0x800B0F1C); S(u16, 0x8A) = VAR(s32, 0x800B0C44);
    sList = sOt; sDepth = (const u8 *)gDepthTable + bias * 4; sNear = near4; sNearSum = near_ * 8;
    for (;;) {
        s32 g = *(const s16 *)r, count = ((const s16 *)r)[1]; int kind = g & 31, quad = !(kind & TRI), tex = !(kind & PLAIN), layers = !(kind & PLAIN) && (kind & SHINY) ? 2 : 1, nc = quad ? 4 : 3;
        begin_group(g); r++;
        if (kind >= 24) return nothing;
        do {
            const SVec *v[4]; u32 p[4], o[4]; Pt pt[4]; s32 otz, area = 0, dist; u32 place; u8 *s[2]; int k, l, close; const u32 *rec = r; s16 *sl = slot;
            slot += layers; r += tex ? 3 : 1;
            corners(rec, base, quad, v);
            if (quad) {
                load_v(0, v[2]); gte_op(RTPS); p[2] = d[SXY2]; load_v(0, v[3]); load_v(1, v[1]); load_v(2, v[0]); gte_op(RTPT); p[0] = d[SXY2]; p[1] = d[SXY1]; p[3] = d[SXY0];
                pt[0].z = d[19]; pt[1].z = d[18]; pt[2].z = d[16]; pt[3].z = d[17];
            } else { load_v(2, v[0]); load_v(1, v[1]); load_v(0, v[2]); gte_op(RTPT); p[0] = d[SXY2]; p[1] = d[SXY1]; p[2] = d[SXY0]; pt[0].z = d[19]; pt[1].z = d[18]; pt[2].z = d[17]; }
            if (!(kind & TWO_SIDED)) { gte_op(NCLIP); area = d[MAC0]; }
            if (off_screen(p, nc)) goto gone;
            if (!quad && area < 0) goto gone;
            gte_op(quad ? AVSZ4 : AVSZ3); otz = d[OTZ];
            if (quad && !(kind & TWO_SIDED)) { /* it can be bent: look at the other half too */
                d[SXY2] = p[2];
                if (area < 0) { gte_op(NCLIP); area = d[MAC0]; if (layers == 2 ? area > 0 : area >= 0) goto gone; }
            }
            if (otz < sNearest || otz * 4 >= far) goto gone;
            if (sl[0] <= 0 && !take(sl, layers, v, rec, kind)) continue;
            nothing = 0; dist = otz * 4; close = dist - near4 < 0;
            for (l = 0; l < layers; l++) s[l] = sTab + (u16)sl[l] * SLOT;
            if (layers == 1) sMoved = 0;
            place = *(const u16 *)(sDepth + dist);
            /* (one-sided triangles never get the small textures: the test in the original looks at the wrong value) */
            if (tex && sHasSmall) pick_size(s[0], rec, quad, place, layers == 2 ? close : kind == TRI || kind == TRI + 4, layers == 1);
            for (k = 0; k < nc; k++) { pt[k].xy = p[k]; pt[k].v = v[k]; o[k] = p[quad ? order4[k] : k]; }
            if (layers == 2) {
                for (k = 0; k < nc; k++) *f_uv(s[1], k) = shine_uv(v[quad ? order4[k] : k], base, normals, o[k]);
                if (close) { sMoved = 1; if (split(s[1], pt, quad, 1)) { sMoved = 0; split(s[0], pt, quad, 1); continue; } }
            } else if (split(s[0], pt, quad, tex)) continue;
            for (l = layers - 1; l >= 0; l--) { release(s[l], tex); emit(s[l], dist, nc, tex, o); }
            continue;
        gone:
            drop(sl, layers, tex, 0);
        } while (--count);
    }
}
/* the same for far-away scenery: nothing is ever split or shiny */
int PSX(8001A304, DrawFarModel)(const s32 *model, s32 unused, u8 *list, const s32 *cam) {
    const SVec *base = (const SVec *)(model + 1); const u32 *r = (const u32 *)(base + *model); s16 *slot = VAR(s16 *, 0x800B0B58); s32 far = VAR(s32, 0x800B0B00); int nothing = 1; (void)unused;
    sNearest = cam[3]; sList = list; sDepth = VAR(const u8 *, 0x800B0A9C);
    for (;;) {
        s32 g = *(const s16 *)r, count = ((const s16 *)r)[1], lim = sNearest * 4; int kind = g & 31, quad = !(kind & TRI), tex = !(kind & PLAIN), nc = quad ? 4 : 3; s16 small = sHasSmall;
        begin_group(g); sHasSmall = small; if (g >= 0) S(s32, 0x3C) = (g >> 4 & 0x1F0) == 0x40 ? 0x3C0 : 0;
        r++;
        if (kind >= 24) return nothing;
        do {
            const SVec *v[4]; u32 p[4], o[4]; s32 otz, area; int k; const u32 *rec = r; s16 *sl = slot++;
            r += tex ? 3 : 1; corners(rec, base, quad, v);
            if (quad) { load_v(0, v[1]); gte_op(RTPS); p[1] = d[SXY2]; load_v(0, v[3]); load_v(1, v[2]); load_v(2, v[0]); gte_op(RTPT); p[0] = d[SXY2]; p[2] = d[SXY1]; p[3] = d[SXY0]; }
            else { load_v(2, v[0]); load_v(1, v[1]); load_v(0, v[2]); gte_op(RTPT); p[0] = d[SXY2]; p[1] = d[SXY1]; p[2] = d[SXY0]; }
            if (!(kind & TWO_SIDED)) {
                gte_op(NCLIP); area = d[MAC0];
                if (quad && (kind & 4)) { d[SXY2] = p[1]; if (area < 0) { gte_op(NCLIP); area = d[MAC0]; } } /* the kind that can be bent */
                if (area < 0) goto gone;
            }
            if (off_screen(p, nc)) goto gone;
            gte_op(quad ? AVSZ4 : AVSZ3);
            if ((s32)d[17] < lim && (s32)d[18] < lim && (s32)d[19] < lim && (!quad || (s32)d[16] < lim)) goto gone;
            otz = d[OTZ]; if (otz - far > 0) goto gone;
            if (*sl <= 0 && !take(sl, 1, v, rec, kind & ~SHINY)) continue;
            nothing = 0;
            for (k = 0; k < nc; k++) o[k] = p[quad ? order4[k] : k];
            emit(sTab + (u16)*sl * SLOT, otz >> 1 & 0xFFFE, nc, tex, o);
            continue;
        gone:
            drop(sl, 1, tex, 1);
        } while (--count);
    }
}
