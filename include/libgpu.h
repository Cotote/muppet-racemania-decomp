/* Sony libgpu (LIBGPU.H) primitive helpers, as the game used them */
#ifndef LIBGPU_H
#define LIBGPU_H
typedef struct { unsigned addr : 24; unsigned len : 8; unsigned char r0, g0, b0, code; } P_TAG;
#define setlen(p, _len)     (((P_TAG *)(p))->len = (unsigned char)(_len))
#define setcode(p, _code)   (((P_TAG *)(p))->code = (unsigned char)(_code))
#define setaddr(p, _addr)   (((P_TAG *)(p))->addr = (unsigned int)(_addr))
#define getaddr(p)          (unsigned int)(((P_TAG *)(p))->addr)
#define addPrim(ot, p)      setaddr(p, getaddr(ot)), setaddr(ot, p)
#endif
/* more LIBGPU.H helpers */
#ifndef LIBGPU_H_MORE
#define LIBGPU_H_MORE
#define getcode(p)          (unsigned char)(((P_TAG *)(p))->code)
#define setSemiTrans(p, abe) ((abe) ? setcode(p, getcode(p) | 0x02) : setcode(p, getcode(p) & ~0x02))
#define setPolyFT4(p)       setlen(p, 9), setcode(p, 0x2C)
#define setRGB0(p, _r0, _g0, _b0) (p)->r0 = _r0, (p)->g0 = _g0, (p)->b0 = _b0
#define setXYWH(p, _x0, _y0, _w, _h) \
    (p)->x0 = (_x0), (p)->y0 = (_y0), (p)->x1 = (_x0) + (_w), (p)->y1 = (_y0), \
    (p)->x2 = (_x0), (p)->y2 = (_y0) + (_h), (p)->x3 = (_x0) + (_w), (p)->y3 = (_y0) + (_h)
#define setUVWH(p, _u0, _v0, _w, _h) \
    (p)->u0 = (_u0), (p)->v0 = (_v0), (p)->u1 = (_u0) + (_w), (p)->v1 = (_v0), \
    (p)->u2 = (_u0), (p)->v2 = (_v0) + (_h), (p)->u3 = (_u0) + (_w), (p)->v3 = (_v0) + (_h)
#define setXY4(p, _x0, _y0, _x1, _y1, _x2, _y2, _x3, _y3) \
    (p)->x0 = (_x0), (p)->y0 = (_y0), (p)->x1 = (_x1), (p)->y1 = (_y1), \
    (p)->x2 = (_x2), (p)->y2 = (_y2), (p)->x3 = (_x3), (p)->y3 = (_y3)
#define setUV4(p, _u0, _v0, _u1, _v1, _u2, _v2, _u3, _v3) \
    (p)->u0 = (_u0), (p)->v0 = (_v0), (p)->u1 = (_u1), (p)->v1 = (_v1), \
    (p)->u2 = (_u2), (p)->v2 = (_v2), (p)->u3 = (_u3), (p)->v3 = (_v3)
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0; unsigned short clut;
    short x1, y1;
    unsigned char u1, v1; unsigned short tpage;
    short x2, y2;
    unsigned char u2, v2; unsigned short pad1;
    short x3, y3;
    unsigned char u3, v3; unsigned short pad2;
} POLY_FT4;
#endif
