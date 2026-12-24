#include "common.h"
/* UpdateRacerParts - for each of `n` karts: rebuilds the small rotation matrix of every moving part
 * (wheels, spinning bits - by the part's flag bits) and the kart's own body matrix. */
typedef struct { short m[9]; } Mat9;
typedef struct { u8 pad[0x22]; short ang; u8 pad24[6]; u16 flags; } Part;   /* 0x2C */
typedef struct {
    u8 pad0[0x10];
    Part parts[8];
    u8 nParts;
    u8 pad171[0x9B];
    Mat9 mats[8];           /* 0x20C */
    Mat9 body;              /* 0x29C */
    Mat9 extra;             /* 0x2AE */
    u8 pad2C0[0x198];
    u16 rx, ry, rz;         /* 0x458 */
    u8 pad45E[0x1E];
    short f47C;
    u8 pad47E[0x26];
    u8 f4A4, f4A5;
    u8 pad4A6[0xC];
    u8 f4B2;
    u8 pad4B3[0x51];
} Car;
extern Mat9 D_800A87B0;
extern void MakeMatrixX(short, Mat9 *);
extern void MakeMatrixY(short, Mat9 *);
extern void MakeMatrixZ(short, Mat9 *);
extern void MakeMatrixXY(short, short, Mat9 *);
extern void MakeMatrixYXZ(int, int, int, Mat9 *);

void UpdateRacerParts(Car *cars, short n) {
    short i, j;
    short a;
    short y;

    for (i = 0; i < n; i++, cars++) {
        if (cars->f4A4 != 0xFF) {
            for (j = 0; j < cars->nParts; j++) {
                if (cars->parts[j].flags & 0x38) {
                    if (cars->parts[j].flags & 8)
                        MakeMatrixX(cars->parts[j].ang, &cars->mats[j]);
                    else if (cars->parts[j].flags & 0x10)
                        MakeMatrixY(cars->parts[j].ang, &cars->mats[j]);
                    else
                        MakeMatrixZ(cars->parts[j].ang, &cars->mats[j]);
                } else if (cars->parts[j].flags & 0x40) {
                    cars->parts[j].ang = (-cars->f47C * 2) & 0xFFF;
                    MakeMatrixY(cars->parts[j].ang, &cars->mats[j]);
                } else {
                    a = 0;
                    if (!(cars->parts[j].flags & 0x80))
                        a = cars->parts[j].ang;
                    if (cars->parts[j].flags & 2) {
                        y = (cars->f47C * 2) & 0xFFE;
                    } else {
                        y = 0;
                        if (cars->parts[j].flags & 4)
                            y = (-cars->f47C * 2) & 0xFFE;
                    }
                    MakeMatrixXY(a, y, &cars->mats[j]);
                }
            }
        }
        if (cars->f4A5 != 0xFF) {
            y = cars->ry;
            if (cars->f4B2 == 0xE || cars->f4B2 == 0x20)
                y /= 2;
            MakeMatrixYXZ(cars->rx & 0xFFF, y & 0xFFF, cars->rz & 0xFFF, &cars->body);
            cars->extra = D_800A87B0;
        }
    }
}
