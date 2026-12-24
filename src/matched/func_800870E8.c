#include "names.h"
/* SpawnParticle - effect spawner: takes the next of the 64 particle slots (gParticles, ring index
 * D_800B0C60), fills position/velocity/size/texture/colour and the matching D_800D73D0 start values,
 * then registers it (SetPolyCode). Keys: bare
 * `return;` for w/h == 0 (the original returns whatever is in v0) and the store order u, tex, tw, v, f31, clut, f34... */
typedef struct { unsigned char u, v, clut, w; } Tex;
typedef struct {
    int f00, f04, f08, f0C, f10, f14, f18;
    int life;
    int f20;
    unsigned short f24;
    short w, h;
    char f2A, f2B;
    unsigned char u;
    signed char tex;
    unsigned char f2E, tw;
    unsigned char v;
    char f31;
    short clut;
    short f34, f36;
    unsigned char r, g, b;
    char pad3B;
} Fx;
typedef struct { unsigned char r, g, b; signed char f3; short w, h; } FxCol;
void SetPolyCode(Fx *);
extern Tex D_800ACFFC[];
extern int D_800B0C60;
extern FxCol D_800D73D0[];
extern Fx gParticles[];

Fx *SpawnParticle(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int tex,
                  unsigned char r, unsigned char g, unsigned char b, short w, short h, unsigned short f24) {
    Fx *f;
    Tex *t;
    FxCol *c;
    int n;

    if (w == 0 || h == 0) {
        return;
    }
    if (++D_800B0C60 >= 64) {
        D_800B0C60 = 0;
    }
    n = D_800B0C60;
    f = &gParticles[n];
    f->life = -1;
    t = &D_800ACFFC[tex];
    f->f00 = a0;
    f->f04 = a1;
    f->f08 = a2;
    f->f0C = a3;
    f->f10 = a4;
    f->f14 = a5;
    f->f18 = a6;
    f->f24 = f24;
    f->w = w;
    f->h = h;
    f->f2A = 0;
    f->f2B = 0;
    f->u = t->u;
    f->tex = tex;
    f->tw = t->w;
    f->v = t->v;
    f->f31 = 0;
    f->clut = t->clut | 0x200;
    f->f34 = a7;
    f->f36 = a8;
    f->r = r;
    f->g = g;
    f->b = b;
    c = &D_800D73D0[n];
    c->r = r;
    c->g = g;
    c->b = b;
    c->f3 = f24;
    c->w = w;
    c->h = h;
    SetPolyCode(f);
    return f;
}
