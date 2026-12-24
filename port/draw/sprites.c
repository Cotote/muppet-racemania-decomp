/* Smoke, sparks, stars and other flat pictures in the 3D world, and the shiny surface of the water. */
#include "draw.h"
typedef struct { u32 tag, rgb, xy0, uv0, xy1, uv1, xy2, uv2, xy3, uv3; } PolyFT4;
static int on_screen_y(u32 xy) { return xy < 0xF00000u; }
static int on_screen_x(u32 xy) { return (xy & 0xFFFF) < 0x200; }
static int any4(int (*f)(u32), const u32 *p) { return f(p[0]) || f(p[1]) || f(p[2]) || f(p[3]); }
static void quad4(u32 p[4], u32 xy3, s32 z3) { /* the first three corners are in the chip already */
    gte_op(RTPT); set_v(0, xy3, z3); p[0] = d[SXY0]; p[1] = d[SXY1]; p[2] = d[SXY2]; gte_op(RTPS); p[3] = d[SXY2];
}
static void spin(s32 ang, s32 squash) { /* turned by an angle; the 1.5 makes up for the PS1's narrow pixels */
    s32 s = gSine[ang] >> 2, k = gSine[ang + 1024] >> 2, s15 = (s >> 1) + s, k15 = (k >> 1) + k;
    if (squash != 0x1000) { s = s * squash >> 12; k = k * squash >> 12; }
    c[0] = ((u32)(~s15 & 0xFFFF) << 16) + (k15 & 0xFFFF); c[1] = (u32)(s & 0xFFFF) << 16; c[2] = k & 0xFFFF;
}
static void put_quad(PolyFT4 *q, const u32 p[4], u32 uv, u32 w, u32 h, u32 clut, u32 tpage, u32 rgb, s32 depth) {
    u32 uv1 = uv + w;
    q->uv0 = uv + (clut << 16); q->uv1 = uv1 + (tpage << 16); *(u16 *)&q->uv2 = uv + (h << 8); *(u16 *)&q->uv3 = uv1 + (h << 8);
    q->xy0 = p[0]; q->xy3 = p[1]; q->xy1 = p[2]; q->xy2 = p[3]; q->rgb = rgb;
    link_prim((u32 *)(gOrderTable + *(const u16 *)((const u8 *)gDepthTable + depth)), (u32 *)q, 9);
}
typedef struct { s32 x, y, z; u8 pad0C[0x1A]; u16 w, h; u8 pad2A[2]; u8 pic, pad2D[4], frame; u16 flags, ang; u8 pad36[2]; u32 rgb; } Particle; /* 0x3C */
typedef struct { u8 pad[2], w, h; u16 tpage, clut; u16 uv[1]; } Picture;
#define SEEN 0x200
#define LIES_FLAT 0x10
void PSX(80010E90, DrawParticles)(s32 cx, s32 cy, s32 cz) {
    Particle *p = (Particle *)0x800E0C20; PolyFT4 *q = (PolyFT4 *)gPrimPtr; int i; s32 far = gFarOtz;
    set_mat(COLOUR, gScratchCamera); set_diag(ROT, 0x1999, 0x1000, 0x1000);
    for (i = 0; i < 64; i++, p++) {
        const Picture *t; Vec3 v; u32 s[4], xy3; s32 z3, otz;
        if (!p->pic) continue;
        p->flags &= ~SEEN;
        v = mul(1, 3, (p->x - cx) >> 5, (p->y - cy) >> 5, (p->z - cz) >> 5);
        if (!(p->flags & LIES_FLAT)) { /* faces the camera */
            u32 a = p->w | (u32)p->h << 16;
            set_v(2, a ^ 0xFFFF0000, 0); set_v(0, ~a, 0); set_v(1, a, 0); xy3 = a ^ 0xFFFF; z3 = 0;
            if (p->ang) { spin(p->ang, 0x1000); c[3] = 0; c[4] = 0x1000; } else set_diag(ROT, 0x1999, 0x1000, 0x1000);
        } else { /* lies on the ground */
            u32 nw = p->w ^ 0xFFFF, nh = p->h ^ 0xFFFF;
            set_v(0, nw, nh); set_v(1, p->w, p->h); set_v(2, p->w, nh); xy3 = nw; z3 = p->h;
            if (p->ang) {
                s32 sn = gSine[p->ang] >> 2, cs = gSine[p->ang + 1024] >> 2; Vec3 a = mul(2, 3, cs, 0, sn), b = mul(2, 3, -sn, 0, cs);
                c[0] = pack(a.x, c[COLOUR] >> 16); c[3] = pack(a.z, c[COLOUR + 3] >> 16); c[1] = pack(b.x, a.y); c[2] = pack(c[COLOUR + 2], b.y); c[4] = b.z;
            } else set_mat(ROT, gScratchCamera);
        }
        set_trans(TRANS, v);
        quad4(s, xy3, z3);
        if (!any4(on_screen_y, s)) goto next;
        gte_op(AVSZ4); otz = d[OTZ];
        if (otz < 0x28 || otz >= far) goto next;
        p->flags |= SEEN; /* (even when it is off to the side) */
        if (!any4(on_screen_x, s)) goto next;
        t = ((const Picture **)0x800D1B40)[p->pic];
        put_quad(q++, s, t->uv[p->frame], t->w, t->h, t->clut, t->tpage + (p->flags & 0x60), p->rgb, otz * 4);
    next:;
    }
    gPrimPtr = (u8 *)q;
}
typedef struct { s16 x, y, z, nearer; u32 size; u16 anchor, ang; u16 tpage, clut; u16 uv; u8 w, h; u32 rgb; } Sprite; /* 0x1C */
void PSX(80011E3C, DrawSprites)(const Sprite *p, s32 n) {
    PolyFT4 *q = (PolyFT4 *)gPrimPtr; const u8 *end = VAR(u8 *, 0x800B0D68) - 0x28; s32 far = gFarOtz * 4, squash = VAR(s16, 0x800B0A74);
    set_mat(COLOUR, gScratchCamera); c[3] = 0; c[4] = 0x1000;
    for (; n > 0; n--, p++) {
        u32 a = p->size, top = a & 0xFFFF0000, w = a & 0xFFFF, f = p->anchor & 15, v0, v1, v2, v3, s[4]; s32 otz, dep; Vec3 v;
        set_v(0, *(const u32 *)p, p->z); gte_op(MVMVA(2, 0, 3)); v = mac();
        if (f) { /* the point is not the middle but an edge: 1 bottom, 2 left, 4 top, 8 right */
            u32 l, r; /* left and right x */
            if (f & 2) { r = (a + a) & 0xFFFF; l = 0; } else if (f & 8) { l = ((a + a) & 0xFFFF) ^ 0xFFFF; r = 0; } else { r = w; l = w ^ 0xFFFF; }
            if (f & 1) { v0 = l; v3 = l + (top << 1); v1 = (top << 1) + r; v2 = r; }
            else if (f & 4) { u32 up = (top << 1) ^ 0xFFFF0000; v3 = l; v0 = l + up; v2 = r + up; v1 = r; }
            else { u32 low = top ^ 0xFFFF0000; v0 = low + l; v3 = top + l; v1 = top + r; v2 = low + r; }
        } else { v1 = a; v2 = a ^ 0xFFFF0000; v3 = a ^ 0xFFFF; v0 = ~a; }
        set_v(2, v2, 0); set_v(0, v0, 0); set_v(1, v1, 0);
        if (p->ang) spin(p->ang, squash); else { c[0] = 0x1999; c[1] = 0; c[2] = squash; }
        set_trans(TRANS, v);
        quad4(s, v3, 0);
        if (!any4(on_screen_y, s)) continue;
        gte_op(AVSZ4); otz = d[OTZ];
        if (otz < 0x28 || !any4(on_screen_x, s)) continue;
        if ((s32)((u32)end - (u32)q) < 0) break;
        dep = otz * 4 + p->nearer * 4; if (dep < 0) dep = 0;
        if (dep >= far) continue;
        put_quad(q++, s, p->uv, p->w, p->h, p->clut, p->tpage, p->rgb, dep);
    }
    gPrimPtr = (u8 *)q;
}

