#include "names.h"
/* PickTournamentCourses - picks the cup's 6 course order into D_800C1DE8: cups 0-2 use the fixed table D_800AD078,
 * otherwise 6 distinct random entries (rand() / 2731 -> 0..11).
 * Notes: the cup number is read once; one short `r` is both the table offset and the random pick; the
 * retry loop is a goto (a do-while makes loop.c hoist the `used` base into an $s register). */
int rand(void);
extern unsigned char D_800AD078[];
extern unsigned char D_800C1DE8[];
extern unsigned char D_800C1E48;

void PickTournamentCourses(void) {
    char used[12];
    short i;
    short r;
    unsigned char n;

    n = D_800C1E48;
    if (n < 3) {
        r = n * 6;
        for (i = 0; i < 6; i++) {
            D_800C1DE8[i] = D_800AD078[r + i];
        }
        return;
    }
    for (i = 0; i < 12; i++) {
        used[i] = 0;
    }
    for (i = 0; i < 6; i++) {
    again:
        r = rand() / 2731;
        if (used[r] != 0)
            goto again;
        D_800C1DE8[i] = D_800AD078[r];
        used[r] = 1;
    }
}
