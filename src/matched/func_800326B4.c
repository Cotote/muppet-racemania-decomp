#include "names.h"
typedef struct {
    int x, y, z;
    int dx, dy, dz;
    unsigned char type;
    unsigned char len;
    unsigned char f1A, f1B, f1C;
    unsigned char r, g, b;
} Line;
extern unsigned char D_800B07EB;
extern Line gStreaks[32];

void SpawnStreak(int x, int y, int z, int dx, int dy, int dz, unsigned char type, unsigned char len,
                   unsigned char a, unsigned char b, unsigned char c) {
    gStreaks[D_800B07EB].x = x;
    gStreaks[D_800B07EB].y = y;
    gStreaks[D_800B07EB].z = z;
    gStreaks[D_800B07EB].dx = dx;
    gStreaks[D_800B07EB].dy = dy;
    gStreaks[D_800B07EB].dz = dz;
    gStreaks[D_800B07EB].type = type;
    gStreaks[D_800B07EB].len = len;
    gStreaks[D_800B07EB].f1A = a;
    gStreaks[D_800B07EB].f1B = b;
    gStreaks[D_800B07EB].f1C = c;
    if (++D_800B07EB == 32) {
        D_800B07EB = 0;
    }
}
