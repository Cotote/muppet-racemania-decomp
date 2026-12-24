#include "common.h"
/* InitRacer - racer init: clears the racer, picks its kind/tint (random if 0xFF), copies its stats
 * block and wheel table, places it on the start grid from the track's node table (place = grid slot),
 * and resets lap, damage, camera, shadow and steering state.
 * Matching notes: the long init block after UpdateRacerTilt is scheduled by GCC 2.7's list scheduler, which
 * flushes its pending memory references every 32 or so - so the statement ORDER there is what it is to
 * hit the same flush points (found with a coarse-unit restart search). */
typedef struct { short a, b; } Pair;
typedef struct { short m[3][3]; } SMat;
typedef struct { int x, y, z, f; } Mark;
typedef struct { int x, y, z, x2, y2, z2; } Node;
typedef struct { u16 n; u16 pad; Node e[1]; } NodeTbl;
typedef struct { char pad[8]; short x, y, z; } Cam8;
typedef struct {
    short x; /* 0x0 */
    short y; /* 0x2 */
    short z; /* 0x4 */
    short f6; /* 0x6 */
    char pad8[0x2];
    short fA; /* 0xA */
    char padC[0x2];
    u16 fE; /* 0xE */
    char pad10[0x1C];
} Wheel;
typedef struct {
    int f0;
    char pad4[0x14];
    Wheel wheel[7]; /* 0x18 */
    char pad14C[0x4];
    short f164; /* 0x150 */
    short f166; /* 0x152 */
    short f168; /* 0x154 */
    short f16A; /* 0x156 */
    char pad158[0x2];
    u16 f16E; /* 0x15A */
    u8 f170; /* 0x15C */
    u8 f171; /* 0x15D */
    char pad15E[0x3];
    u8 f175; /* 0x161 */
    char pad162[0x2];
    short f178; /* 0x164 */
    short f17A; /* 0x166 */
    short f17C; /* 0x168 */
    short f17E; /* 0x16A */
    short f180; /* 0x16C */
    char pad16E[0x2];
    short f184; /* 0x170 */
    char pad172[0x2];
} Stats;
typedef struct {
    int x; /* 0x0 */
    int y; /* 0x4 */
    int z; /* 0x8 */
    u16 fC; /* 0xC */
    short angle; /* 0xE */
    u16 f10; /* 0x10 */
    char pad12[0x2];
    Stats st; /* 0x14 */
    Pair f188; /* 0x188 */
    MATRIX m[4]; /* 0x18C */
    SMat f20C[7]; /* 0x20C */
    char pad28A[0x12];
    SMat f29C[2]; /* 0x29C */
    char pad2C0[0x12];
    short f2D2; /* 0x2D2 */
    char pad2D4[0x4];
    short f2D8; /* 0x2D8 */
    char pad2DA[0x2];
    Mark *f2DC; /* 0x2DC */
    void *f2E0; /* 0x2E0 */
    char pad2E4[0x4];
    int f2E8; /* 0x2E8 */
    int f2EC; /* 0x2EC */
    int f2F0; /* 0x2F0 */
    char pad2F4[0x28];
    int f31C; /* 0x31C */
    int f320; /* 0x320 */
    char pad324[0xC];
    int f330; /* 0x330 */
    int f334; /* 0x334 */
    int f338; /* 0x338 */
    int f33C; /* 0x33C */
    int f340; /* 0x340 */
    int f344; /* 0x344 */
    char pad348[0x58];
    int f3A0; /* 0x3A0 */
    char pad3A4[0x14];
    int f3B8; /* 0x3B8 */
    char pad3BC[0x56];
    short f412; /* 0x412 */
    short ca[6]; /* 0x414 */
    short cb[6]; /* 0x420 */
    short cc[6]; /* 0x42C */
    short f438; /* 0x438 */
    char pad43A[0x8];
    short f442; /* 0x442 */
    char pad444[0x8];
    short f44C; /* 0x44C */
    char pad44E[0x2];
    short f450; /* 0x450 */
    short f452; /* 0x452 */
    char pad454[0x2A];
    short f47E; /* 0x47E */
    char pad480[0x8];
    short f488; /* 0x488 */
    char pad48A[0x6];
    short f490; /* 0x490 */
    char pad492[0x4];
    u16 f496; /* 0x496 */
    short f498; /* 0x498 */
    short f49A; /* 0x49A */
    char pad49C[0x6];
    short f4A2; /* 0x4A2 */
    u8 f4A4; /* 0x4A4 */
    u8 f4A5; /* 0x4A5 */
    char pad4A6[0x3];
    u8 f4A9; /* 0x4A9 */
    char pad4AA[0x7];
    u8 kind; /* 0x4B1 */
    u8 f4B2; /* 0x4B2 */
    char pad4B3[0x1];
    u8 f4B4; /* 0x4B4 */
    char pad4B5[0x3];
    u8 f4B8; /* 0x4B8 */
    char pad4B9[0x5];
    u8 f4BE; /* 0x4BE */
    char pad4BF[0x1];
    u8 f4C0; /* 0x4C0 */
    u8 f4C1; /* 0x4C1 */
    char pad4C2[0x8];
    u8 f4CA; /* 0x4CA */
    char pad4CB[0x1];
    u8 f4CC; /* 0x4CC */
    u8 f4CD; /* 0x4CD */
    u8 f4CE; /* 0x4CE */
    u8 f4CF; /* 0x4CF */
    s8 f4D0; /* 0x4D0 */
    s8 f4D1; /* 0x4D1 */
    s8 f4D2; /* 0x4D2 */
    s8 f4D3; /* 0x4D3 */
    s8 f4D4; /* 0x4D4 */
    s8 f4D5; /* 0x4D5 */
    char pad4D6[0x1];
    s8 index; /* 0x4D7 */
    s8 f4D8; /* 0x4D8 */
    char pad4D9[0x1];
    u8 f4DA; /* 0x4DA */
    char pad4DB[0x4];
    u8 f4DF; /* 0x4DF */
    u8 f4E0; /* 0x4E0 */
    char pad4E1[0x2];
    s8 f4E3; /* 0x4E3 */
    s8 f4E4; /* 0x4E4 */
    char pad4E5[0x1];
    s8 f4E6; /* 0x4E6 */
    s8 f4E7; /* 0x4E7 */
    s8 f4E8; /* 0x4E8 */
    char pad4E9[0x5];
    s8 f4EE; /* 0x4EE */
    char pad4EF[0x2];
    s8 f4F1; /* 0x4F1 */
    s8 f4F2; /* 0x4F2 */
    char pad4F3[0x1];
    u8 f4F4; /* 0x4F4 */
    char pad4F5[0x3];
    s8 f4F8; /* 0x4F8 */
    s8 f4F9; /* 0x4F9 */
    char pad4FA[0x2];
    s8 f4FC; /* 0x4FC */
    char pad4FD[0x1];
    s8 f4FE; /* 0x4FE */
    char pad4FF[0x3];
    u8 f502; /* 0x502 */
    char pad503[0x1];
} Racer;extern Racer gRacers[];
extern NodeTbl *D_800D1C4C;
extern short gMode, gEvent, D_800B07E6, gNumRacers, gNumCameras;
extern u16 gModeFlags;
extern s8 *gRandomBytes;
extern int D_800B0B6C, D_800B0B74, D_800B0B78, D_800B0B7C, D_800B0B80, D_800B0B88;
extern int gGroundY;
extern u16 D_800B0AE4, gAimYaw, gAimPitch;
extern Cam8 *gGroundFace;
extern SMat D_800A87B0;
extern void *D_800D1C5C;
extern u8 D_800D1560[], D_800C3028[];
extern Stats gVehicleTable[];
extern Pair D_800AC038[];
extern Mark D_800D4098[][12];
extern short gSinTable[];
extern short *gCosTable;
void memset(void *, int, int);
int rand(void);
int ratan2(int, int);
void QueryGround(int, int, int);
void AimAt(short, short, short);
void UpdateRacerTilt(Racer *);
void FindRacerPath(Racer *);
short FindNearestNode(int, int, int, void *, int, int, int);
int RandomVehicle(void);
int RandomFreeCharacter(int);
short FindTrackSegment(int, int, int);

