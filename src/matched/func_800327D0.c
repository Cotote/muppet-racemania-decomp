#include "names.h"
typedef struct {
    int x, y, z;
    int dx, dy, dz;
    signed char timer;
    unsigned char len;
    unsigned char r0, g0, b0;
    unsigned char r, g, b;
} Line;
extern int gTicks;
extern Line gStreaks[32];

void UpdateStreaks(void) {
    Line *l = gStreaks;
    short i;
    short n;

    i = 32;
    do {
        l->timer -= gTicks;
        if (l->timer < 0) {
            l->timer = -1;
        }
        if (l->timer < 8) {
            l->r = l->r0 * l->timer / 8;
            l->g = l->g0 * l->timer / 8;
            l->b = l->b0 * l->timer / 8;
        } else {
            l->r = l->r0;
            l->g = l->g0;
            l->b = l->b0;
        }
        l->x += l->dx * gTicks;
        l->z += l->dz * gTicks;
        n = gTicks;
        do {
            l->y += l->dy;
        } while (--n > 0);
        l++;
    } while (--i > 0);
}
