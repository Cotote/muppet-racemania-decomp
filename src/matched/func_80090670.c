#include "common.h"
/* WalkPathBack - like WalkPathForward but walking BACKWARDS along the path (following a back link at the
 * start of a segment). A segment with no back links is walked forwards one node at a time until the
 * segment changes. Sums the heading change into D_800B0CBE and stores the new segment/position. */
typedef struct { short first, count, link, nLinks, nBack; u8 pad[0x1A]; } Seg;
typedef struct { u8 pad[0xC]; u16 ang; short padE; } Node;
Seg *gPathSegments;
Node *gPathNodes;
u8 *D_800B0A84;
s8 D_800B0A20;
short D_800B0CBE;
short D_800B0B20;
short D_800B0F3C;
extern int rand(void);
extern void WalkPathForward(short, short, short);

void WalkPathBack(short seg, short pos, short steps) {
    short next;
    short i;
    u16 a0;
    short start;
    D_800B0CBE = 0;
    if (seg == -1) {
        D_800B0B20 = -1;
    } else {
        if (gPathSegments[seg].nBack == 0) {
            start = seg;
            steps++;
        again:
            if (steps == 0)
                goto end;
            WalkPathForward(seg, pos, 1);
            steps--;
            seg = D_800B0B20;
            pos = D_800B0F3C;
            if (seg == start)
                goto again;
        }
        for (; steps > 0; steps--) {
            next = gPathSegments[seg].first;
            a0 = gPathNodes[next + pos].ang;
            pos--;
            next = -1;
            if (pos < 0) {
                for (i = 0; i < gPathSegments[seg].nBack; i++) {
                    if (next == -1 || rand() < 0x4000) {
                        next = D_800B0A84[gPathSegments[seg].link + gPathSegments[seg].nLinks + i];
                        if (D_800B0A20 != 0)
                            break;
                    }
                }
                if (next != -1) {
                    pos = gPathSegments[next].count - 2;
                    seg = next;
                } else {
                    pos = 0;
                }
            }
            i = gPathNodes[gPathSegments[seg].first + pos].ang - a0;
            if (i > 0x800)
                i -= 0x1000;
            else if (i < -0x800)
                i += 0x1000;
            D_800B0CBE += i;
        }
end:
        D_800B0B20 = seg;
        D_800B0F3C = pos;
    }
    D_800B0A20 = 0;
}
