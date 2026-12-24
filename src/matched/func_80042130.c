#include "names.h"
typedef struct { int a; int b; int c; char pad[0x20]; } Ent;
typedef struct { int off0; int count; Ent ents[1]; } Hdr;
void FixupModels(void);
int *D_800B0C48;
Hdr *D_800B0C4C;
Ent *D_800B0C64;
short D_800B0C82;
short D_800B0DB0;

void SetupModelFile(void) {
    Hdr *h = D_800B0C4C;
    Ent *e;
    int i;
    short n;

    D_800B0C48 = (int *)((char *)h + h->off0);
    D_800B0DB0 = *D_800B0C48;
    D_800B0C64 = e = h->ents;
    n = D_800B0C82 = h->count;
    for (i = 0; i < n; i++) {
        e[i].a = (int)h + e[i].a;
        e[i].b = (int)h + e[i].b;
        e[i].c = (int)h + e[i].c;
    }
    FixupModels();
}