/* water: a grid of patches, each made of small four-sided pieces */
typedef struct { s16 a, b, e, g; u8 *drawn; } Piece; /* 0xC: corners as offsets; drawn: a piece shared by two patches is drawn once */
static int visible(const u32 p[4], const s32 e[4]) { /* e: left, top, right, bottom, each << 16 */
    int i, l = 1, r = 1, t = 1, b = 1;
    for (i = 0; i < 4; i++) {
        s32 y = (s32)p[i], x = (s32)(p[i] << 16);
        if (y - e[1] >= 0) t = 0; if (y - e[3] < 0) b = 0; if (x - e[0] >= 0) l = 0; if (x - e[2] < 0) r = 0;
    }
    return !(l | r | t | b);
}
/* four corners in the original's order: the last one first */
static s32 project4(const SVec *v0, const SVec *v1, const SVec *v2, const SVec *v3, u32 p[4]) {
    load_v(0, v0); gte_op(RTPS); load_v(0, v1); load_v(1, v2); load_v(2, v3); p[0] = d[SXY2]; gte_op(RTPT); gte_op(AVSZ4); p[1] = d[SXY0]; p[2] = d[SXY1]; p[3] = d[SXY2]; return d[OTZ];
}
void PSX(80011A14, DrawWater)(const u8 *patch, s16 n, s16 pieces) {
    typedef struct { SVec v; u32 rgb; } Corner; u32 *q = (u32 *)gPrimPtr, *ot = (u32 *)(gOrderTable + 0x15D8), tag = *ot; const u8 *end = VAR(u8 *, 0x800B0D68) - 0x24; s32 e[4]; int i;
    e[0] = VAR(s16, 0x800B0E9E) << 16; e[1] = VAR(s16, 0x800B0EA0) << 16; e[2] = VAR(s16, 0x800B0EA4) << 16; e[3] = VAR(s16, 0x800B0EA6) << 16;
    i = (u32)((s32)pieces + 7) >> 3; { u8 *f = (u8 *)SCRATCH + 0x20; do { *(u32 *)f = 0; *(u32 *)(f + 4) = 0; f += 8; } while (--i > 0); } /* "already drawn" marks */
    for (; n > 0; n--, patch += 0x2C) {
        const u8 *corner = *(const u8 **)patch; const Piece *k = *(const Piece **)(patch + 4); const SVec *b = (const SVec *)(patch + 0xC); u32 p[4]; s32 m;
        { SVec bx[4]; const s16 *w = (const s16 *)b; for (i = 0; i < 4; i++) { bx[i].x = w[i * 3]; bx[i].y = w[i * 3 + 1]; bx[i].z = w[i * 3 + 2]; bx[i].w = 0; } if (project4(&bx[0], &bx[1], &bx[2], &bx[3], p) <= 0 || !visible(p, e)) continue; }
        for (m = *(const s16 *)(patch + 0x26); m > 0; m--, k++) {
            const Corner *a0, *a1, *a2, *a3;
            if (*k->drawn) continue;
            *k->drawn = 1;
            a0 = (const Corner *)(corner + k->a); a1 = (const Corner *)(corner + k->b); a2 = (const Corner *)(corner + k->e); a3 = (const Corner *)(corner + k->g);
            if (project4(&a0->v, &a1->v, &a2->v, &a3->v, p) - 0x24 <= 0 || !visible(p, e)) continue;
            if ((s32)((u32)end - (u32)q) < 0) goto full;
            q[4] = p[0]; q[2] = p[1]; q[6] = p[2]; q[8] = p[3];
            q[3] = a0->rgb; q[1] = a1->rgb + 0x38000000; q[5] = a2->rgb; q[7] = a3->rgb;
            q[0] = tag + 0x8000000; tag = (u32)q & 0xFFFFFF; q += 9;
        }
    }
full:
    gPrimPtr = (u8 *)q; *ot = tag;
}
