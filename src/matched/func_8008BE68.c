#include "common.h"
/* CheckUnlocks - save-data progress check: counts cleared cells (bit flags) of the 6x4 cup grid, unlocks
 * neighbour cells and the bonus rows (row 6), sets cup-complete bits in D_800E02B0[] and the trophy
 * bits in D_800E02B9 (event id -> D_800B0800), and stores the total star count in D_800E02B8. */

extern u16 gCourseFlags[7][4][4];
extern s8 gCourseGrid[9][4];
extern s8 D_800B0800;
extern u8 D_800E02B0[];
extern u8 D_800E02B6;
extern u16 D_800E0256, D_800E026E;
#define B(n) D_800E02B0[n]
extern s8 D_800E02B8;
extern int D_800E02BC;

/* the do/while(0) macro wrapper is needed for the register allocation (loop notes) */
#define PLAY_EVENT(e) do { c = (e); if (c != -1) D_800B0800 = c; } while (0)

void CheckUnlocks(void) {
    short c8, c10, c20, all;
    short cnt[3];
    short i, j;
    short f;
    s8 c;
    u8 old;
    int n;

    all = 0;
    c20 = 0;
    c8 = 0;
    c10 = 0;
    cnt[0] = 0;
    cnt[1] = 0;
    cnt[2] = 0;
    for (i = 0; i < 6; i++) {
        for (j = 0; j < 3; j++) {
            if (gCourseFlags[i][j][0] & 1) {
                cnt[j]++;
                if ((gCourseFlags[i][j][0] & 2) && !(gCourseFlags[i][j + 1][0] & 1)) {
                    gCourseFlags[i][j + 1][0] |= 1;
                    PLAY_EVENT(gCourseGrid[i][j + 1]);
                }
                f = gCourseFlags[i][j][0];
                if ((f & 0x127) == 0x127) all++;
                if (f & 0x20) c20++;
                if (f & 8) c8++;
                if (f & 0x10) c10++;
            }
        }
        f = gCourseFlags[i][3][0];
        if (f & 1) {
            if ((f & 0x127) == 0x127) all++;
            if (f & 0x20) c20++;
            if (f & 8) c8++;
            if (f & 0x10) c10++;
        }
    }
    if (cnt[0] == 6) B(0) |= 1;
    if (cnt[1] == 6) B(2) |= 1;
    if (cnt[2] == 6) B(4) |= 1;
    if ((*(int *)D_800E02B0 & 0x20002) == 0x20002) D_800E02B6 |= 1;
    if (c8 == 24 && !(D_800E0256 & 1)) {
        D_800E0256 |= 1;
        D_800B0800 = 0x1A;
    }
    if (c10 == 24 && !(gCourseFlags[6][1][0] & 1)) {
        gCourseFlags[6][1][0] |= 1;
        D_800B0800 = 0x1B;
    }
    if (c20 == 24 && !(gCourseFlags[6][2][0] & 1)) {
        gCourseFlags[6][2][0] |= 1;
        D_800B0800 = 0x1C;
        D_800E02BC |= 0x1000000;
    }
    if (all == 24 && (*(int *)D_800E02B0 & 0x20002) == 0x20002 && (B(4) & 2) && !(D_800E026E & 1)) {
        D_800E026E |= 1;
        D_800B0800 = 0x1F;
    }
    old = B(9);
    if (D_800E026E & 2) B(9) |= 1;
    for (i = 0; i < 7; i++)
        for (j = 0; j < 4; j++)
            if ((gCourseFlags[i][j][0] & 0x1FF) != 0x1FF) goto skip;
    if ((B(0) & 2) && B(1) >= 30 && (B(2) & 2) && B(3) >= 30 && (B(4) & 2) && B(5) >= 20)
        B(9) |= 2;
skip:
    if ((s8)B(9) != (s8)old) D_800B0800 = 0x1D;
    n = 0;
    if ((B(0) & 2) && B(1) >= 30) n++;
    if ((B(2) & 2) && B(3) >= 30) n++;
    if ((B(4) & 2) && B(5) >= 20) n++;
    for (i = 0; i < 7; i++)
        for (j = 0; j < 4; j++)
            if ((gCourseFlags[i][j][0] & 0x1FF) == 0x1FF) n++;
    D_800E02B8 = n;
}
