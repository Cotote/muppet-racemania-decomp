#include "names.h"
/* AimAt - aims the camera at (x, y, z): sets yaw (gAimYaw) and pitch (gAimPitch). */
int ratan2(int, int);
extern short gSinTable[];
extern short *gCosTable;
short gAimYaw;
short gAimPitch;

/* aims the camera at (x, y, z): sets yaw and pitch */
void AimAt(int x, int y, int z) {
    int ny = -y;
    short yaw;
    int s, c;
    int ry;

    yaw = -ratan2(z, ny) & 0xFFF;
    c = gCosTable[yaw] >> 2;
    s = gSinTable[yaw] >> 2;
    gAimYaw = yaw;
    ry = (ny * c - z * s) / 4096;
    z = (ny * s + z * c) / 4096;
    gAimPitch = ratan2(x, ry) & 0xFFF;
}
