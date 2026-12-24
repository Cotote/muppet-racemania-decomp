#include "names.h"
typedef struct { int f0; unsigned short vtx; unsigned short face; unsigned short edge; short nvtx; short nface; short nedge; int f10; } Model;
Model *D_800B0E44;
int D_800B0F50;
char *D_800B0F5C;
char *D_800B0FA4;

/* which model owns this face pointer */
short FindFaceOwner(char *p) {
    short i;
    char *f;

    for (i = 0; i < D_800B0F50; i++) {
        f = D_800B0FA4 + D_800B0E44[i].face;
        if (p >= f && p < f + D_800B0E44[i].nface * 16) {
            return i;
        }
    }
    return -1;
}

/* which model owns this edge pointer */
short FindEdgeOwner(char *p) {
    short i;
    char *e;

    for (i = 0; i < D_800B0F50; i++) {
        e = D_800B0F5C + D_800B0E44[i].edge;
        if (p >= e && p < e + D_800B0E44[i].nedge * 4) {
            return i;
        }
    }
    return -1;
}
