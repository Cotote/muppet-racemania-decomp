#include "names.h"
typedef struct { int f0; unsigned short vtx; unsigned short face; unsigned short edge; short nvtx; short nface; short nedge; int f10; } Model;
typedef struct { char pad[0xE]; unsigned char flags; char padF; } Face;
Model *D_800B0E44;
int D_800B0F50;
char *D_800B0F5C;
char *D_800B0FA4;

void ShowTrackPart(short idx) {
    Model *m;
    short i;
    Face *f;
    unsigned short *e;

    if (idx >= 0 && idx < D_800B0F50) {
        m = &D_800B0E44[idx];
        f = (Face *)(D_800B0FA4 + m->face);
        for (i = 0; i < m->nface; i++, f++) {
            f->flags &= ~0x20;
        }
        e = (unsigned short *)(D_800B0F5C + m->edge);
        for (i = 0; i < m->nedge; i++) {
            *e &= ~1;
            e += 2;
        }
    }
}

void HideTrackPart(short idx) {
    Model *m;
    short i;
    Face *f;
    unsigned short *e;

    if (idx >= 0 && idx < D_800B0F50) {
        m = &D_800B0E44[idx];
        f = (Face *)(D_800B0FA4 + m->face);
        for (i = 0; i < m->nface; i++, f++) {
            f->flags |= 0x20;
        }
        e = (unsigned short *)(D_800B0F5C + m->edge);
        for (i = 0; i < m->nedge; i++) {
            *e |= 1;
            e += 2;
        }
    }
}
