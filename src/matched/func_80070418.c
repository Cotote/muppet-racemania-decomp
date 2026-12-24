#include "names.h"
/* verify-rodata: 0x80023058 */
/* UpdateCamera - per-frame race camera update.
 * Picks a camera mode (c->mode at +0x64; a short switch on gMode with a 19-entry jump table at
 * 0x80023058, special cases for gCourse 0x1D/0x1E, intro/finish timers), optionally follows another
 * racer or a fixed point (gNumRacers, target tx/ty/tz), then a 13-entry jump table (0x800230A8) on the
 * mode computes the wanted eye position `pos`, look-at point `look` and smoothing speeds (orbit modes via
 * SamplePath, track-path chase via gPathSegments/gPathNodes, path following along p->f2DC, ...).
 * The eye is eased toward `pos` over gTicks sub-steps, clamped between floor/ceiling heights in mode 0,
 * pitch/yaw come from SquareRoot0/ratan2 (atan2) and are eased too, roll is added for some modes,
 * and the view vector (+0x20..0x24) is built from the sin/cos tables before MakeMatrixYXZ sets the matrix.
 * Notes: `n` is the shared short counter (path walk + all easing loops); `dd` is shared between the mode-0
 * distance and the mode-3 clamp; `n = 0` is written in both arms of the margin test (as in the original's
 * register priorities); `(lim = 0x1000000)` keeps the compare constant in a once-set register.
 * Matches byte-for-byte with: GCC 2.7.2 -O2 -G8, maspsx 2.56, GNU as -G0
 *   verify.py: EXACT UpdateCamera: all 9384 bytes identical at 0x80070418, plus 132 bytes of rodata at 0x80023058
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;

typedef struct { int x, y, z, pad; } VECTOR;
typedef struct { int x, y, z, n; } Seg;
typedef struct { int x, y, z; } P3;
typedef struct { int hdr; P3 e[1]; } P3Tbl;
typedef struct { u16 n; u8 pad[0x7E]; int f80; int f84; } Lvl;
typedef struct { short a; u8 pad[0x22]; } Path;
typedef struct { int x; int y; int z; int w; } Node;
typedef struct { short a, b; } S2;

typedef struct {
    u8 pad00[0x20];
    short f20;          /* 0x20 */
    short f22;
    short f24;
    short pad26;
    int x;              /* 0x28 */
    int y;
    int z;
    int x5;             /* 0x34 */
    int y5;
    int z5;
    u8 pad40[8];
    int f48;            /* 0x48 */
    int f4C;            /* 0x4C */
    short f50;          /* 0x50 */
    short f52;
    short f54;
    short pad56;
    u16 f58;            /* 0x58 */
    short pad5A;
    short f5C;          /* 0x5C */
    short f5E;
    short f60;
    short pad62;
    short mode;         /* 0x64 */
    short f66;
    short f68;
    u8 pad6A;
    u8 f6B;             /* 0x6B */
    u8 f6C;
    u8 pad6D;
    u8 f6E;             /* 0x6E */
} Camera;

