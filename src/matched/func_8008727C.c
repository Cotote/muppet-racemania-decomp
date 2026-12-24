/* verify-rodata: 0x80023638 */
#include "common.h"
/* UpdateParticles - per-frame update of the 64 effect particles (gParticles, 0x3C bytes each; spawned by
 * SpawnParticle): counts the life down, moves them (velocity + gravity, gTicks sub-steps), spins
 * them, picks a colour fade (mode) and a size curve (kind) from the particle type, and marks dead
 * ones (-1), which a second pass clears. D_800D73D0[] holds each particle's start colour/life/size.
 * Note: ph[] is read uninitialised (as in the original). */
typedef struct {
    int x, y, z;        /* 0x00 */
    int vx, vy, vz;     /* 0x0C */
    int ay;             /* 0x18 */
    char pad1C[8];
    short life;         /* 0x24 */
    u16 w, h;           /* 0x26 */
    char pad2A[2];
    u8 f2C;             /* 0x2C */
    char pad2D[2];
    u8 type;            /* 0x2F */
    u8 f30;             /* 0x30 */
    s8 f31;             /* 0x31 */
    char pad32[2];
    u16 ang;            /* 0x34 */
    short spin;         /* 0x36 */
    u8 r, g, b;         /* 0x38 */
    char pad3B;
} Fx;
typedef struct { u8 r, g, b, life; short w, h; } FxDef;
extern Fx gParticles[];
extern FxDef D_800D73D0[];
extern int gTicks;
extern u16 gSinTable[];

void UpdateParticles(void) {
    short ph[2];
    int i;
    int mode, kind;
    u16 n;
    int k, q, v;
    Fx *e;
    FxDef *d;

    e = gParticles;
    d = D_800D73D0;
    i = 0;
    do {
        if (e->life > 0) {
            mode = 0;
            e->life -= gTicks;
            kind = 0;
            if (e->life < 0)
                e->life = 0;
            n = gTicks;
            do {
                e->x += e->vx;
                e->z += e->vz;
                e->vy += e->ay;
                e->y += e->vy;
            } while ((short)--n > 0);
            q = 0;
            if (e->f30 != 0)
                q = e->f30 - 1;
            e->f31 = q * (d->life - e->life) / d->life;
            if (e->spin != 0)
                e->ang = (e->ang + e->spin * gTicks) & 0xFFF;
            switch (e->type) {
            case 1:
                mode = 2;
            case 6:
            k1:
                kind = 1;
                break;
            case 3:
                mode = 2;
                break;
            case 4:
                mode = 1;
                goto k1;
            case 2:
            case 5:
                mode = 1;
                break;
            case 7:
                kind = 2;
                break;
            case 8:
                mode = 2;
                kind = 3;
                break;
            case 9:
                mode = 1;
                kind = 4;
                break;
            case 10:
                kind = 6;
                break;
            }
            switch (mode) {
            case 1:
                q = d->life >> 2;
                if (e->life < q) {
                    e->r = d->r * e->life / q;
                    e->g = d->g * e->life / q;
                    e->b = d->b * e->life / q;
                }
                break;
            case 2:
                q = d->life >> 2;
                if (e->life < q) {
                    e->r = d->r * e->life / q;
                    e->g = d->g * e->life / q;
                    e->b = d->b * e->life / q;
                } else if (e->life >= d->life - q) {
                    e->r = d->r * (d->life - 1 - e->life) / q;
                    e->g = d->g * (d->life - 1 - e->life) / q;
                    e->b = d->b * (d->life - 1 - e->life) / q;
                } else {
                    e->r = d->r;
                    e->g = d->g;
                    e->b = d->b;
                }
                break;
            }
            switch (kind) {
            case 1:
                {
                    int l;
                    v = d->life;
                    l = e->life;
                    v -= l;
                    e->w = d->w + d->w * v / d->life;
                    e->h = d->h + d->h * v / d->life;
                }
                break;
            case 2:
                q = d->life >> 2;
                if (e->life < q) {
                    e->w = d->w * e->life / q;
                    e->h = d->h * e->life / q;
                }
                break;
            case 3:
                e->w += gTicks * 8;
                e->h += gTicks * 8;
                break;
            case 4:
                e->w = (short)gSinTable[ph[0]] >> 7;
                e->h = (short)gSinTable[ph[1]] >> 7;
                break;
            case 5:
                e->w += gTicks;
                e->h += gTicks;
                break;
            case 6:
                e->w = d->w * e->life / d->life;
                e->h = d->h * e->life / d->life;
                break;
            }
            if (e->life == 0)
                e->life = -1;
        }
        e++;
        d++;
        i++;
        ph[0] = (ph[0] + 0xA0) & 0xFFF;
        ph[1] = (ph[1] + 0x80) & 0xFFF;
    } while (i < 0x40);
    e = gParticles;
    i = 0;
    do {
        if (e->life == -1) {
            e->life = 0;
            e->f2C = 0;
        }
        i++;
        e++;
    } while (i < 0x40);
}
