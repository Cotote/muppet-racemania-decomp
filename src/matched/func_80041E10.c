#include "names.h"
int SquareRoot0(int);
int D_800B0EDC;
int D_800B0EE0;
int D_800B0EE4;

void ReflectVector(int x, int y, int z, short vx, short vy, short vz) {
    int len;
    short nx, ny, nz;
    int d;

    len = SquareRoot0(x * x + y * y + z * z) + 1;
    nx = (x << 12) / len;
    ny = (y << 12) / len;
    nz = (z << 12) / len;
    d = (-nx * vx + -ny * vy + -nz * vz) / 4096;
    if (d < 0) {
        D_800B0EDC = x;
        D_800B0EE0 = y;
        D_800B0EE4 = z;
        return;
    }
    D_800B0EDC = vx * d / 2048 + nx;
    D_800B0EE0 = vy * d / 2048 + ny;
    D_800B0EE4 = vz * d / 2048 + nz;
    D_800B0EDC = D_800B0EDC * len / 4096;
    D_800B0EE0 = D_800B0EE0 * len / 4096;
    D_800B0EE4 = D_800B0EE4 * len / 4096;
}