void InitRacer(Racer *p, short tint, short kind, int place, u16 flags) {
    short n;
    short i;
    u8 t;
    int sx, sz, y;
    int lap;
    Node *e;

    memset(p, 0, 0x504);
    p->index = ((u32)p - (u32)gRacers) / sizeof(Racer);
    n = -1;
    if (D_800D1C4C != 0)
        n = D_800D1C4C->n >> 1;
    if (gMode == 0xE) {
        i = place;
    } else {
        if (gEvent == 2)
            i = 6;
        else if (gEvent == 3)
            i = 0xC;
        else
            i = 0x12;
        if (gMode == 0x12) {
            i += (short)(place + 2);
        } else if (!(flags & 0x40)) {
            if (flags & 0x20) {
                i += 1;
            } else if (D_800B07E6 != 0) {
                if (gEvent == 2)
                    i = 0;
                else if (gEvent == 3)
                    i = 6;
                else
                    i = 0xC;
                i += rand() / 5462;
            } else {
                i = place;
                if (gEvent == 3 && gNumRacers == 1)
                    i = place + 2;
                if (gModeFlags & 1) {
                    if (gEvent != 3)
                        i += 0xC;
                    else
                        i += 6;
                } else if (gModeFlags & 2) {
                    i += 6;
                } else if (gModeFlags & 4) {
                    i += 3;
                }
            }
        }
    }
    if (i < n) {
        e = &D_800D1C4C->e[i];
        p->x = e->x << 5;
        p->y = e->y << 5;
        p->z = e->z << 5;
        p->angle = ratan2(e->x - e->x2, e->z - e->z2) & 0xFFF;
    } else {
        p->angle = 0;
        p->x = (D_800B0B6C + D_800B0B74) << 4;
        p->y = (D_800B0B78 + D_800B0B7C) << 4;
        p->z = (D_800B0B80 + D_800B0B88) << 4;
    }
    if (gMode == 0xE)
        p->angle = *gRandomBytes++ < 0 ? 0x600 : 0xA00;
    QueryGround(p->x, p->y, p->z);
    p->f31C = gGroundY;
    p->f502 = D_800B0AE4;
    p->f320 = p->f31C;
    if (gGroundFace != 0) {
        AimAt(gGroundFace->x, gGroundFace->y, gGroundFace->z);
        p->fC = gAimYaw;
        p->f10 = gAimPitch;
        p->f2E0 = gGroundFace;
    } else {
        p->fC = 0;
        p->f10 = 0;
        p->f2E0 = 0;
    }
    UpdateRacerTilt(p);
    p->f450 = p->f3A0;
    p->f4EE = -1;
    p->f452 = p->f3B8;
    t = *gRandomBytes++;
    p->y = p->f31C;
    p->f2E8 = p->x;
    p->f2F0 = p->z;
    p->f4F4 = t & 3;
    p->f4E0 = 1;
    p->f47E = 0x60;
    p->f2EC = p->y;
    p->f4E3 = -1;
    p->f4E4 = -1;
    p->f4E6 = -1;
    p->f4E7 = -1;
    p->f4E8 = -1;
    p->f4D4 = -1;
    p->f4D5 = -1;
    p->f4D0 = -1;
    p->f4D1 = -1;
    p->f4D2 = -1;
    p->f4D3 = -1;
    p->f4CC = 1;
    p->f4CD = 1;
    p->f4CE = 1;
    p->f4CF = 1;
    p->ca[1] = p->cb[0] = p->cb[1] = p->cc[0] = p->cc[1] = p->ca[0] = 0x1000;
    p->ca[3] = p->cb[2] = p->cb[3] = p->cc[2] = p->cc[3] = p->ca[2] = 0x1000;
    p->ca[5] = p->cb[4] = p->cb[5] = p->cc[4] = p->cc[5] = p->ca[4] = 0x1000;
    p->f4F1 = -1;
    if (p->index < gNumCameras)
        p->f4F2 = p->index;
    n = *gRandomBytes++;
    p->f2D2 = -0x1000;
    p->f4DA = (u8)n >> 6;
    for (i = 0; i < 7; i++)
        p->f20C[i] = D_800A87B0;
    for (i = 0; i < 2; i++)
        p->f29C[i] = D_800A87B0;
    p->f44C = 1;
    p->f4FE = -1;
    p->f4F9 = -0x80;
    p->f498 = -1;
    p->f49A = -1;
    p->f496 = flags;
    if (gMode == 1)
        p->f4DF = (gModeFlags >> 1) & 1;
    else
        p->f4DF = (u8)*gRandomBytes++ >> 7;
    if (gEvent == 2 || (gModeFlags & 1)) {
        p->f496 |= 8;
        p->f4A2 = (rand() / 5462 + 5) * 60;
    }
    FindRacerPath(p);
    p->f488 = FindNearestNode(p->x >> 5, p->y >> 5, p->z >> 5, D_800D1C5C, 1, 0, 0);
    p->f4B4 = 8;
    p->f442 = 0x1000;
    *(SMat *)&p->m[0] = D_800A87B0;
    p->m[1] = p->m[0];
    p->m[2] = p->m[1];
    p->f4FC = -1;
    p->f4F8 = -1;
    p->f412 = 1 << p->index;
    if (kind == 0xFF || D_800D1560[kind] == 0xFF)
        kind = RandomVehicle();
    p->kind = kind;
    p->f4A4 = D_800D1560[(u8)kind];
    if (tint == 0xFF || D_800C3028[tint] == 0xFF)
        tint = RandomFreeCharacter(p->index);
    i = p->kind;
    p->f4B2 = tint;
    p->f4A5 = D_800C3028[(u8)tint];
    p->st = gVehicleTable[(u8)i];
    p->f188 = D_800AC038[p->f4B2];
    p->st.f178 = 0x40;
    p->st.f17A = gVehicleTable[i].f17A * 75 / 100;
    p->st.f17C = gVehicleTable[i].f17C * 96 / 100;
    p->st.f17E = gVehicleTable[i].f17E * 36 / 100;
    p->st.f180 = gVehicleTable[i].f180 * 128 / 100;
    for (i = 0; i < p->st.f170; i++) {
        if (!(p->st.wheel[i].fE & 0xC0))
            p->st.wheel[i].f6 = rand() / 8;
    }
    p->f2D8 = -0x1000;
    p->st.f175 = 4;
    p->f4BE = place + 1;
    p->f4CA = place + 1;
    p->f438 = (p->st.f184 - p->f188.a - p->f188.b) << 5;
    p->f330 = p->f334 = p->x;
    p->f340 = p->f344 = p->z;
    p->f338 = p->f33C = p->y + (p->st.f184 << 5);
    lap = 6;
    if (gModeFlags & 2)
        lap = 7;
    p->f4C1 = 1;
    p->f4D8 = -1;
    p->f4C0 = lap;
    p->f4B8 = 0xFF;
    p->f490 = FindTrackSegment(p->x >> 5, p->z >> 5, lap);
    p->f4A9 = 0x40;
    if (p->index < gNumRacers) {
        p->f2DC = D_800D4098[p->index];
        sx = p->x - gSinTable[p->angle] * 2;
        sz = p->z - gCosTable[p->angle] * 2;
        QueryGround(sx, p->y, sz);
        y = gGroundY;
        if (p->index < gNumRacers) {
            for (i = 0; i < 12; i++) {
                p->f2DC[i].x = sx;
                p->f2DC[i].y = y;
                p->f2DC[i].z = sz;
                p->f2DC[i].f = 2;
            }
        }
    } else {
        p->f2DC = 0;
    }
}
