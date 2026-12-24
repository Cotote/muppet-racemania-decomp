#include "common.h"
/* AiFollowPath - AI: pick the point on the path the kart should aim for. Looks further ahead the faster
 * the kart goes (forwards with WalkPathForward, backwards with WalkPathBack), shifts the target sideways
 * on long looks, steers toward it (AiSteer) and now and then adds a random extra button. */
typedef struct { short first, count, link, nLinks, nBack; u8 pad[0x1A]; } Seg;
typedef struct { int x, y, z; u16 ang; short padE; } Node;
Seg *gPathSegments;
Node *gPathNodes;
short D_800B0CBE;
short D_800B0B20;
short D_800B0F3C;
extern short gSinTable[];
extern short *gCosTable;
extern int gTicks;
extern short gNumRacers;
extern int rand(void);
extern void WalkPathForward(short, short, short);
extern void WalkPathBack(short, short, short);
extern int AiSteer(void *, int, int, int, int);
typedef struct {
    u8 pad0[0x3E8];
    int tx, ty, tz;          /* 0x3E8 */
    u8 pad3F4[8];
    int f3FC;
    int speed;               /* 0x400 */
    u8 pad404[0x94];
    short seg, pos;          /* 0x498 */
    u8 pad49C[4];
    short f4A0;
    u8 pad4A2[0x29];
    u8 f4CB;
    u8 pad4CC[0xA];
    s8 f4D6;
    u8 pad4D7[0x22];
    u8 f4F9;
    u8 pad4FA[6];
    s8 f500;
} Kart;

short AiFollowPath(Kart *k, short back) {
    short ret;
    short n;
    int spd;
    int off;
    Node *node;
    int a;
    short r;
    int dx, dz;

    ret = 0;
    if (k->seg == -1 || k->f4D6 != 0)
        return 0;
    spd = k->speed >> 4;
    n = 0;
    if (spd >= 12) {
        if (spd < 0x40)
            spd = 0x40;
        else if (spd > 0xC0)
            spd = 0xC0;
        n = spd / 64;
    }
    k->f4CB += gTicks;
    if (gNumRacers < k->f4CB)
        n++;
    if (!back)
        WalkPathForward(k->seg, k->pos, n);
    else
        WalkPathBack(k->seg, k->pos, n + 1);
    k->f4A0 = D_800B0CBE;
    node = &gPathNodes[gPathSegments[D_800B0B20].first + D_800B0F3C];
    k->tx = node->x;
    k->ty = node->y;
    k->tz = node->z;
    if (k->f500 == 0) {
        if (n >= 3)
            off = -k->f3FC * 2;
        else
            off = 0;
    } else {
        off = 0;
    }
    a = (node->ang + 0x400) & 0xFFF;
    dx = off * gSinTable[a] / 0x4000;
    dz = off * gCosTable[a] / 0x4000;
    k->tx += dx;
    k->tz += dz;
    ret |= AiSteer(k, k->tx, k->ty, k->tz, k->seg);
    if (k->f4F9 & 0x7F)
        return ret;
    r = 0;
    if ((short)(rand() / 128) < 8) {
        if (rand() < 0x4000)
            r |= 0x400;
        else
            r |= 0x100;
    }
    return r | ret;
}
