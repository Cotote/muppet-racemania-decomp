/* Matrix routines of the hand-written drawing code. Those marked (unused) are never called by the game. */
#include "draw.h"
static void out_vec(s32 *o) { o[0] = d[MAC1]; o[1] = d[MAC2]; o[2] = d[MAC3]; }
static void store(Mat3 *o, const s16 r[3][3]) { memcpy(o, r, 18); }

void PSX(80010504, SetLightMatrixAndBack)(const Mat3 *m, const Vec3 *b) { set_mat(LIGHT, m); set_trans(BACK, *b); }
void PSX(80010548, ClearBack)(void) { c[BACK] = c[BACK + 1] = c[BACK + 2] = 0; }
void PSX(80010558, SetColourMatrixAndBack)(const Mat3 *m, const Vec3 *b) { set_mat(COLOUR, m); set_trans(BACK, *b); }
void PSX(8001059C, LightPoint)(const Vec3 *v, s32 *o) { mul(1, 1, v->x, v->y, v->z); out_vec(o); } /* (unused) */
void PSX(800105C4, ColourPoint)(const Vec3 *v, s32 *o) { mul(2, 1, v->x, v->y, v->z); out_vec(o); } /* (unused) */
void PSX(800105EC, ColourPointXYZ)(s32 x, s32 y, s32 z, s32 *o) { mul(2, 1, x, y, z); out_vec(o); }
void PSX(80010614, SetTransByLight)(const Vec3 *v) { set_trans(TRANS, mul(1, 1, v->x, v->y, v->z)); } /* (unused) */
void PSX(80010648, SetTransXYZ)(s32 x, s32 y, s32 z) { c[TRANS] = x; c[TRANS + 1] = y; c[TRANS + 2] = z; } /* (unused) */
void PSX(80010658, SetTransByLightXYZ)(s32 x, s32 y, s32 z) { set_trans(TRANS, mul(1, 1, x, y, z)); }
void PSX(8001068C, SetTransByColourXYZ)(s32 x, s32 y, s32 z) { set_trans(TRANS, mul(2, 1, x, y, z)); }
void PSX(800106C0, SetTransByLightOut)(const Vec3 *v, s32 *o) { set_trans(TRANS, mul(1, 1, v->x, v->y, v->z)); out_vec(o); }

/* rows of m scaled by s, turned on its side: o = (m * diag(s)) transposed */
static void scaled(const s16 *s, const Mat3 *m, s16 r[3][3]) {
    int i; Vec3 v;
    set_diag(COLOUR, lo(s[0]), lo(s[1]), lo(s[2])); c[COLOUR] = (u16)s[0]; c[COLOUR + 2] = (u16)s[1];
    for (i = 0; i < 3; i++) {
        if (i < 2) { set_v(0, pack(m->m[i][0], m->m[i][1]), m->m[i][2]); gte_op(MVMVA(2, 0, 3)); v = mac(); }
        else v = mul(2, 3, m->m[2][0], m->m[2][1], m->m[2][2]);
        r[0][i] = v.x; r[1][i] = v.y; r[2][i] = v.z;
    }
}
void PSX(80010700, ScaleMatrixT)(const s16 *s, const Mat3 *m, Mat3 *o) { s16 r[3][3]; scaled(s, m, r); store(o, r); } /* (unused) */
static void rows(s16 r[3][3]) { s16 t[3][3]; int i, j; for (i = 0; i < 3; i++) for (j = 0; j < 3; j++) t[i][j] = r[j][i]; memcpy(r, t, 18); }
void PSX(800107DC, SetRotScaled)(const s16 *s, const Mat3 *m) { s16 r[3][3]; scaled(s, m, r); rows(r); set_mat(ROT, (Mat3 *)r); }
void PSX(800108B8, SetRotScaledOut)(const s16 *s, const Mat3 *m, Mat3 *o) { s16 r[3][3]; scaled(s, m, r); rows(r); set_mat(ROT, (Mat3 *)r); store(o, r); }

static void product(int mx, const Mat3 *m, s16 r[3][3]) { /* r = (matrix already in the chip) * m */
    int j; for (j = 0; j < 3; j++) { Vec3 v = mul(mx, 3, m->m[0][j], m->m[1][j], m->m[2][j]); r[0][j] = v.x; r[1][j] = v.y; r[2][j] = v.z; }
}
void PSX(800109A8, SetRotProduct)(const Mat3 *a, const Mat3 *b) { s16 r[3][3]; set_mat(COLOUR, a); product(2, b, r); set_mat(ROT, (Mat3 *)r); }
void PSX(80010A98, SetRotByLightOut)(const Mat3 *m, Mat3 *o) { s16 r[3][3]; product(1, m, r); set_mat(ROT, (Mat3 *)r); store(o, r); }
void PSX(80010B74, SetRotByLight)(const Mat3 *m) { s16 r[3][3]; product(1, m, r); set_mat(ROT, (Mat3 *)r); }
void PSX(80010C44, SetRotFromLight)(void) { int i; for (i = 0; i < 5; i++) c[ROT + i] = c[LIGHT + i]; }
void PSX(80010C70, SetRot)(const Mat3 *m) { set_mat(ROT, m); }
void PSX(80010C9C, SetRotWide)(void) { set_diag(ROT, 0x1999, 0x1000, 0x1000); } /* (unused) */
void PSX(80010CBC, SetRotUnit)(void) { set_diag(ROT, 0x1000, 0x1000, 0x1000); } /* (unused) */
void PSX(80010CD8, MatrixProduct)(const Mat3 *a, const Mat3 *b, Mat3 *o) { s16 r[3][3]; set_mat(COLOUR, a); product(2, b, r); store(o, r); } /* (unused) */
void PSX(80010DC8, MatrixByLight)(const Mat3 *m, Mat3 *o) { s16 r[3][3]; product(1, m, r); store(o, r); }
void PSX(800119D0, CrossProduct)(const Vec3 *a, const Vec3 *b, s32 *o) { /* (unused) */
    gte_ctc(0, a->x); gte_ctc(2, a->y); gte_ctc(4, a->z); set_ir(b->x, b->y, b->z); gte_op(0x170000C); out_vec(o);
}

