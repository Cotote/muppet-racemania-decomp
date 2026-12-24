/* verify-rodata: 0x80022F90 */
#include "common.h"
/* UseItem - a racer fires the item it holds: looks up the item type, plays its sound, then applies
 * it to every other racer it can hit (not finished, not shielded, settled). Each hit racer gets the item's
 * effect flags, scale animation and per-item parameters (some read from the item's byte script); hits can
 * also tick bonus counters, award collectables, and set a hit reaction on both racers. */
typedef struct {
    int x, y, z;                /* 0x000 */
    u16 pad0C;
    u16 ang;                    /* 0x00E */
    char pad10[0x176 - 0x10];
    short f176;                 /* 0x176 */
    char pad178[0x2E0 - 0x178];
    int f2E0;                   /* 0x2E0 */
    char pad2E4[0x300 - 0x2E4];
    int i0, i4, i8, iC, i10, i14, i18; /* 0x300 */
    int f31C;                   /* 0x31C */
    int pad320;
    int f324;                   /* 0x324 */
    int pad328;
    int f32C;                   /* 0x32C */
    char pad330[0x354 - 0x330];
    int flags;                  /* 0x354 */
    char pad358[0x414 - 0x358];
    short cur[3][2];            /* 0x414 */
    short prev[3][2];           /* 0x420 */
    short scale[3][2];          /* 0x42C */
    char pad438[0x43E - 0x438];
    short f43E;                 /* 0x43E */
    short pad440;
    short f442;                 /* 0x442 */
    short f444;                 /* 0x444 */
    short pad446;
    short f448;                 /* 0x448 */
    char pad44A[0x468 - 0x44A];
    short f468;                 /* 0x468 */
    char pad46A[0x492 - 0x46A];
    u16 f492;                   /* 0x492 */
    u16 f494;                   /* 0x494 */
    u16 f496;                   /* 0x496 */
    char pad498[0x4A6 - 0x498];
    u8 f4A6, f4A7;              /* 0x4A6 */
    char pad4A8[0x4B0 - 0x4A8];
    s8 f4B0;                    /* 0x4B0 */
    u8 f4B1;                    /* 0x4B1 */
    u8 f4B2;                    /* 0x4B2 */
    u8 f4B3;                    /* 0x4B3 */
    char pad4B4[0x4C7 - 0x4B4];
    u8 f4C7;                    /* 0x4C7 */
    char pad4C8[0x4D6 - 0x4C8];
    s8 f4D6;                    /* 0x4D6 */
    s8 f4D7;                    /* 0x4D7 */
    char pad4D8[0x4DD - 0x4D8];
    u8 f4DD;                    /* 0x4DD */
    char pad4DE[0x4E6 - 0x4DE];
    s8 f4E6, f4E7, f4E8;        /* 0x4E6 */
    char pad4E9[0x4F1 - 0x4E9];
    u8 f4F1;                    /* 0x4F1 */
    char pad4F2[0x4FC - 0x4F2];
    s8 f4FC;                    /* 0x4FC */
    char pad4FD[0x504 - 0x4FD];
} Racer;

typedef struct { u8 pad; u8 item; char pad2[18]; } ItemSlot;

void QueryGround(int, int, int);
void PlaySound(short, int, int, int);
short FindCharacterSlot(u8);

extern short gSinTable[];
typedef struct { short x, y, z; } Scale3;
extern Scale3 D_800AC0F8[];
extern ItemSlot D_800AC230[];
extern s8 D_800AC6C0[];
extern short *gCosTable;
extern short gModeFlags;
extern s8 D_800B07F4;
extern short D_800B07F6;
extern int gGroundFace;
extern int gGroundY;
extern u8 *gRandomBytes;
extern u8 D_800B0BD2;
extern short gNumExtraRacers;
extern short gMode;
extern short gNumRacers;
extern short gNumCameras;
extern u8 D_800B0E95;
extern Racer gRacers[];
extern u32 gVehicleUnlocks[][2];

static inline void Anim(Racer *r, int t) {
    r->f4A6 = 0;
    r->f4A7 = t;
    r->prev[0][0] = r->cur[0][0];
    r->prev[1][0] = r->cur[1][0];
    r->prev[2][0] = r->cur[2][0];
    r->prev[0][1] = r->cur[0][1];
    r->prev[1][1] = r->cur[1][1];
    r->prev[2][1] = r->cur[2][1];
}