typedef struct {
    int x, y, z;              /* 0x000 */
    u8 pad00C[0x182 - 0x00C];
    short f182;               /* 0x182 */
    short f184;
    short f186;
    short f188;
    short pad18A;
    u8 f18C[0x2DC - 0x18C];   /* 0x18C */
    Seg *f2DC;                /* 0x2DC */
    u8 pad2E0[0x38C - 0x2E0];
    int f38C;                 /* 0x38C */
    u8 pad390[4];
    int f394;                 /* 0x394 */
    u8 pad398[0x438 - 0x398];
    short f438;               /* 0x438 */
    short f43A;
    u8 pad43C[4];
    short f440;               /* 0x440 */
    u8 pad442[0x470 - 0x442];
    short f470;               /* 0x470 */
    u8 pad472[0x490 - 0x472];
    short f490;               /* 0x490 */
    u8 pad492[0x498 - 0x492];
    short f498;               /* 0x498 */
    short f49A;
    u8 pad49C[0x4A8 - 0x49C];
    u8 f4A8;                  /* 0x4A8 */
    u8 f4A9;
    u8 pad4AA[0x4BF - 0x4AA];
    u8 f4BF;                  /* 0x4BF */
    u8 pad4C0[0x4C7 - 0x4C0];
    u8 f4C7;                  /* 0x4C7 */
    u8 pad4C8[0x4D6 - 0x4C8];
    s8 f4D6;                  /* 0x4D6 */
    u8 pad4D7[0x4DF - 0x4D7];
    s8 f4DF;                  /* 0x4DF */
    u8 pad4E0[0x4F8 - 0x4E0];
    s8 f4F8;                  /* 0x4F8 */
    u8 pad4F9[0x4FE - 0x4F9];
    s8 f4FE;                  /* 0x4FE */
    u8 pad4FF[0x504 - 0x4FF];
} Player;

extern short gSinTable[];
extern S2 D_800AC038[];
extern u8 gCharacterGrid[][5];
extern short *gCosTable;
extern s8 D_800B074A;
extern u16 gMusicFlags;
extern short D_800B07E6;
extern short D_800B07F8;
extern s8 D_800B0803;
extern int D_800B0A54;
extern Node *gPathNodes;
extern int gCeilingFace;
extern int gTicks;
extern int gCeilingY;
extern int gGroundFace;
extern short D_800B0B20;
extern int gGroundY;
extern int D_800B0B6C;
extern int D_800B0B74;
extern int D_800B0B78;
extern int D_800B0B7C;
extern int D_800B0B80;
extern int D_800B0B88;
extern u8 *gRandomBytes;
extern u8 D_800B0BD2;
extern Path *gPathSegments;
extern int gCountdown;
extern int D_800B0C84;
extern int D_800B0C9C;
extern short gMode;
extern short gNumLaps;
extern short gNumRacers;
extern s8 gMenuCursor;
extern s8 D_800B0E25;
extern s8 D_800B0E38;
extern short D_800B0F3C;
extern int gCourse;
extern Player gRacers[];
extern int gChicken;
extern int D_800CB65C;
extern int D_800CB660;
typedef struct {
    Lvl *lvl;           /* 0x800D1C4C */
    u8 pad04[0x14];
    P3Tbl *tbl2;        /* 0x800D1C64 */
    u8 pad1C[8];
    int obj2;           /* 0x800D1C70 */
    int obj1;           /* 0x800D1C74 */
    P3Tbl *tbl1;        /* 0x800D1C78 */
    u8 pad30[8];
    u16 *p84;           /* 0x800D1C84 */
    u16 *p88;           /* 0x800D1C88 */
    u8 pad40[0x14];
    int obj3;           /* 0x800D1CA0 */
} Lv;
extern Lv D_800D1C4C;
#define D_800D1C64 D_800D1C4C.tbl2
#define D_800D1C70 D_800D1C4C.obj2
#define D_800D1C74 D_800D1C4C.obj1
#define D_800D1C78 D_800D1C4C.tbl1
#define D_800D1C84 D_800D1C4C.p84
#define D_800D1C88 D_800D1C4C.p88
#define D_800D1CA0 D_800D1C4C.obj3
#define LVL D_800D1C4C.lvl
extern VECTOR gRotated;
#define D_800DFD8C gRotated.y
#define D_800DFD90 gRotated.z

short D_800B078A;
short D_800B078C;
int D_800B0A88;
u16 D_800B0AE8;
int D_800B0D58;
s8 D_800B0DCC;
int D_800B0E50;

