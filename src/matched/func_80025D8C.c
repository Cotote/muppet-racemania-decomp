#include "common.h"
/* UpdateRacerPoses - per-frame racer pose: builds each racer's body matrices (mtx, 1AC, 1CC, 1EC), the
 * attachment-point positions (6 wheels/parts at 0x14, 3 extra points at 0x11C). */
typedef struct { short vx, vy, vz, pad; } SVec;
typedef struct { int vx, vy, vz, pad; } Vec;
typedef struct { int x, px, y, py, z, pz; short ox, oy, oz; u8 pad[0x2C - 0x1E]; } Part;
typedef struct { int x, y, z; short ox, oy, oz; u8 pad[6]; } Pt;
typedef struct {
    int x, y, z;
    short f0C, f0E, f10;
    u8 pad12[2];
    Part w[6];              /* 0x014 */
    Pt q[3];                /* 0x11C */
    u8 pad164[0x170 - 0x164];
    u8 n2, n1, n3;          /* 0x170 */
    u8 pad173[0x180 - 0x173];
    short f180, f182, f184, f186;
    u8 pad188[4];
    MATRIX mtx;             /* 0x18C */
    MATRIX m1AC;
    MATRIX m1CC;
    MATRIX m1EC;
    u8 pad20C[0x30C - 0x20C];
    short f30C;
    u8 pad30E[0x324 - 0x30E];
    int f324, f328, f32C;
    int f330, f334, f338, f33C, f340, f344;
    int f348;
    u8 pad34C[0x354 - 0x34C];
    int f354;
    u8 pad358[0x442 - 0x358];
    short f442;
    u8 pad444[0x450 - 0x444];
    short f450, f452, f454, f456;
    u8 pad458[0x46A - 0x458];
    short f46A, f46C, f46E;
    u8 pad470[0x4A5 - 0x470];
    u8 f4A5;
    u8 pad4A6[0x504 - 0x4A6];
} Racer;
typedef struct { u8 pad[4]; short f4; } Model;
typedef struct { u8 pad[0x6C]; } Skel;

extern short gMode;
extern s8 D_800B07CB;
extern u8 D_800B07D4;
extern short gSinTable[];
extern short *gCosTable;
extern Vec gRotated;
extern Vec D_800E3DC0;
extern Model *gModelGroups[];
extern Skel D_800BC6C0[];
extern void MakeMatrixYXZ(int, int, int, MATRIX *);
extern void ScaleMatrix(MATRIX *, short, short, short);
extern void MakeRacerMatrix(SVec *, MATRIX *, Racer *);
extern void MulMatrix0(MATRIX *, void *, MATRIX *);
extern void MakeMatrixZY(short, short, MATRIX *);
extern void RotateOffset(int, int, int, MATRIX *);
extern void GetModelPartPos(int, int);

/* the do/while(0) macro wrapper is needed for the register allocation (loop notes) */
#define SCALE(m, s, f) do { ScaleMatrix(m, s, (f) ? (short)((s) * 0xC00 / 4096) : (s), s); } while (0)

void UpdateRacerPoses(Racer *p, short n) {
    MATRIX rm;
    SVec ang;
    int flag, f;
    short i, k;
    short d;
    Part *w;
    Pt *q;
    short s, c;

    f = 0;
    if (gMode == 0 || gMode == 0x11) f = 1;
    if (n > 0) {
        i = 0;
        flag = f;
        do {
        if (D_800B07CB != 0 || flag) {
            MakeMatrixYXZ(p->f0C, D_800B07D4 * 16, 0, &p->mtx);
            SCALE(&p->mtx, p->f442, flag);
        } else {
            ang.vx = p->f0C & 0xFFF;
            ang.vy = (p->f0E + 0x800) & 0xFFF;
            ang.vz = p->f10 & 0xFFF;
            MakeRacerMatrix(&ang, &p->mtx, p);
        }
        if (p->f354 & 0x400000) {
            s = gSinTable[p->f30C] >> 2;
            c = gCosTable[p->f30C] >> 2;
            rm.m[0][0] = 0x1000;
            rm.m[1][0] = 0;
            rm.m[2][0] = 0;
            rm.m[0][1] = 0;
            rm.m[0][2] = 0;
            rm.m[2][1] = s;
            rm.m[1][1] = c;
            rm.m[1][2] = -s;
            rm.m[2][2] = c;
            MulMatrix0(&p->mtx, &rm, &p->mtx);
        }
        RotateOffset(0, p->f348 * (0x80 - p->f180) / 0x8000, 0, &p->mtx);
        d = 0x80 - p->f180;
        p->f46A = gRotated.vx;
        p->f46C = gRotated.vy;
        p->f46E = gRotated.vz;
        ang.vx = (p->f450 * d / 128) & 0xFFF;
        ang.vz = (p->f452 * d / 128) & 0xFFF;
        MakeMatrixZY(ang.vz, ang.vx, &rm);
        MulMatrix0(&p->mtx, &rm, &p->m1AC);
        ang.vx = p->f454 & 0xFFF;
        ang.vz = p->f456 & 0xFFF;
        MakeMatrixZY(ang.vz, ang.vx, &rm);
        MulMatrix0(&p->m1AC, &rm, &p->m1CC);
        MulMatrix0(&p->m1CC, &D_800BC6C0[gModelGroups[p->f4A5]->f4], &p->m1EC);
        p->f334 = p->f330;
        p->f33C = p->f338;
        p->f344 = p->f340;
        RotateOffset(p->f182, p->f184, p->f186, &p->m1AC);
        p->f330 = p->x + p->f46A + gRotated.vx;
        p->f338 = p->y + p->f46C + gRotated.vy;
        p->f340 = p->z + p->f46E + gRotated.vz;
        GetModelPartPos(p->f4A5, 0);
        RotateOffset(D_800E3DC0.vx, D_800E3DC0.vy, D_800E3DC0.vz, &p->m1CC);
        p->f324 = p->f330 + gRotated.vx;
        p->f328 = p->f338 + gRotated.vy;
        p->f32C = p->f340 + gRotated.vz;
        w = p->w;
        for (k = 0; k < p->n1; k++, w++) {
            w->px = w->x;
            w->py = w->y;
            w->pz = w->z;
            RotateOffset(w->ox, 0, w->oz, &p->mtx);
            w->x = p->x + gRotated.vx;
            w->y = p->y + gRotated.vy;
            w->z = p->z + gRotated.vz;
        }
        for (; k < p->n2; k++, w++) {
            w->px = w->x;
            w->py = w->y;
            w->pz = w->z;
            RotateOffset(w->ox, w->oy, w->oz, &p->mtx);
            w->x = p->x + p->f46A + gRotated.vx;
            w->y = p->y + p->f46C + gRotated.vy;
            w->z = p->z + p->f46E + gRotated.vz;
        }
        q = p->q;
        for (k = 0; k < p->n3; k++, q++) {
            RotateOffset(q->ox, q->oy, q->oz, &p->m1AC);
            q->x = p->x + p->f46A + gRotated.vx;
            q->y = p->y + p->f46C + gRotated.vy;
            q->z = p->z + p->f46E + gRotated.vz;
        }
            i++; p++;
        } while (i < n);
    }
}
