#include "common.h"
/* UpdateAiAim - AI steering target: looks ahead along the path (mode 1), at the rival (modes 2/7) or at
 * the target point gChicken (mode 20) and turns the racer's aim angle (0x48E) an eighth of the way
 * there per tick. */
typedef struct { short first, count, link, nLinks; u8 pad[0x1C]; } Seg;
typedef struct { int x, y, z; u16 ang; short padE; } Node;
typedef struct { int x, y, z; } P3;
typedef struct {
    int x, y, z;
    u8 pad00C[0x400 - 0xC];
    int f400;               /* 0x400 */
    u8 pad404[0x48E - 0x404];
    u16 aim;                /* 0x48E */
    u8 pad490[8];
    short seg, pos;         /* 0x498 */
    u8 pad49C[0x4DC - 0x49C];
    s8 rival;               /* 0x4DC */
    u8 pad4DD[2];
    s8 f4DF;                /* 0x4DF */
    u8 pad4E0[0x503 - 0x4E0];
    s8 f503;                /* 0x503 */
} Racer;
extern Racer gRacers[];
extern P3 gChicken;
extern short gEvent, gMode, D_800B0B20, D_800B0F3C;
extern s8 D_800B0A20;
extern int gTicks;
extern Seg *gPathSegments;
extern Node *gPathNodes;
extern void WalkPathForward(short, short, short);
extern void WalkPathBack(short, short, int);
extern int ratan2(int, int);

void UpdateAiAim(Racer *r) {
    short tx, tz;
    short look;
    short a, n;
    if (gEvent == 3)
        return;
    if (gMode == 1) {
        D_800B0A20 = 1;
        look = 3;
        if (r->f503 == 0) {
            look = r->f400 >> 5;
            if (look < 0x18)
                look = 0x18;
            else if (look >= 0x38)
                look = 0x37;
            look /= 8;
        }
        if (r->f4DF == 0)
            WalkPathForward(r->seg, r->pos, look);
        else
            WalkPathBack(r->seg, r->pos, look + 1);
        if (D_800B0B20 == -1)
            return;
        tx = gPathNodes[(short)(gPathSegments[D_800B0B20].first + D_800B0F3C)].x >> 4;
        tz = gPathNodes[(short)(gPathSegments[D_800B0B20].first + D_800B0F3C)].z >> 4;
    } else if (gMode == 2 || gMode == 7) {
        if (r->rival == -1)
            return;
        tx = gRacers[r->rival].x >> 9;
        tz = gRacers[r->rival].z >> 9;
    } else if (gMode == 20) {
        tx = gChicken.x >> 9;
        tz = gChicken.z >> 9;
    } else {
        return;
    }
    a = ratan2(tx - (r->x >> 9), tz - (r->z >> 9)) & 0xFFF;
    n = gTicks;
    do {
        look = a - r->aim;
        if (look > 0x800)
            look -= 0x1000;
        else if (look < -0x800)
            look += 0x1000;
        r->aim = (r->aim + look / 8) & 0xFFF;
    } while (--n > 0);
}
