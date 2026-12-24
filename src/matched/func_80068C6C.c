#include "common.h"
/* FireProjectile - fires a projectile from racer p (slot D_800B07E0 of 4 in gProjectiles): retires the
 * slot's previous projectile with an effect and sound, launches the new one along the racer's matrix,
 * applies recoil, sets its lifetime by type, and remembers the current track node as its target. */
typedef struct {
    int x, y, z;          /* 0x00 */
    short fC, fE;
    char pad10[0x1AC - 0x10];
    MATRIX m;             /* 0x1AC */
    char pad1CC[0x2E0 - 0x1CC];
    int f2E0;
    char pad2E4[0x2F4 - 0x2E4];
    int vx, vy, vz;       /* 0x2F4 */
    char pad300[0x328 - 0x300];
    int f328;
    char pad32C[0x442 - 0x32C];
    short f442;
    char pad444[0x45E - 0x444];
    unsigned short f45E, f460, f462;
    char pad464[0x48C - 0x464];
    short f48C;
    char pad48E[0x498 - 0x48E];
    short f498, f49A;
    char pad49C[0x4D7 - 0x49C];
    unsigned char f4D7;
    char pad4D8[0x504 - 0x4D8];
} Player;
typedef struct {
    int x, y, z;          /* 0x00 */
    int vx, vy, vz;       /* 0x0C */
    int f18, f1C, f20, f24, f28;
    unsigned char owner;  /* 0x2C */
    signed char f2D;
    unsigned char active;
    signed char f2F, f30, f31, dir;
    char pad33;
    unsigned short flags; /* 0x34 */
    short f36, life, f3A, f3C;
    short node, sub;      /* 0x3E */
    short f42;
    int f44;
} Shot;
typedef struct { short start; char pad[0x22]; } Seg;
typedef struct { int x, y, z, pad; } Node;
extern unsigned char D_800B07E0;
extern short gSinTable[];
extern short *gCosTable;
extern Node *gPathNodes;
extern unsigned short D_800B0B20;
extern unsigned char *gRandomBytes;
extern Seg *gPathSegments;
extern unsigned short D_800B0F3C;
extern Player gRacers[];
extern Shot gProjectiles[];
extern int gRotated;
extern int D_800DFD8C;
extern int D_800DFD90;
void SetRacerRumble(Player *, int);
void PlaySoundAt(int, int, int, int, int, int, int);
void RotateOffset(int, int, int, MATRIX *);
void SpawnParticle(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
void WalkPathForward(int, int, int);
void WalkPathBack(int, int, int);

void FireProjectile(Player *p, unsigned short flags) {
    Shot *s;
    int d;
    signed char dir;
    int a;

    s = &gProjectiles[D_800B07E0];
    if (s->active != 0) {
        SetRacerRumble(&gRacers[s->owner], 0x4B);
        SpawnParticle(s->x, s->y, s->z, 0, 0, 0, 0, *gRandomBytes++ * 16, s->f3C, 0x11, 0x80, 0x80, 0x80,
                      0x180, 0x180, 0x20);
        PlaySoundAt(0x14, 0x1600, 0x80, s->x, s->y, s->z, -1);
    }
    SetRacerRumble(p, 0x7D);
    s->flags = flags;
    s->x = p->x;
    s->z = p->z;
    s->f18 = s->y = p->f328;
    s->vx = gSinTable[p->fE] / 8;
    s->vz = gCosTable[p->fE] / 8;
    if (s->flags & 0x20) {
        RotateOffset(0, 0, -0x20, &p->m);
        s->vx = gRotated + (p->vx << 11) / p->f442;
        s->vy = D_800DFD8C + (p->vy << 11) / p->f442;
        d = 4;
        s->vz = D_800DFD90 + (p->vz << 11) / p->f442;
    } else {
        if (s->flags & 1)
            RotateOffset(0, -0x40, 0x70, &p->m);
        else
            RotateOffset(0, 0, 0x80, &p->m);
        s->vx = (gRotated << 12) / p->f442;
        s->vy = (D_800DFD8C << 12) / p->f442;
        d = 16;
        s->vz = (D_800DFD90 << 12) / p->f442;
    }
    p->f45E -= s->vx / d;
    p->f460 -= s->vy / d;
    p->f462 -= s->vz / d;
    s->owner = p->f4D7;
    s->f2D = 0;
    s->active = 1;
    s->f36 = 0;
    s->f42 = 0;
    dir = -1;
    if (abs(p->f48C) < 0x400)
        dir = 1;
    s->dir = dir;
    if (s->flags & 0x20)
        s->life = 300;
    else if (s->flags & 1)
        s->life = 180;
    else if (s->flags & 0x100)
        s->life = 240;
    else
        s->life = 120;
    a = 0x13;
    if (s->flags & 0x40)
        a = 0x17;
    PlaySoundAt(a, 0x1600, 0x60, s->x, s->y, s->z, -1);
    s->f2F = 0;
    s->f30 = 0;
    s->f31 = 0;
    if (s->dir > 0)
        WalkPathForward(p->f498, p->f49A, 2);
    else
        WalkPathBack(p->f498, p->f49A, 2);
    s->node = D_800B0B20;
    s->sub = D_800B0F3C;
    s->f3A = *gRandomBytes++ * 16;
    s->f3C = (*gRandomBytes++ < 0x80) ? 0x40 : -0x40;
    s->f44 = p->f2E0;
    s->f24 = s->x;
    s->f28 = s->z;
    if (s->node != -1) {
        s->f1C = gPathNodes[gPathSegments[s->node].start + s->sub].x << 5;
        s->f20 = gPathNodes[gPathSegments[s->node].start + s->sub].z << 5;
    } else {
        s->f1C = s->x;
        s->f20 = s->z;
    }
    if (++D_800B07E0 == 4)
        D_800B07E0 = 0;
}
