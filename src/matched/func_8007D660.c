/* Four sprite draws per racer: one per wheel, then one each placed with matrices m[1], m[2] and m[3].
 * verify-sdata: 0x800B07B4
 * The bytes E2 40 10 07 at 0x800B07B4 are not a table in the source. They are GCC's own constant pool for the u8 variables
 * u, v, w/h and clut: with no register free, reload has to fetch them from memory with lbu. */
#include "common.h"
typedef struct { int x, y, z, pad; } VECTOR;
typedef struct { short x, y, z; char pad6[4]; short f0A; char padC[0x20]; } Wheel;
typedef struct { u8 r, g, b, pad; } Col4;
typedef struct { u8 c[0x14]; } Col20;
typedef struct {
    int x, y, z;            /* 0x000 */
    short f0C;
    short yaw;              /* 0x00E */
    char pad10[0x1C];
    Wheel wheel[7];         /* 0x02C */
    char pad160[4];
    short f164, f166, f168, f16A;
    char pad16C[2];
    u16 f16E;
    char pad170;
    u8 nWheels;             /* 0x171 */
    char pad172[0x12];
    short f184;
    char pad186[2];
    short f188, f18A;
    MATRIX m[4];            /* 0x18C */
    char pad20C[0x118];
    int f324, f328, f32C;
    int f330;
    char pad334[4];
    int f338;
    char pad33C[4];
    int f340;
    char pad344[0x10];
    int flags;              /* 0x354 */
    char pad358[0xBC];
    short f414, f416, f418, f41A, f41C, f41E;
    char pad420[0x22];
    short f442;
    char pad444[0x26];
    short f46A, f46C, f46E;
    char pad470[0x41];
    u8 kind;                /* 0x4B1 */
    u8 f4B2;
} Player;
typedef struct { char pad[0x52]; u16 f52; } Cam;
extern Col20 D_800AC224[];
extern Col4 gVehicleInfo[];
extern Cam *gCamera;
extern VECTOR gRotated;
extern int D_800DFD80[];
extern int D_800DFD8C[], D_800DFD90[];
void AddSprite3D();
int abs(int);

