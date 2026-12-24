/* shared by the C versions of the hand-written drawing routines */
#ifndef DRAW_H
#define DRAW_H
#include "../src/port.h"
#include <string.h> /* before the short names below */
#define d gte.d /* the 3D maths chip's data registers ... */
#define c gte.c /* ... and its settings */
#define VAR(T, addr) (*(T *)(addr)) /* a variable of the game, by address */
typedef struct { s16 m[3][3]; } Mat3;
typedef struct { s32 x, y, z; } Vec3;
typedef struct { s16 x, y, z, w; } SVec;
/* settings registers */
enum { ROT = 0, TRANS = 5, LIGHT = 8, BACK = 13, COLOUR = 16 };
/* data registers */
enum { IR0 = 8, IR1 = 9, SXY0 = 12, SXY1 = 13, SXY2 = 14, SZ1 = 17, OTZ = 7, RGBC = 6, RGB2 = 22, MAC0 = 24, MAC1 = 25, MAC2 = 26, MAC3 = 27 };
#define RTPS 0x0180001
#define RTPT 0x0280030
#define NCLIP 0x1400006
#define AVSZ3 0x158002D
#define AVSZ4 0x168002E
#define SQR0 0x0A00428u
#define GPF12 0x198003D
#define DPCL 0x0680029
#define MVMVA(mx, v, cv) (0x0400012 | 1 << 19 | (mx) << 17 | (v) << 15 | (cv) << 13) /* matrix 0 rot 1 light 2 colour; vector 3 = IR; add 0 trans 1 back 3 nothing */
static inline s32 lo(u32 v) { return (s16)v; }
static inline s32 hi(u32 v) { return (s32)v >> 16; }
static inline u32 pack(s32 a, s32 b) { return (a & 0xFFFF) | (u32)b << 16; }
#define SLOT 4 /* slots are counted 13, 26, 39 */
static inline void set_ir(s32 x, s32 y, s32 z) { d[IR1] = lo(x); d[IR1 + 1] = lo(y); d[IR1 + 2] = lo(z); }
static inline Vec3 mac(void) { Vec3 v; v.x = d[MAC1]; v.y = d[MAC2]; v.z = d[MAC3]; return v; }
static inline Vec3 mul(int mx, int cv, s32 x, s32 y, s32 z) { set_ir(x, y, z); gte_op(MVMVA(mx, 3, cv)); return mac(); }
static inline void set_mat(int reg, const Mat3 *m) { const u32 *p = (const u32 *)m; c[reg] = p[0]; c[reg + 1] = p[1]; c[reg + 2] = p[2]; c[reg + 3] = p[3]; c[reg + 4] = m->m[2][2]; }
static inline void set_diag(int reg, s32 x, s32 y, s32 z) { c[reg] = x; c[reg + 1] = 0; c[reg + 2] = y; c[reg + 3] = 0; c[reg + 4] = z; }
static inline void set_trans(int reg, Vec3 v) { c[reg] = v.x; c[reg + 1] = v.y; c[reg + 2] = v.z; }
static inline void set_v(int i, u32 xy, s32 z) { d[i * 2] = xy; d[i * 2 + 1] = lo(z); }
static inline void load_v(int i, const SVec *v) { set_v(i, *(const u32 *)v, v->z); }
static inline s32 iabs(s32 v) { return v < 0 ? -v : v; }
/* the lists the graphics chip draws from */
#define gPrimPtr VAR(u8 *, 0x800B0EEC)
#define gOrderTable VAR(u8 *, 0x800B0A70)
#define gDepthTable VAR(const u16 *, 0x800B0CA8) /* distance to place in the list, two entries per step */
#define gFarOtz VAR(s32, 0x800B0CD4)
#define gScratchCamera ((const Mat3 *)(SCRATCH + 0x394)) /* the camera's matrix, kept in the fast memory */
#define gSine ((const s16 *)0x800A88C0) /* 4096 steps a turn; +1024 = cosine */
void SetClipEdges(s32 x0, s32 x1, s32 y0, s32 y1);
static inline void link_prim(u32 *ot, u32 *prim, int words) { prim[0] = *ot + ((u32)words << 24); *ot = (u32)prim & 0xFFFFFF; }
#endif
