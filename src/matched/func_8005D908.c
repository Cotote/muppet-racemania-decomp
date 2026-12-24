#include "names.h"
typedef struct { char pad0[0x10]; int x, y, z; } Cam;
#define CAM ((Cam *)0x1F800374)
typedef struct { int min[3]; int max[3]; int prio; int f1C; char *data; } Zone;
typedef struct { char d[256]; } Pal;
extern int D_800B0AA8[];
signed char gViewIndex;
int D_800B0C34;
extern int D_800B0F70[];
extern char *D_800B0F98[];
extern Pal D_800C1AC8[];
extern Zone D_800E3478[];

void UpdateCameraZone(void) {
    Cam *cam = CAM;
    int best = 0x7FFFFFFF;
    int old = D_800B0F70[gViewIndex];
    int i;

    for (i = 0; i < D_800B0C34; i++) {
        if (D_800E3478[i].prio < best && cam->x >= D_800E3478[i].min[0] && cam->y >= D_800E3478[i].min[1] &&
            cam->z >= D_800E3478[i].min[2] && D_800E3478[i].max[0] >= cam->x && D_800E3478[i].max[1] >= cam->y &&
            D_800E3478[i].max[2] >= cam->z) {
            D_800B0F70[gViewIndex] = i;
            best = D_800E3478[i].prio;
        }
    }
    if (D_800B0F70[gViewIndex] == -1) {
        D_800B0F70[gViewIndex] = 0;
    }
    if (D_800B0F70[gViewIndex] != old) {
        D_800C1AC8[gViewIndex] = *(Pal *)(D_800E3478[D_800B0F70[gViewIndex]].data + 4);
        D_800B0AA8[gViewIndex] = 0;
        D_800B0F98[gViewIndex] = D_800E3478[D_800B0F70[gViewIndex]].data + 0x104;
    }
}