extern void MakeMatrixYXZ(int, int, int, Camera *);
extern void QueryGround(int, int, int);
extern void GetTrackEdgePoints(int, int, int, VECTOR *, VECTOR *);
extern void GetRailCamera(short, VECTOR *, VECTOR *);
extern void RotateOffset(int, int, int, void *);
extern void SamplePath(int, int, int, int, VECTOR *, int);
extern void WalkPathForward(int, int, int);
extern void WalkPathBack(int, int, int);
extern int rand(void);
extern int SquareRoot0(int);
extern int ratan2(int, int);
int abs(int);

#define APPROACH(f, t) \
    if ((t) < (f)) { (f) -= 0x20; if ((f) < (t)) (f) = (t); } \
    else if ((f) < (t)) { (f) += 0x20; if ((t) < (f)) (f) = (t); }

#define WRAP(d) \
    if ((d) > 0x800) (d) -= 0x1000; else if ((d) < -0x800) (d) += 0x1000;

void UpdateCamera(Camera *c, Player *p)
{
    VECTOR pos;
    VECTOR look;
    VECTOR c2;
    short div1;
    int margin;
    short old;
    u8 flag;
    short h;
    int tx;
    int ty;
    int tz;
    short r, g, b;
    short div2;
    int t, dx, dz, d, k2;
    int dd;
    int lo;
    int lim;
    int w;
    int d2;
    int y0;
    int ex;
    int yy;
    Player *q;
    short i, j;
    short pitch, roll, n;
    short yaw;
    short sd;

    flag = D_800D1C74 != 0;
    old = c->mode;
    if (flag && D_800D1C70) flag++;
    c->f6E = 0;
    c->mode = 0;
    pos.x = (D_800B0B6C + D_800B0B74) * 16;
    pos.y = (D_800B0B78 + D_800B0B7C) * 16;
    pos.z = (D_800B0B80 + D_800B0B88) * 16;
    if (gCountdown == 0) {
        c->f68 -= gTicks;
        if (c->f68 < 0) {
            c->f68 = 0;
            if (c->f66 == 4) { c->f66 = 5; c->f68 = 600; }
            else if (c->f66 == 5) { c->f66 = 6; c->f68 = 600; }
            else if (c->f66 == 6) c->f66 = -1;
        }
    }
    if (gCourse == 0x1D) {
        if (gMode == 0x15) c->mode = 1;
    } else if (gCourse == 0x1E) {
        switch (gMode) {
        case 16: c->mode = 1; break;
        case 12: c->mode = 5; break;
        case 13: c->mode = 6; break;
        case 14: c->mode = 7; break;
        }
    } else {
        switch (gMode) {
        case 0:
        case 17:
            c->mode = 1;
            break;
        case 18:
            c->mode = 11;
            break;
        case 1:
        case 2:
            c->mode = 0;
            if (D_800B0BD2) {
                if (c->f66 < 5) c->mode = 2;
                else if (c->f66 == 6) c->mode = 1;
            } else if (p->f4C7) {
                if (p->f4BF == gNumLaps || (D_800B07E6 && !D_800B0803)) c->mode = 2;
                else if (p->f38C > 180) {
                    if (p->f440 >= 1000) c->mode = 1;
                    else c->mode = 2;
                }
            }
            break;
        case 10:
            if (p->f4BF == gNumLaps || (D_800B07E6 && !D_800B0803)) c->mode = 2;
            else if (p->f38C > 180) {
                if (p->f440 >= 1000) c->mode = 1;
                else c->mode = 2;
            }
            break;
        }
        if (D_800D1C84 && D_800D1C88 && *D_800D1C84 == *D_800D1C88) {
            if (gMode == 0) c->mode = 9;
            else c->mode = 3;
        }
    }
    if (c->mode == 0 && gCountdown >= D_800B07F8) c->mode = 10;
    if (D_800B0E38 >= 7 && c->mode != 1) c->mode = 12;
    if (c->mode != old) c->f6E = 1;
    r = 0x20;
    g = 0x20;
    b = 0x20;
    div1 = 0x10;
    div2 = 0x10;
    if (gNumRacers) {
        q = p;
        if (c->mode == 10 && gMode == 7 && D_800B0DCC != -1) {
            p = &gRacers[gNumRacers + D_800B0DCC];
            q = p;
            goto follow;
        }
        if (c->mode == 0 && !p->f4C7 && p->f4FE != -1) {
            k2 = p->f4FE;
            if (k2 == 0x7F) {
                tx = gChicken;
                ty = D_800CB65C;
                tz = D_800CB660;
            } else if (k2 < 10) {
                q = &gRacers[k2];
                goto follow;
            } else {
                int *e;
                if (k2 < 30) { k2 -= 10; e = (int *)D_800D1C78 + k2 * 3; }
                else { k2 -= 30; e = (int *)D_800D1C64 + k2 * 3; }
                tx = e[1] << 5;
                ty = e[2] << 5;
                tz = e[3] << 5;
            }
        } else {
        follow:
            RotateOffset(q->f182, (short)(q->f184 - q->f188), q->f186, q->f18C);
            tx = q->x + gRotated.x;
            ty = q->y + D_800DFD8C;
            tz = q->z + D_800DFD90;
        }
    }
    h = p->f184 - p->f188;
    switch (c->mode) {
    case 11:
        if (c->mode != old) {
            c->f4C = rand();
            c->f6C = rand() / 16384;
            c->f6B = rand() / 16384;
            D_800B0D58 = 16;
        }
        if (D_800D1CA0) {
            if (c->f6B == 0) c->f4C = c->f4C + D_800B0D58 * gTicks;
            else c->f4C = c->f4C - D_800B0D58 * gTicks;
            c->f4C = c->f4C & 0x7FFF;
            SamplePath(D_800D1CA0, 0, 0, c->f4C, &pos, 1);
        } else {
            pos.x = 0;
            pos.y = -160000;
            pos.z = -160000;
        }
        r = 0x80;
        g = 0x80;
        b = 0x80;
        div1 = 8;
        div2 = 8;
        break;
    case 1:
        if (c->mode != old) {
            c->f4C = rand();
            if (gMode == 16) {
                c->f6C = 0;
                c->f6B = 1;
            } else {
                c->f6C = rand() / 16384;
                c->f6B = rand() / 16384;
            }
            if (flag) {
                t = D_800B0E50;
                if (t > 0x40000) t = 0x40000;
                else if (t < 0x20000) t = 0x20000;
                t -= 0x20000;
                t = 0x40000 - t;
                D_800B0D58 = t >> 14;
                D_800B0A88 = t >> 8;
                if (gCourse == 0x1E) D_800B0D58 *= 4;
            } else {
                D_800B0D58 = 8;
                D_800B0A88 = 0x200;
            }
        }
        if (flag) {
            if (c->f6B == 0) c->f4C = c->f4C + D_800B0D58 * gTicks;
            else c->f4C = c->f4C - D_800B0D58 * gTicks;
            c->f4C = c->f4C & 0x7FFF;
            SamplePath(D_800D1C74, 0, 0, c->f4C, &pos, 1);
            if (flag == 2) {
                if (c->f6C == 0) t = c->f4C + D_800B0A88;
                else t = c->f4C - D_800B0A88;
                SamplePath(D_800D1C70, 0, 0, t & 0x7FFF, &look, 1);
            }
        } else {
            pos.x = 0;
            pos.y = -160000;
            pos.z = -160000;
            look.x = 0;
            look.y = 0;
            look.z = 0;
        }
        r = 0x80;
        g = 0x80;
        b = 0x80;
        div1 = 8;
        div2 = 8;
        break;
    case 12:
        t = 0x1400;
        d2 = D_800B07F8;
        k2 = gCountdown;
        if (k2 >= d2) { k2 = (k2 - d2) * (t / 2); t -= k2 / 180; }
        pos.x = p->x;
        pos.y = p->y - (t << 5);
        pos.z = p->z;
        look.x = p->x;
        look.y = p->y;
        look.z = p->z;
        b = 0x100;
        if (gCountdown > 0) b = 0x40;
        g = b;
        r = g;
        break;
    case 5:
        pos.x = 0xA000;
        look.x = 0xA000;
        pos.z = -0x28000;
        r = 0x80;
        g = 0x40;
        b = 0x80;
        div1 = 8;
        div2 = 8;
        look.z = 0x20000;
        yy = gMenuCursor * 10000 - 25000;
        pos.y = yy << 5;
        look.y = yy << 5;
        break;
    case 6:
        dz = -918;
        {
            s8 e;
            ex = D_800B0E25 * 600 + 50000;
            e = gCharacterGrid[gMenuCursor][D_800B0E25];
            i = e;
            yy = gMenuCursor * 750 - 750;
            if ((gMusicFlags & 1) && D_800B074A == e) pos.z = (dz - 384) << 5;
            else pos.z = (dz - 640) << 5;
            r = 0x80;
            g = 0x40;
            b = 0x20;
            div1 = 8;
            div2 = 8;
            yy -= (D_800AC038[i].a + D_800AC038[i].b) / 2;
            pos.x = ex << 5;
            look.x = ex << 5;
            look.z = 0x20000;
            pos.y = yy << 5;
            look.y = yy << 5;
        }
        break;
    case 7:
        pos.x = p->x;
        if (LVL && LVL->n >= 6) {
            yy = (LVL->f80 << 5) + (p->f438 - p->f43A) / 2;
            t = (p->z >> 5) - LVL->f84;
            if (t > 0) t = 0;
            yy += t * 4;
        } else {
            yy = p->y + (p->f438 - p->f43A) / 2;
        }
        t = 3;
        if (p->f4F8 != -1) t = 1;
        r = 0x100;
        g = 0x40;
        b = 0x100;
        pos.y = yy - (t << 12);
        pos.z = p->z - (t << 14);
        div1 = 8;
        look.x = p->x;
        look.y = yy;
        look.z = p->z;
        div2 = 8;
        break;
    case 2:
        if (p->f4DF == 0) WalkPathForward(p->f498, p->f49A, 1);
        else WalkPathBack(p->f498, p->f49A, 1);
        if (c->f66 == -1) c->f68 = 0;
        dx = (p->x - c->x) >> 10;
        t = (p->y - c->y) >> 10;
        dz = (p->z - c->z) >> 10;
        if (D_800B0B20 == -1 || c->f68 != 0 || (c->f66 != -1 && dx * dx + t * t + dz * dz < 0x4000)) {
            pos.x = c->x;
            pos.y = c->y;
            pos.z = c->z;
        } else {
            dx = gPathNodes[gPathSegments[D_800B0B20].a + D_800B0F3C].x - gPathNodes[gPathSegments[p->f498].a + p->f49A].x;
            t = gPathNodes[gPathSegments[D_800B0B20].a + D_800B0F3C].y - gPathNodes[gPathSegments[p->f498].a + p->f49A].y;
            dz = gPathNodes[gPathSegments[D_800B0B20].a + D_800B0F3C].z - gPathNodes[gPathSegments[p->f498].a + p->f49A].z;
            d2 = SquareRoot0(dx * dx + t * t + dz * dz);
            if (d2 != 0) {
                t = 0x1000 / d2;
                if (d2 / 2 < 0x1000 % d2) t++;
                else if (t == 0) t = 1;
            } else {
                t = 1;
            }
            if (p->f4DF == 0) WalkPathForward(p->f498, p->f49A, t);
            else WalkPathBack(p->f498, p->f49A, t);
            {
                Path *e = (Path *)(D_800B0B20 * sizeof(Path) + (int)gPathSegments);
                pos.x = gPathNodes[e->a + D_800B0F3C].x << 5;
                pos.y = gPathNodes[e->a + D_800B0F3C].y << 5;
                pos.z = gPathNodes[e->a + D_800B0F3C].z << 5;
            }
            dx = (pos.x - c->x) >> 5;
            t = (pos.y - c->y) >> 5;
            dz = (pos.z - c->z) >> 5;
            if (c->f66 != -1 && dx * dx + t * t + dz * dz < (lim = 0x1000000)) {
                pos.x = c->x;
                pos.y = c->y;
                pos.z = c->z;
            } else {
                c->f6E = 1;
                QueryGround(pos.x, pos.y, pos.z);
                if (gCeilingFace) {
                    pos.y = gCeilingY - 0x2000;
                    if (D_800B0C84 && D_800B0C9C < gCeilingY) {
                        if (pos.y < D_800B0C9C + 0x2000) pos.y = (gCeilingY + D_800B0C9C) / 2;
                        else if (*gRandomBytes++ < 0x80) pos.y = D_800B0C9C + 0x2000;
                    }
                }
                c->f68 = 120;
            }
        }
        if (c->f66 == -1) {
            c->f68 = 120;
            c->f66 = 0;
        }
        if (pos.x != c->x || pos.y != c->y || pos.z != c->z) {
            div1 = 1;
            div2 = 1;
        } else {
            div1 = 8;
            div2 = 8;
        }
        break;
    case 3:
        if (gCountdown >= D_800B07F8) {
            t = 0x1000 - ((gCountdown - D_800B07F8) << 11) / 180;
        } else if (p->f4C7) {
            if (p->f38C < 180) t = 0x1000 - (p->f38C << 11) / 180;
            else t = 0x800;
        } else {
            t = 0x1000;
        }
        ex = p->x;
        dz = p->z;
        GetTrackEdgePoints(ex >> 5, dz >> 5, p->f490, &pos, &c2);
        p->f4A8 = D_800B0AE8;
        pos.y = p->y - D_800B078C * t / 128;
        dx = (pos.x - p->x) >> 5;
        dz = (pos.z - p->z) >> 5;
        d = SquareRoot0(dx * dx + dz * dz);
        dx = (c2.x - p->x) >> 5;
        dz = (c2.z - p->z) >> 5;
        p->f4A9 = (d << 7) / (d + SquareRoot0(dx * dx + dz * dz));
        dx = (c2.x - pos.x) >> 5;
        dz = (c2.z - pos.z) >> 5;
        d2 = SquareRoot0(dx * dx + dz * dz);
        dx = (dx << 12) / d2;
        dz = (dz << 12) / d2;
        if (d > 0x1C00) d = 0x1C00;
        dd = d - D_800B078A * t / 4096;
        if (dd < 0) dd = 0;
        b = 0x80;
        r = 0x80;
        g = 0x40;
        div1 = 16;
        div2 = 16;
        pos.x += (dd * dx) >> 7;
        pos.z += (dd * dz) >> 7;
        break;
    case 9:
        if (c->mode != old) {
            c->f58 = rand() / 8;
            c->f6B = rand() / 16384;
        }
        if (c->f6B) c->f58 = c->f58 + gTicks;
        else c->f58 = c->f58 - gTicks;
        c->f58 = c->f58 & 0xFFF;
        GetRailCamera(gSinTable[c->f58] / 4 + 0x4000, &pos, &look);
        r = 0x40;
        g = 0x40;
        b = 0x40;
        div1 = 0x20;
        div2 = 0x20;
        pos.y -= 0x8000;
        look.y += 0x8000;
        break;
    case 0:
        if (c->mode != old) c->f6B = rand() / 16384;
        margin = 0x5780;
        if (p->f2DC) {
            ex = (p->x - c->x) >> 5;
            dz = (p->z - c->z) >> 5;
            dd = SquareRoot0(ex * ex + dz * dz);
            if (dd <= 0x400 && gCountdown == 0) {
                margin = (0x800 - dd) * margin / 1024;
                n = 0;
            } else n = 0;
            j = 0;
            i = 0;
        next:
            while (j < p->f2DC[i].n) {
                n++;
                j++;
                if (n == 16) goto found;
            }
            j = 0;
            i++;
            goto next;
        found:
            pos.x = p->f2DC[i].x + (p->f2DC[i + 1].x - p->f2DC[i].x) * j / p->f2DC[i].n;
            pos.y = p->f2DC[i].y + (p->f2DC[i + 1].y - p->f2DC[i].y) * j / p->f2DC[i].n;
            pos.z = p->f2DC[i].z + (p->f2DC[i + 1].z - p->f2DC[i].z) * j / p->f2DC[i].n;
            r = 0x80;
            g = 0x60;
            b = 0x80;
            div1 = 8;
            div2 = 8;
            pos.y += h << 5;
            if (dd < 0x400) {
                r = 0;
                b = 0;
            } else if (dd < 0x800) {
                dd -= 0x400;
                r = (dd << 7) / 1024;
                b = (dd << 7) / 1024;
            }
        }
        break;
    case 10:
        if (c->mode != old) c->f6B = rand() / 16384;
        t = gCountdown - (D_800B07F8 + 60);
        if (t < 0) t = 0;
        dz = (t << 9) / 120;
        RotateOffset(0, 0, dz + 0x200, p->f18C);
        if (c->f6B) w = dz / 2;
        else w = -dz / 2;
        r = 0x40;
        g = 0x40;
        div1 = 8;
        c->f48 = w;
        b = 0x40;
        pos.x = tx + gRotated.x;
        div2 = 8;
        pos.y = ty + D_800DFD8C;
        pos.z = tz + D_800DFD90;
        break;
    }
    if (c->mode == 0 || c->mode == 2 || c->mode == 3 || c->mode == 10 || c->mode == 11 || c->mode == 7) {
        look.x = tx;
        look.y = ty;
        look.z = tz;
    }
    y0 = c->y;
    if (c->mode == 2 || c->mode != old) {
        c->x = pos.x;
        c->y = pos.y;
        c->z = pos.z;
        c->f5C = r;
        c->f5E = g;
        c->f60 = b;
    } else {
        n = gTicks;
        do {
            APPROACH(c->f5C, r);
            if (c->mode != 0) {
                APPROACH(c->f5E, g);
            }
            APPROACH(c->f60, b);
            c->x = c->x + (pos.x - c->x) * c->f5C / 1024;
            if (c->mode == 0) c->y = pos.y;
            else c->y = c->y + (pos.y - c->y) * c->f5E / 1024;
            c->z = c->z + (pos.z - c->z) * c->f60 / 1024;
        } while (--n > 0);
    }
    c->x5 = c->x >> 5;
    c->y5 = c->y >> 5;
    c->z5 = c->z >> 5;
    if (c->mode == 0) {
        pos.x = c->x;
        pos.y = c->y;
        pos.z = c->z;
        QueryGround(pos.x, pos.y, pos.z);
        if (gGroundFace) {
            if (D_800B0C84 && abs(pos.y - D_800B0C9C) < abs(pos.y - gGroundY)) {
                if (pos.y < (yy = D_800B0C9C + margin)) {
                    pos.y = yy;
                    if (D_800B0C9C < D_800B0A54 && D_800B0A54 - margin < pos.y)
                        pos.y = (D_800B0C9C + D_800B0A54) / 2;
                    else if (gCeilingY - margin < pos.y)
                        pos.y = (D_800B0C9C + gCeilingY) / 2;
                }
            } else {
                ex = pos.y;
                if ((yy = gGroundY - margin) < ex) pos.y = yy;
                lo = D_800B0A54 - margin;
                if (!(D_800B0C84 && D_800B0C9C < gGroundY && D_800B0A54 < D_800B0C9C) && lo < pos.y) {
                    pos.y = lo;
                    if (D_800B0C84 && D_800B0C9C < D_800B0A54 && lo < D_800B0C9C + margin)
                        pos.y = (D_800B0C9C + D_800B0A54) / 2;
                } else if (D_800B0C84 && D_800B0C9C < ex && pos.y < (yy = D_800B0C9C + margin)) {
                    pos.y = (D_800B0C9C + gGroundY) / 2;
                }
            }
        } else {
            pos.y -= margin + (h << 5);
        }
        if (c->mode != old) {
            c->f5E = g;
            y0 = pos.y;
        } else {
            n = gTicks;
            do {
                APPROACH(c->f5E, g);
                y0 = y0 + (pos.y - y0) * c->f5E / 1024;
            } while (--n > 0);
        }
        c->y = y0;
    }
    dx = (look.x - c->x) >> 7;
    dz = (look.z - c->z) >> 7;
    t = (look.y - c->y) >> 7;
    pitch = ratan2(abs(t), SquareRoot0(dx * dx + dz * dz));
    if (t < 0) pitch = -pitch;
    pitch &= 0xFFF;
    yaw = ratan2(dx, dz) & 0xFFF;
    if ((gCourse == 0x1E && c->mode != 7 && c->mode != 1) || D_800B0E38 >= 7) {
        yaw = 0;
        if (D_800B0E38 >= 7) {
            pitch = 0x400;
            c->f50 = pitch;
        } else {
            c->f50 = 0;
        }
        c->f52 = 0;
        c->f54 = 0;
    } else if (c->mode != old) {
        c->f50 = pitch;
        c->f52 = yaw;
    } else {
        n = gTicks;
        do {
            t = pitch - c->f50;
            WRAP(t);
            c->f50 = (c->f50 + t / div1) & 0xFFF;
            t = yaw - c->f52;
            WRAP(t);
            c->f52 = (c->f52 + t / div2) & 0xFFF;
        } while (--n > 0);
    }
    switch (c->mode) {
    case 1:
        roll = 0;
        if (flag && gCourse != 0x1D && gCourse != 0x1E) {
            sd = yaw - c->f52;
            WRAP(sd);
            if (c->f6B == c->f6C) roll = -sd * 4 & 0xFFF;
            else roll = sd * 4 & 0xFFF;
        } else {
            c->f54 = 0;
        }
        break;
    case 0:
    case 10:
        if (p->f4D6) {
            if (p->f4FE == -1) {
                sd = yaw - c->f52;
                WRAP(sd);
                roll = -sd * 3;
            } else {
                roll = 0;
            }
        } else if (p->f4FE == -1) {
            t = p->f470 + (p->f394 >> 3);
            if (c->mode == 0) roll = t / 2;
            else if (c->mode == 10) roll = c->f48 - t;
            else roll = -t / 2;
            if (c->mode != 10) {
                if (roll > 0x200) roll = 0x200;
                else if (roll < -0x200) roll = -0x200;
            }
        } else {
            roll = 0;
        }
        roll &= 0xFFF;
        break;
    default:
        roll = 0;
        break;
    }
    if (gCourse != 0x1E) {
        if (c->mode != old) {
            c->f54 = roll;
        } else {
            n = gTicks;
            do {
                dz = roll - c->f54;
                WRAP(dz);
                c->f54 = (c->f54 + dz / 16) & 0xFFF;
            } while (--n > 0);
        }
    }
    c->f22 = -(gSinTable[-c->f50 & 0xFFF] >> 2);
    dz = gCosTable[-c->f50 & 0xFFF] >> 2;
    c->f20 = dz * (gSinTable[c->f52 & 0xFFF] >> 2) / 4096;
    c->f24 = dz * (gCosTable[c->f52 & 0xFFF] >> 2) / 4096;
    MakeMatrixYXZ(c->f50, -c->f52 & 0xFFF, c->f54, c);
}
