/* Draws the parts a racer or a piece of scenery is made of: lists of textured, shaded triangles and quads. */
#include "draw.h"
/* a corner is x,y / z,texture position. A triangle has 3 colours and 3 corners (0x24 bytes), a quad 4 and 4 (0x30) */
typedef struct { u32 xy; s16 z; u16 uv; } Corner;
typedef struct { u32 rgb0; Corner a, b, e; u32 rgb1, rgb2; } Tri;            /* top byte of the last colour: texture number, 0x60 see-through kind, 0x80 two-sided */
typedef struct { u32 rgb0; Corner a, b, g, e; u32 rgb1, rgb3, rgb2; } Quad;
typedef struct { u8 pad[0x20]; const u32 *polys; } Part;
typedef struct { u32 rgb, xy; u16 uv, x; } Out;
static void corner(int i, const Corner *k) { d[i * 2] = k->xy; d[i * 2 + 1] = k->z; }
static s32 facing(void) { gte_op(NCLIP); return d[MAC0]; }

static void draw_part(const Part *part, const s16 *tint) {
    const u32 *p = part->polys; u32 *q = (u32 *)gPrimPtr; s32 clip = VAR(s32, 0x800B0A98), y0 = clip < 0 ? clip << 16 : 0, y1 = clip < 0 ? 0xF00000 : clip << 16, far = gFarOtz * 4, flip = VAR(s32, 0x800B0D14);
    const u16 *tex; int t, i; u32 tpage;
#define IS_QUAD(q) (((q) & 0x3C000000) == 0x3C000000)
    t = *(const s8 *)((const u8 *)p + (IS_QUAD(*p) ? 0x2F : 0x23));
    tex = (const u16 *)(0x800DFF00 + (t & 0x1F) * 16); tpage = tex[0] + (t & 0x60);
    while (*p & 0x3C000000) {
        int quad = IS_QUAD(*p), n = quad ? 4 : 3; const Tri *tr = (const Tri *)p; const Quad *qd = (const Quad *)p; u32 xy[4], rgb[4]; u16 uv[4]; s32 otz; u16 *ot;
        p += quad ? 12 : 9;
        corner(0, &tr->a); corner(1, &tr->b); corner(2, quad ? &qd->e : &tr->e); gte_op(RTPT);
        if ((s32)d[SZ1] - 1500 >= far) continue;
        for (i = 0; i < 3; i++) xy[i] = d[SXY0 + i];
        rgb[0] = tr->rgb0; uv[0] = tr->a.uv; uv[1] = tr->b.uv;
        if (quad) {
            s32 f = facing() ^ flip;
            corner(0, &qd->g); gte_op(RTPS); xy[3] = d[SXY2];
            rgb[1] = qd->rgb1; rgb[2] = qd->rgb2; rgb[3] = qd->rgb3; uv[2] = qd->e.uv; uv[3] = qd->g.uv;
            if (!(rgb[2] >> 31) && f < 0) { f = facing(); if ((tint ? f : f ^ flip) > 0) continue; } /* the tinted version forgets about mirrored courses here, as in the original */
            gte_op(AVSZ4);
        } else {
            s32 f = facing() ^ flip;
            rgb[1] = tr->rgb1; rgb[2] = tr->rgb2; uv[2] = tr->e.uv;
            if (!(rgb[2] >> 31) && f < 0) { gte_op(AVSZ3); continue; }
            gte_op(AVSZ3);
        }
        for (i = 0; i < n; i++) if ((s32)xy[i] >= y0 && (s32)xy[i] < y1) break;
        if (i == n) continue;
        otz = d[OTZ];
        if (tint) for (i = 0; i < n; i++) { set_ir(tint[0], tint[1], tint[2]); d[RGBC] = rgb[i]; d[IR0] = 0; gte_op(DPCL); rgb[i] = d[RGB2]; }
        if (otz < 0x14 || otz * 4 >= far) continue;
        ot = (u16 *)gDepthTable + otz * 2;
        for (i = 0; i < n; i++) { Out *o = (Out *)(q + 1 + i * 3); o->rgb = rgb[i]; o->xy = xy[i]; o->uv = uv[i]; }
        ((Out *)(q + 1))->x = (uv[0] >> 6 & 3) + (uv[0] >> 12 & 12) + tex[1]; ((Out *)(q + 4))->x = tpage;
        link_prim((u32 *)(gOrderTable + *ot), q, n * 3);
        q += 1 + n * 3;
    }
    gPrimPtr = (u8 *)q;
}
void PSX(8001EC2C, DrawPart)(const Part *p) { draw_part(p, 0); }
void PSX(8001F040, DrawPartTinted)(const Part *p, s16 r, s16 g, s16 b) {
    s16 t[3]; t[0] = r; t[1] = g; t[2] = b;
    VAR(s32, SCRATCH + 0x20) = r; VAR(s32, SCRATCH + 0x24) = g; VAR(s32, SCRATCH + 0x28) = b; /* the original keeps them here, on top of values DrawModel uses */
    draw_part(p, t);
}