/* turns three angles (4096 a turn) into a matrix */
static Vec3 times(s32 k, s32 x, s32 y, s32 z) { d[IR0] = lo(k); set_ir(x, y, z); gte_op(GPF12); return (Vec3){d[IR1], d[IR1 + 1], d[IR1 + 2]}; }
void PSX(8001F54C, AnglesToMatrix)(const SVec *a, Mat3 *o) {
    const s16 *sn = gSine + (a->x & 0xFFF), *cs = sn + 1024;
    s32 sx = *sn >> 2, cx = *cs >> 2, sy, cy, sz, cz; Vec3 p, q, u, w;
    sn = gSine + (a->y & 0xFFF); sy = *sn >> 2; cy = sn[1024] >> 2;
    sn = gSine + (a->z & 0xFFF); sz = *sn >> 2; cz = sn[1024] >> 2;
    p = times(sx, sy, cy, cz);    /* sin x times the others */
    q = times(cx, sy, cz, sz);    /* cos x */
    u = times(cz, cy, p.x, q.x);  /* cos z */
    w = times(sz, cy, p.x, q.x);  /* sin z */
    o->m[0][0] = u.x;       o->m[0][1] = -w.x;      o->m[0][2] = sy;
    o->m[1][0] = u.y + q.z; o->m[1][1] = q.y - w.y; o->m[1][2] = -p.y;
    o->m[2][0] = (sx * sz >> 12) - u.z; o->m[2][1] = p.z + w.z; o->m[2][2] = cx * cy >> 12;
}
void PSX(8001F6A8, SwapBack)(s32 *old, s32 v) { int i; for (i = 0; i < 3; i++) { old[i] = c[BACK + i]; c[BACK + i] = v; } } /* (unused) */
void PSX(8001F6D0, ReadScreenPoints)(u32 *o) { o[0] = d[SXY1]; o[1] = d[SXY2]; o[2] = d[SXY2]; } /* (unused) */
void PSX(8001F6E0, SetColourColumns)(const u16 *v) { /* (unused) */
    u32 a = v[0], b = v[2], e = v[4]; c[COLOUR] = (b << 16) + a; c[COLOUR + 1] = (a << 16) + e; c[COLOUR + 2] = (e << 16) + b; c[COLOUR + 3] = (b << 16) + a; gte_ctc(COLOUR + 4, (a << 16) + e);
}
void PSX(8001F71C, LightColour)(const SVec *n, u32 rgb, s32 *o) { /* (unused) */
    d[RGBC] = rgb; set_ir(n->x, n->y, n->z); gte_op(0x138041C); o[0] = (s32)d[MAC1] * 2 + 0x1000; o[1] = (s32)d[MAC2] * 2 + 0x1000; o[2] = (s32)d[MAC3] * 2 + 0x1000;
}
void PSX(800122AC, SetClipEdges)(s32 x0, s32 x1, s32 y0, s32 y1) { s32 *p = (s32 *)(SCRATCH + 0x60); p[0] = x0 << 16; p[1] = x1 << 16; p[2] = y0 << 16; p[3] = y1 << 16; }
void PSX(800122D8, GetClipEdges)(s32 *x0, s32 *x1, s32 *y0, s32 *y1) { const s32 *p = (s32 *)(SCRATCH + 0x60); *x0 = p[0] >> 16; *x1 = p[1] >> 16; *y0 = p[2] >> 16; *y1 = p[3] >> 16; }
/* copies the variables the model routines change to the fast memory, and back */
void PSX(80012304, BeginModels)(void) {
    VAR(u16, SCRATCH + 0x24) = 0; VAR(u32, SCRATCH + 0x40) = VAR(u32, 0x800B0A70); VAR(u32, SCRATCH + 0x44) = VAR(u32, 0x800B0D3C); VAR(u32, SCRATCH + 0x48) = VAR(u32, 0x800B0D54);
    VAR(u32, SCRATCH + 0x50) = VAR(u32, 0x800B0D20); VAR(u32, SCRATCH + 0x4C) = VAR(u32, 0x800B0E2C);
}
void PSX(80012364, EndModels)(void) { VAR(u32, 0x800B0E2C) = VAR(u32, SCRATCH + 0x4C); VAR(u32, 0x800B0D20) = VAR(u32, SCRATCH + 0x50); }
