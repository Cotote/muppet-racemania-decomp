#include "common.h"
/* WalkPathForward - walks `steps` nodes forward along a path segment (following a link to another segment
 * at its end: first link, or a random later one, unless D_800B0A20 forces the first) and sums the
 * heading change (wrapped to +-0x800) into D_800B0CBE; stores the new segment/position. */
typedef struct { short first, count, link, nLinks; u8 pad[0x1C]; } Seg;
typedef struct { u8 pad[0xC]; u16 ang; short padE; } Node;
Seg *gPathSegments;
Node *gPathNodes;
u8 *D_800B0A84;
s8 D_800B0A20;
short D_800B0CBE;
short D_800B0B20;
short D_800B0F3C;
extern int rand(void);

void WalkPathForward(short seg, short pos, short steps) {
    short next, i;
    u16 a0;
    D_800B0CBE = 0;
    if (seg == -1) {
        D_800B0B20 = -1;
    } else {
        for (; steps > 0; steps--) {
            next = gPathSegments[seg].first;
            a0 = gPathNodes[next + pos].ang;
            pos++;
            next = -1;
            if (pos >= gPathSegments[seg].count) {
                for (i = 0; i < gPathSegments[seg].nLinks; i++) {
                    if (next == -1 || rand() < 0x4000) {
                        next = D_800B0A84[gPathSegments[seg].link + i];
                        if (D_800B0A20 != 0)
                            break;
                    }
                }
                pos = 1;
                if (next != -1)
                    seg = next;
                else
                    pos = gPathSegments[seg].count - 1;
            }
            i = gPathNodes[gPathSegments[seg].first + pos].ang - a0;
            if (i > 0x800)
                i -= 0x1000;
            else if (i < -0x800)
                i += 0x1000;
            D_800B0CBE += i;
        }
        D_800B0B20 = seg;
        D_800B0F3C = pos;
    }
    D_800B0A20 = 0;
}
