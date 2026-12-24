#include "names.h"
typedef struct {
    int x, y, z;
    int dx, dy, dz;
    signed char type;
    unsigned char len;
    unsigned char f1A, f1B, f1C;
    unsigned char r, g, b;
} Line;
void DrawLine3D(int, int, int, int, int, int, int, int, int, int, int, int, int);
extern Line gStreaks[32];

void DrawStreaks(void) {
    Line *l = gStreaks;
    short i;

    i = 32;
    do {
        if (l->type != -1) {
            DrawLine3D(l->x >> 5, l->y >> 5, l->z >> 5, 0, 0, 0, (l->x + l->dx * l->len) >> 5,
                          (l->y + l->dy * l->len) >> 5, (l->z + l->dz * l->len) >> 5, l->r, l->g, l->b, 32);
        }
        l++;
    } while (--i > 0);
}