static inline void TableAnim(Racer *r, int t) {
    int a, d;
    short ax, ay, az, bx, by, bz;

    a = (u8)(*gRandomBytes++ / 52);
    d = (u8)(*gRandomBytes++ / 52);
    ax = D_800AC0F8[a].x;
    ay = D_800AC0F8[a].y;
    az = D_800AC0F8[a].z;
    bx = D_800AC0F8[d].x;
    by = D_800AC0F8[d].y;
    bz = D_800AC0F8[d].z;
    if (ax != -1 && ay != -1 && az != -1) {
        r->scale[0][0] = ax;
        r->scale[1][0] = ay;
        r->scale[2][0] = az;
        r->prev[0][0] = r->cur[0][0];
        r->prev[1][0] = r->cur[1][0];
        r->prev[2][0] = r->cur[2][0];
    }
    if (bx != -1 && by != -1 && bz != -1) {
        r->scale[0][1] = bx;
        r->scale[1][1] = by;
        r->scale[2][1] = bz;
        r->prev[0][1] = r->cur[0][1];
        r->prev[1][1] = r->cur[1][1];
        r->prev[2][1] = r->cur[2][1];
    }
    r->f4A6 = 0;
    r->f4A7 = t;
}

void UseItem(Racer *self) {
    Racer *r;
    short i, fp;
    short full;                 /* normal size (0x1000 = 1.0) */
    short cnt;
    short k;
    int b;
    int a, d, ang;
    short e;

    D_800B07F4 = D_800AC230[self->f4B2].item;
    self->f4DD |= 1;
    D_800B07F6 = 0;
    D_800B0E95 = self->f4D7;
    if (D_800B07F4 == 16)
        i = 0x55;
    else if (D_800B07F4 == 18)
        i = 0x54;
    else if (D_800B07F4 == 22)
        i = 0x56;
    else {
        i = -1;
        if (D_800B07F4 == 2)
            i = 0x12;
    }
    if (i != -1)
        PlaySound(i, 0x1500, 0xA0, 0xA0);
    fp = 0;
    r = gRacers;
    cnt = 0;
    for (i = 0; i < gNumRacers + gNumExtraRacers; i++, r++) {
        r->f468 = 0;
        full = 0x1000;
        if (r != self && (r->f4D7 < gNumRacers || self->f4D7 < gNumRacers) && r->f4D6 == 0 && r->f43E < 1000 &&
            (r->f4E6 == -1 || r->f4B3 != 0) && r->f4E7 == -1 && r->f4E8 == -1 && r->f442 == full) {
            r->f4B3 = 0;
            if (self->f4C7 == 0 && r->f4C7 == 0) {
                if (self->f4D7 < gNumCameras && !(self->f496 & 1) && D_800B0BD2 == 0) {
                    k = FindCharacterSlot(r->f4B1);
                    if (k != -1) {
                        b = D_800AC6C0[k];
                        if (b != -1) {
                            if (!(gVehicleUnlocks[self->f4B2][b / 32] & (1 << (b & 0x1F)))) {
                                gVehicleUnlocks[self->f4B2][b / 32] |= 1 << (b & 0x1F);
                                cnt++;
                            }
                        }
                    }
                }
                if (gMode == 1) {
                    fp++;
                    self->f492++;
                    r->f494++;
                    if (gModeFlags == 0 || gModeFlags == 2 || gModeFlags == 0x10) {
                        self->f4FC = 0xF;
                        self->f4B0 = 0;
                        self->f444 = 1;
                        r->f4FC = 0xF;
                        r->f4B0 = 0;
                        r->f444 = -1;
                    }
                }
            }
            switch ((s8)(r->f4F1 = D_800B07F4)) {
            case 11:
                r->flags = 0x20100D;
                r->scale[0][0] = 0x400;
                r->scale[1][0] = 0x800;
                r->scale[2][0] = 0x2000;
                r->scale[0][1] = 0x400;
                r->scale[1][1] = 0x800;
                r->scale[2][1] = 0x2000;
                Anim(r, 0x3C);
                break;
            case 14:
                r->flags = 0x1001E;
                r->scale[0][0] = 0x400;
                r->scale[1][0] = 0x400;
                r->scale[2][0] = 0x400;
                r->scale[0][1] = 0x400;
                r->scale[1][1] = 0x400;
                r->scale[2][1] = 0x400;
                Anim(r, 0x3C);
                break;
            case 12:
                r->flags = 0x2020;
                r->i0 = r->x;
                r->i4 = r->f31C;
                r->i8 = r->z;
                r->iC = r->f2E0;
                break;
            case 6:
                r->flags = 0x40;
                r->scale[0][0] = full;
                r->scale[1][0] = full;
                r->scale[2][0] = full;
                r->scale[0][1] = 0x800;
                r->scale[1][1] = 0x1800;
                r->scale[2][1] = 0x800;
                Anim(r, 0x3C);
                r->i0 = r->f448 < 0 ? -0x80 : 0x80;
                r->i4 = 0;
                break;
            case 17:
                r->flags = 0x18C;
                r->scale[0][0] = 0x400;
                r->scale[1][0] = 0x400;
                r->scale[2][0] = 0x400;
                r->scale[0][1] = 0x400;
                r->scale[1][1] = 0x400;
                r->scale[2][1] = 0x400;
                Anim(r, 0x3C);
                r->i0 = *gRandomBytes++ >> 4;
                break;
            case 16:
                r->flags = 0x10000600;
                break;
            case 3:
                r->flags = 0x800;
                r->i0 = 0;
                r->i4 = 0;
                r->i8 = 0;
                break;
            case 18:
                r->flags = 0x1801C;
                TableAnim(r, 0x1E);
                break;
            case 15:
                r->flags = 0x6200C;
                a = (s8)*gRandomBytes++ * 4 + 0x400;
                e = a;
                if ((s8)*gRandomBytes++ < 0)
                    e = -a;
                ang = (u16)(r->ang + e) & 0xFFF;
                r->i0 = r->f324 + ((gSinTable[ang] * r->f176 * 3) >> 10);
                r->i4 = r->y;
                r->i8 = r->f32C + ((gCosTable[ang] * r->f176 * 3) >> 10);
                QueryGround(r->i0, r->f31C, r->i8);
                if (gGroundFace != 0)
                    r->i4 = gGroundY;
                r->iC = 0;
                r->i10 = ((s8)*gRandomBytes++ * 2) & 0xFFF;
                r->i14 = (s8)*gRandomBytes++ / 4;
                r->i18 = gGroundFace;
                break;
            case 1:
                r->flags = 0x244C;
                r->i0 = r->f448 < 0 ? -0x20 : 0x20;
                r->i4 = 0;
                TableAnim(r, 0x1E);
                r->i8 = 0;
                r->iC = 0xC00;
                break;
            case 8:
                r->flags = 0x08002000;
                break;
            case 7:
                r->flags = 0x70200C;
                r->iC = 0;
                break;
            case 0:
                r->flags = 0x11000400;
                break;
            case 4:
            case 19:
            case 20:
            case 23:
                r->flags = 0x20200C;
                break;
            case 21:
                r->flags = 0x0201001C;
                break;
            case 2:
                r->flags = 0x04202000;
                break;
            case 10:
                r->flags = 0x40;
                r->i0 = r->f448 < 0 ? -0x80 : 0x80;
                r->i4 = 0;
                break;
            case 5:
                r->flags = 0x2000;
                break;
            case 9:
                r->flags = 0x2000;
                break;
            case 13:
                r->flags = 0x2000;
                break;
            case 24:
                r->flags = 0x2000;
                break;
            case 22:
                r->flags = 0x1001C;
                r->scale[0][0] = 0x800;
                r->scale[1][0] = 0x800;
                r->scale[2][0] = 0x800;
                r->scale[0][1] = 0x2000;
                r->scale[1][1] = 0x2000;
                r->scale[2][1] = 0x2000;
                Anim(r, 0x3C);
                r->i0 = *gRandomBytes++ >> 4;
                break;
            }
        }
    }
    if (cnt != 0) {
        PlaySound(0x24, 5000, 0x80, 0x80);
        self->f4FC = 0xE;
        self->f4B0 = 0;
        self->f444 = cnt;
    } else if (fp != 0) {
        self->f4FC = 0xF;
        self->f4B0 = 0;
        self->f444 = fp;
    }
}
