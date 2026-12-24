#include "names.h"
typedef struct { int vx, vy, vz; } Pos;
typedef struct {
    Pos p;
    short d[4][3];
    unsigned char c24, c25, c26, c27, c28, c29, c2A, c2B;
    short s2C;
    short pad;
} Spark;
typedef struct {
    char pad0[0x16C];
    unsigned char r, g;
    char pad16E[0x442 - 0x16E];
    short f442;
    char pad444[0x4D7 - 0x444];
    signed char spark;
} Car;
extern Spark gDecals[];

void SetRacerDecal(Pos *o, Pos *a, Pos *b, Pos *c, Pos *d, Car *car) {
    Spark *s = &gDecals[car->spark];
    short unused[16]; /* unused local in the original: it only reserves stack */

    s->p.vx = o->vx;
    s->p.vy = o->vy;
    s->p.vz = o->vz;
    s->d[0][0] = (short)(a->vx - o->vx) >> 5;
    s->d[0][1] = (short)(a->vy - o->vy) >> 5;
    s->d[0][2] = (short)(a->vz - o->vz) >> 5;
    s->d[1][0] = (short)(b->vx - o->vx) >> 5;
    s->d[1][1] = (short)(b->vy - o->vy) >> 5;
    s->d[1][2] = (short)(b->vz - o->vz) >> 5;
    s->d[2][0] = (short)(c->vx - o->vx) >> 5;
    s->d[2][1] = (short)(c->vy - o->vy) >> 5;
    s->d[2][2] = (short)(c->vz - o->vz) >> 5;
    s->d[3][0] = (short)(d->vx - o->vx) >> 5;
    s->d[3][1] = (short)(d->vy - o->vy) >> 5;
    s->d[3][2] = (short)(d->vz - o->vz) >> 5;
    s->c24 = car->r;
    s->c25 = 32;
    s->c26 = car->g;
    s->c27 = 32;
    s->c28 = 20;
    s->c29 = car->f442 / 32;
    s->c2B = 128;
    s->s2C = 64;
    s->c2A = 1;
}
