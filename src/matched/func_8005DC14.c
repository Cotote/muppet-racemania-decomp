#include "common.h"
/* UpdateVisibilityMap - finds the path point nearest to the camera for the current view and steps that view's
 * visibility bit-stream forwards/backwards to that point, toggling bits in its 256-byte visibility map. */
typedef struct { int x, y, z; } V3;
typedef struct { u16 n; u16 pad; V3 v[1]; } Path;
typedef struct { Path *path; u8 pad[0x20]; } Sect;
extern Sect D_800E3494[];
extern int D_800B0F70[];
extern short D_800B0D40[];
extern int D_800B0AA8[];
extern u8 *D_800B0F98[];
extern u8 D_800C1AC8[][256];
int D_800B0AC0;
s8 gViewIndex;
int D_800B0F38;
extern void UpdateCameraZone(void);
#define CAM ((V3 *)0x1F800384)

void UpdateVisibilityMap(void) {
    int best;
    int bi;
    int i;
    int d;
    int dx, dy, dz;
    Path *p;

    if (D_800B0AC0 != -1 && D_800B0F38 == 1) {
        bi = -1;
        best = 0x7FFFFFFF;
        UpdateCameraZone();
        p = D_800E3494[D_800B0F70[gViewIndex]].path;
        for (i = 2; i < p->n; i++) {
            dx = (p->v[i].x - CAM->x) >> 4;
            dy = (p->v[i].y - CAM->y) >> 4;
            dz = (p->v[i].z - CAM->z) >> 4;
            d = dx * dx + dy * dy + dz * dz;
            if (d < best) {
                bi = i - 2;
                best = d;
            }
        }
        D_800B0D40[gViewIndex] = bi;
        if (bi >= 0) {
            i = D_800B0AA8[gViewIndex];
            while (i < bi) {
                D_800B0F98[gViewIndex] += 2;
                i++;
                while (*D_800B0F98[gViewIndex] != 0) {
                    D_800C1AC8[gViewIndex][D_800B0F98[gViewIndex][1]] ^= D_800B0F98[gViewIndex][0];
                    D_800B0F98[gViewIndex] += 2;
                }
            }
            while (bi < i) {
                D_800B0F98[gViewIndex] -= 2;
                i--;
                while (*D_800B0F98[gViewIndex] != 0) {
                    D_800C1AC8[gViewIndex][D_800B0F98[gViewIndex][1]] ^= D_800B0F98[gViewIndex][0];
                    D_800B0F98[gViewIndex] -= 2;
                }
            }
            D_800B0AA8[gViewIndex] = i;
        }
    }
}