void AddRacerShadows(Player *p) {
    short i;
    u8 u;
    u8 v;
    u8 w;
    u8 h;
    u8 clut;
    short r;
    short g;
    short b;
    short t;
    short f164;
    short f166;
    short f168;
    short f16A;
    short cx;
    short cz;
    short len;
    short lenZ;
    int k1;
    int k2;
    u8 *col;
    u16 ground;
    short height;
    short len2;
    short width;
    int x;
    int y;
    int z;
    int y3;
    int y4;
    int prod;
    short e;

    if (p->flags & 0x08000000)
        return;
    u = 0xE2;
    v = 0x40;
    w = 16;
    h = 16;
    clut = 7;
    b = 0;
    if (p->kind == 4) {
        r = 0xC6;
        g = 0x20;
        b = 0x18;
    } else {
        g = 0;
        r = 0;
    }
    for (i = 0; i < p->nWheels; i++) {
        int x, y, z;
        t = p->wheel[i].f0A * p->f442 / 4096;
        x = -p->wheel[i].x;
        y = p->wheel[i].y;
        z = -p->wheel[i].z;
        gRotated.x = (x * p->m[0].m[0][0] + y * p->m[0].m[0][1] + z * p->m[0].m[0][2]) >> 7;
        D_800DFD8C[0] = (x * p->m[0].m[1][0] + y * p->m[0].m[1][1] + z * p->m[0].m[1][2]) >> 7;
        D_800DFD90[0] = (x * p->m[0].m[2][0] + y * p->m[0].m[2][1] + z * p->m[0].m[2][2]) >> 7;
        AddSprite3D((p->x + D_800DFD80[2]) >> 5, (p->y + D_800DFD80[3]) >> 5, (p->z + D_800DFD80[4]) >> 5, t,
                      t * 10 / 8, 0, 0, u, v, w - 1, h - 1, r, g, b, 0x15, clut, 0x160, 0);
    }
    e = p->yaw - gCamera->f52;
    if (e > 0x800)
        e -= 0x1000;
    else if (e < -0x800)
        e += 0x1000;
    e = abs(e);
    e = abs(0x400 - e);
    f164 = p->f164;
    f166 = p->f166;
    f168 = p->f168;
    f16A = p->f16A;
    cx = (f164 + f166) / 2;
    cz = (f168 + f16A) / 2;
    len = abs(f166 - f164);
    lenZ = abs(f16A - f168);
    if (p->nWheels != 0) {
        len = len * 3 / 4;
        lenZ = lenZ * 7 / 8;
    }
    k1 = len * e / 1024;
    k2 = lenZ * (0x400 - e) / 1024;
    col = (u8 *)&gVehicleInfo[p->kind];
    ground = p->f16E;
    height = abs(p->f184) - ground;
    len2 = height;
    width = ((short)k1 + (short)k2) / 2;
    r = col[0] * p->f414 / 4096;
    if (r >= 0x100)
        r = 0xFF;
    g = col[1] * p->f418 / 4096;
    if (g >= 0x100)
        g = 0xFF;
    b = col[2] * p->f41C / 4096;
    if (b >= 0x100)
        b = 0xFF;
    x = -(short)cx;
    y = -((short)ground + height / 2);
    z = -(short)cz;
    gRotated.x = (x * p->m[1].m[0][0] + y * p->m[1].m[0][1] + z * p->m[1].m[0][2]) >> 7;
    D_800DFD8C[0] = (x * p->m[1].m[1][0] + y * p->m[1].m[1][1] + z * p->m[1].m[1][2]) >> 7;
    D_800DFD90[0] = (x * p->m[1].m[2][0] + y * p->m[1].m[2][1] + z * p->m[1].m[2][2]) >> 7;
    if (p->kind == 7)
        len2 = height * 2;
    AddSprite3D((p->x + D_800DFD80[2] + p->f46A) >> 5, (p->y + D_800DFD80[3] + p->f46C) >> 5, (p->z + D_800DFD80[4] + p->f46E) >> 5, width * (p->f442 << 1) / 8192, len2 * (p->f442 << 1) / 12288, 0, 0, u, v, w - 1, h - 1, r, g, b, 0x15, clut, 0x160, 0);

    col = D_800AC224[p->f4B2].c;
    len = abs(p->f188);
    r = col[0] * p->f416 / 4096;
    if (r >= 0x100)
        r = 0xFF;
    g = col[1] * p->f41A / 4096;
    if (g >= 0x100)
        g = 0xFF;
    b = col[2] * p->f41E / 4096;
    if (b >= 0x100)
        b = 0xFF;
    y3 = -len / 2;
    prod = y3 * p->m[2].m[0][1];
    gRotated.x = prod >> 7;
    prod = y3 * p->m[2].m[1][1];
    D_800DFD8C[0] = prod >> 7;
    prod = y3 * p->m[2].m[2][1];
    D_800DFD90[0] = prod >> 7;
    AddSprite3D((p->f330 + D_800DFD80[2]) >> 5, (p->f338 + D_800DFD80[3]) >> 5, (p->f340 + D_800DFD80[4]) >> 5,
                  len * ((p->f442 << 2) + p->f442) / 40960, len * (p->f442 << 2) / 32768, 0, 0, u, v + (w >> 2),
                  w - 1, (h >> 1) - 1, r, g, b, 0x15, clut, 0x160, 0);

    len = abs(p->f18A);
    len2 = len;
    if (p->f4B2 == 3 || p->f4B2 == 0x28)
        len /= 2;
    col = &D_800AC224[p->f4B2].c[3];
    r = col[0] * p->f416 / 4096;
    if (r >= 0x100)
        r = 0xFF;
    g = col[1] * p->f41A / 4096;
    if (g >= 0x100)
        g = 0xFF;
    b = col[2] * p->f41E / 4096;
    if (b >= 0x100)
        b = 0xFF;
    y4 = -len2 / 2;
    prod = y4 * p->m[3].m[0][1];
    gRotated.x = prod >> 7;
    prod = y4 * p->m[3].m[1][1];
    D_800DFD8C[0] = prod >> 7;
    prod = y4 * p->m[3].m[2][1];
    D_800DFD90[0] = prod >> 7;
    AddSprite3D((p->f324 + D_800DFD80[2]) >> 5, (p->f328 + D_800DFD8C[0]) >> 5, (p->f32C + D_800DFD90[0]) >> 5,
                  len * (p->f442 << 2) / 32768, len2 * ((p->f442 << 2) + p->f442) / 32768, 0, 0, u, v, w - 1, h - 1, r, g, b, 0x15, clut,
                  0x160, 0);
}
