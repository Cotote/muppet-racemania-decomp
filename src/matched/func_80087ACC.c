#include "names.h"
typedef struct { int vx, vy, vz; } Vec3;
typedef struct { short dist; short pad; } Entry;
void GetModelPartPos(int, int);
int abs(int);
extern Entry D_800AC038[];
extern unsigned char D_800C3028[];
extern Vec3 D_800E3DC0;

void CalcCharacterHeights(void) {
    Entry *e = D_800AC038;
    short i;

    for (i = 0; i < 48; i++, e++) {
        if (D_800C3028[i] != 0xFF) {
            GetModelPartPos(D_800C3028[i], 0);
            e->dist = abs(D_800E3DC0.vy);
        }
    }
}
