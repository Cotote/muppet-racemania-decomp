#include "common.h"
/* UpdateFlyCamera - flying camera/target follower: each frame tick moves the chase point (c) toward the target
 * point (t) and the object toward c; when close to t it advances along the path (gPathSegments/gPathNodes);
 * then sets the velocity and turns the heading toward the motion. */
typedef struct {
    int x, y, z;
    u16 pad0C;
    short dir;              /* 0x00E */
    u8 pad10[0x2E8 - 0x10];
    int ox, oy, oz;         /* 0x2E8 */
    int vx, vy, vz;         /* 0x2F4 */
    u8 pad300[0x3E8 - 0x300];
    int tx, ty, tz;         /* 0x3E8 */
    u8 pad3F4[0x404 - 0x3F4];
    int cx, cy, cz;         /* 0x404 */
    u8 pad410[0x49C - 0x410];
    short node, sub;        /* 0x49C */
    u8 pad4A0[0x4D6 - 0x4A0];
    s8 mode;                /* 0x4D6 */
} Obj;
typedef struct { short first; u8 pad[0x22]; } Path;
typedef struct { int x, y, z, pad; } Node;
short D_800B0B20, D_800B0F3C;
Path *gPathSegments;
Node *gPathNodes;
extern int gTicks;
extern int SquareRoot0(int);
extern int ratan2(int, int);
extern void WalkPathForward(int, int, int);
extern void WalkPathBack(int, int, int);

void UpdateFlyCamera(Obj *o) {
    short n;
    int dx, dy, dz, d, a;
    int vx, vy, vz;


    if (o->node == -1)
        return;
    n = gTicks;
    do {
        dx = (o->tx - o->cx) >> 5;
        dy = (o->ty - o->cy) >> 5;
        dz = (o->tz - o->cz) >> 5;
        d = SquareRoot0(dx * dx + dy * dy + dz * dz);
        if (d < 0xA0) {
            if (o->mode == 1)
                WalkPathForward(o->node, o->sub, 1);
            else if (o->mode == 2)
                WalkPathBack(o->node, o->sub, 1);
            else if (o->mode == 3 && d < 0x14) {
                o->mode = 0;
                return;
            }
            if (o->mode < 3) {
                o->tx = gPathNodes[gPathSegments[D_800B0B20].first + D_800B0F3C].x << 5;
                o->ty = gPathNodes[gPathSegments[D_800B0B20].first + D_800B0F3C].y << 5;
                o->tz = gPathNodes[gPathSegments[D_800B0B20].first + D_800B0F3C].z << 5;
                o->node = D_800B0B20;
                o->sub = D_800B0F3C;
            }
        }
        if (o->mode == 3) {
            o->cx += (o->tx - o->cx) / 4;
            o->cy += (o->ty - o->cy) / 4;
            o->cz += (o->tz - o->cz) / 4;
        } else {
            dx = (o->tx - o->cx) >> 4;
            dy = (o->ty - o->cy) >> 4;
            dz = (o->tz - o->cz) >> 4;
            d = SquareRoot0(dx * dx + dy * dy + dz * dz) + 1;
            dx = (dx << 12) / d;
            dy = (dy << 12) / d;
            dz = (dz << 12) / d;
            o->cx += dx * 160 >> 7;
            o->cy += dy * 160 >> 7;
            o->cz += dz * 160 >> 7;
        }
        o->x += (o->cx - o->x) / 16;
        o->y += (o->cy - o->y) / 16;
        o->z += (o->cz - o->z) / 16;
    } while (--n > 0);
    dx = o->x - o->ox;
    vx = dx / gTicks;
    dy = o->y - o->oy;
    vy = dy / gTicks;
    dz = o->z - o->oz;
    vz = dz / gTicks;
    o->vx = vx;
    o->vy = vy;
    o->vz = vz;
    a = ratan2(dx >> 5, dz >> 5) & 0xFFF;
    n = gTicks;
    do {
        d = a - o->dir;
        if (d > 0x800)
            d -= 0x1000;
        else if (d < -0x800)
            d += 0x1000;
        o->dir = (o->dir + d / 4) & 0xFFF;
    } while (--n > 0);
}
