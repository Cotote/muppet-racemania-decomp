#include "names.h"
/* FindLastMusicSlot - finds the last used slot (from 3 down to 1) of the music/jingle queue D_800B0742:
 * skips entries that are -1 or don't have the top bit set. Returns the slot index (0 if none).
 * QueueTrackMusic - puts the current course's music id into queue slot i (if the course has one). */
typedef struct { char pad0[7]; signed char music; char pad8[4]; } CourseInfo;
extern CourseInfo gCourseInfo[];
extern short D_800B0742[];
extern short D_800B0744[];
extern int gCourse;

short FindLastMusicSlot(void) {
    short none = -1;
    short i = 3;
    int r = 3;

    while (D_800B0742[i] == none || !(D_800B0742[i] & 0x8000)) {
        i--;
        r = i;
        if (r <= 0)
            break;
    }
    return r;
}

void QueueTrackMusic(short i) {
    short s = gCourseInfo[gCourse].music;

    if (s != -1)
        D_800B0744[i] = s;
}
