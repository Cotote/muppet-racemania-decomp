/* Sony's DivideGT4: cuts a textured, shaded quad into 4, 16, ... smaller ones and adds them to the drawing list. */
#include "draw.h"
int psx_RotAverageNclip4(const SVec *, const SVec *, const SVec *, const SVec *, u32 *, u32 *, u32 *, u32 *, s32 *, s32 *, s32 *);
typedef struct { SVec v; u8 uv[4], rgb[4]; u32 xy; s32 z; } Corner; /* 0x18 */
typedef struct { Corner m01, m02, m13, m23, mid; const Corner *k[4]; u32 pad; } Level; /* 0x8C */
typedef struct { s32 levels, w, h; u16 clut, tpage; u8 rgb[4]; u32 *ot; Corner k[4]; Level level[1]; } Div;
static void half(Corner *o, const Corner *a, const Corner *b) {
    int i; o->v.x = (a->v.x + b->v.x) >> 1; o->v.y = (a->v.y + b->v.y) >> 1; o->v.z = (a->v.z + b->v.z) >> 1;
    for (i = 0; i < 2; i++) o->uv[i] = (a->uv[i] + b->uv[i]) >> 1; for (i = 0; i < 3; i++) o->rgb[i] = (a->rgb[i] + b->rgb[i]) >> 1;
}
static u32 *put(u32 *q, const Div *p, Corner *a, const Corner *b, const Corner *e, const Corner *f) {
    const Corner *k[4] = {a, b, e, f}; int i;
    a->rgb[3] = p->rgb[3];
    for (i = 0; i < 4; i++) { q[1 + i * 3] = *(const u32 *)k[i]->rgb; q[2 + i * 3] = k[i]->xy; q[3 + i * 3] = *(const u16 *)k[i]->uv; }
    q[3] += (u32)p->clut << 16; q[6] += (u32)p->tpage << 16; q[0] = *p->ot | 0x0C000000; *p->ot = (u32)q & 0xFFFFFF; return q + 13;
}
static u32 *divide(u32 *q, const Div *p, int n, Level *l) {
    const Corner *const *k = l->k, *a = k[0], *b = k[1], *e = k[2], *f = k[3]; s32 cx = (s32)c[24] >> 16, cy = (s32)c[25] >> 16, hw = (u32)p->w >> 1, hh = (u32)p->h >> 1; u32 h2 = lo(c[26]) >> 1; int i, nr = 1, r = 1, le = 1, t = 1, bo = 1;
    for (i = 0; i < 4; i++) { s32 x = lo(k[i]->xy), y = hi(k[i]->xy); if ((u32)k[i]->z >= h2) nr = 0; if (x <= cx + hw) r = 0; if (x >= cx - hw) le = 0; if (y <= cy + hh) bo = 0; if (y >= cy - hh) t = 0; }
    if (nr | r | le | t | bo) return q; /* too near, or off one side of the screen */
    half(&l->m13, b, f); half(&l->m02, a, e); half(&l->m01, a, b); half(&l->m23, e, f);
    l->mid.v.x = (a->v.x + b->v.x + e->v.x + f->v.x) >> 2; l->mid.v.y = (a->v.y + b->v.y + e->v.y + f->v.y) >> 2; l->mid.v.z = (a->v.z + b->v.z + e->v.z + f->v.z) >> 2;
    for (i = 0; i < 2; i++) l->mid.uv[i] = (a->uv[i] + b->uv[i] + e->uv[i] + f->uv[i]) >> 2;
    for (i = 0; i < 3; i++) l->mid.rgb[i] = (a->rgb[i] + b->rgb[i] + e->rgb[i] + f->rgb[i]) >> 2;
    load_v(0, &l->m01.v); load_v(1, &l->m02.v); load_v(2, &l->mid.v); gte_op(RTPT);
    l->m01.xy = d[SXY0]; l->m02.xy = d[SXY1]; l->mid.xy = d[SXY2]; l->m01.z = d[17]; l->m02.z = d[18]; l->mid.z = d[19];
    load_v(0, &l->m13.v); load_v(1, &l->m23.v); gte_op(RTPT); l->m13.xy = d[SXY0]; l->m23.xy = d[SXY1]; l->m13.z = d[17]; l->m23.z = d[18];
    {
        const Corner *s[4][4] = {{a, &l->m01, &l->m02, &l->mid}, {b, &l->m13, &l->m01, &l->mid}, {e, &l->m02, &l->m23, &l->mid}, {f, &l->m23, &l->m13, &l->mid}}; int j;
        for (i = 0; i < 4; i++) {
            if (n + 1 == p->levels) q = put(q, p, (Corner *)s[i][0], s[i][1], s[i][2], s[i][3]);
            else { for (j = 0; j < 4; j++) l[1].k[j] = s[i][j]; q = divide(q, p, n + 1, l + 1); }
        }
    }
    return q;
}
u32 *PSX(80094780, psx_DivideGT4)(const SVec *v0, const SVec *v1, const SVec *v2, const SVec *v3, const u32 *uv0, const u32 *uv1, const u32 *uv2, const u32 *uv3, const u32 *c0, const u32 *c1, const u32 *c2, const u32 *c3, u32 *q, u32 *ot, Div *p) {
    const SVec *v[4] = {v0, v1, v2, v3}; const u32 *uv[4] = {uv0, uv1, uv2, uv3}, *col[4] = {c0, c1, c2, c3}; s32 a, b, e; int i;
    for (i = 0; i < 4; i++) { p->k[i].v = *v[i]; p->level[0].k[i] = &p->k[i]; }
    if (psx_RotAverageNclip4(&p->k[0].v, &p->k[1].v, &p->k[2].v, &p->k[3].v, &p->k[0].xy, &p->k[1].xy, &p->k[2].xy, &p->k[3].xy, &a, &b, &e) <= 0) return q;
    for (i = 0; i < 4; i++) p->k[i].z = d[16 + i];
    p->ot = ot; *(u32 *)p->rgb = *c0; p->clut = *uv0 >> 16; p->tpage = *uv1 >> 16;
    for (i = 0; i < 4; i++) { *(u32 *)p->k[i].uv = *uv[i]; *(u32 *)p->k[i].rgb = *col[i]; }
    return divide(q, p, 0, p->level);
}
