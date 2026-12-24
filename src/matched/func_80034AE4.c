#include "common.h"
/* ResetCameraMatrix - camera reset: copies the base matrix, clears the shake values, sets the GTE rotation
 * and a zero translation. The original calls SetRotMatrix with ONE argument (the struct copy then
 * loads its own source address, which is why it moves 3 words at a time). */
typedef struct { int vx, vy, vz, pad; } VECTOR;
void func_80011A14(int, short, short);
void TransMatrix(MATRIX *, VECTOR *);
void SetRotMatrix();
void SetTransMatrix(MATRIX *);
extern int D_800B0C64;
extern short D_800B0C82;
short D_800B0D24;
short D_800B0D70;
extern short D_800B0DB0;
short D_800B0F32;
extern MATRIX D_800C3008;

void ResetCameraMatrix(void) {
    MATRIX unused1, unused2; /* unused locals in the original: they only reserve stack */
    short unused3[4];
    VECTOR v;
    MATRIX unused4;
    MATRIX m;
    MATRIX t;

    m = D_800C3008;
    D_800B0D70 = 0;
    D_800B0F32 = 0;
    D_800B0D24 = 0;
    SetRotMatrix(&m);
    v.vx = 0;
    v.vy = 0;
    v.vz = 0;
    TransMatrix(&t, &v);
    SetTransMatrix(&t);
    func_80011A14(D_800B0C64, D_800B0C82, D_800B0DB0);
}
