#include "names.h"
typedef struct {
    int x, y, z;
    int a[3], b[3], c[3], d[3], e[3], f[3];
    short s54, s56, s58, s5A, s5C;
    short s5E;
    char c60;
} Thing;
extern Thing D_800B3B78[];
extern unsigned char *gRandomBytes;

void InitMenuCrowd(void) {
    Thing *p = D_800B3B78;
    short i, j, k;

    for (i = 0; i < 5; i++) {
        for (j = 0; j < 5; j++, p++) {
            p->x = (j * 600 + 50000) << 5;
            p->y = i * 24000 - 24000;
            p->z = -29376;
            for (k = 0; k < 3; k++) {
                p->b[k] = 0;
                p->a[k] = 0;
                p->d[k] = 0;
                p->c[k] = 0;
                p->f[k] = 0;
                p->e[k] = 0;
            }
            p->c60 = 0;
            p->s54 = 0;
            p->s56 = 0;
            p->s58 = 0;
            p->s5A = 0;
            p->s5C = 0;
            p->s5E = *gRandomBytes++ + 60;
        }
    }
}
