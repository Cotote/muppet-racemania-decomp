#include "names.h"
typedef struct { int f0; unsigned short vtx; short pad6; unsigned short edge; short nvtx; short f0C; short nedge; int f10; } Model;
typedef struct { int x, y, z; } Vtx;
typedef struct { int f0, f4, y0, y1; } Seg;
Model *D_800B0E44;
char *D_800B0E7C;
int D_800B0F50;
char *D_800B0F5C;
char *D_800B0F90;

void RaiseTrackPart(short idx, short dy) {
    Model *m;
    short i;
    Vtx *v;
    unsigned short *e;
    Seg *s;

    if (idx >= 0 && idx < D_800B0F50) {
        m = &D_800B0E44[idx];
        v = (Vtx *)(D_800B0F90 + m->vtx);
        for (i = 0; i < m->nvtx; i++, v++) {
            v->y += dy;
        }
        e = (unsigned short *)(D_800B0F5C + m->edge);
        for (i = 0; i < m->nedge; i++) {
            s = (Seg *)(D_800B0E7C + e[0]);
            s->y0 += dy;
            s->y1 += dy;
            s = (Seg *)(D_800B0E7C + e[1]);
            s->y0 += dy;
            s->y1 += dy;
            e += 2;
        }
    }
}

extern int gCourse;
extern char gHeapArea[];
void memcpy(char *, char *, int);

void SaveHeapTop(int n) {
    int lim = 0xCB000;

    if (gCourse == 10) {
        lim = 0x8B000;
    }
    memcpy(lim - n + gHeapArea, gHeapArea, n);
}

void RestoreHeapTop(int n) {
    int lim = 0xCB000;

    if (gCourse == 10) {
        lim = 0x8B000;
    }
    memcpy(gHeapArea, lim - n + gHeapArea, n);
}
