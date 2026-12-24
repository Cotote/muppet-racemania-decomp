#include "common.h"
/* QueueRaceJingle - during a race (not paused, not finished, lap/time conditions): queues the next of 7
 * cycling jingles (0xD0 + n) in the first free slot, then the course music after it.
 * Scan / PutMusic are inline copies of FindLastMusicSlot / QueueTrackMusic (same source file). */
typedef struct { u8 pad[0xE]; u8 flags; u8 id; u8 v; u8 pad2[3]; } CarInfo;
typedef struct { char pad0[7]; signed char music; char pad8[4]; } CourseInfo;
extern u8 D_800B0BD2;
extern CarInfo gCharacterIcons[];
extern short D_800B0742[];
extern short D_800B0744[];
extern short gMode;
extern int gCourse;
extern CourseInfo gCourseInfo[];

static inline int Scan(void) {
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

static inline void PutMusic(short i) {
    short s = gCourseInfo[gCourse].music;

    if (s != -1)
        D_800B0744[i] = s;
}

s8 D_800B074C;
extern u16 gModeFlags;
extern s8 gSplitScreen;
extern short D_800C34E8;
extern u8 D_800C3566;

void QueueRaceJingle(void) {
    int i;

    if (D_800B0BD2 == 0 && gMode == 1 && gSplitScreen == 0 && D_800C3566 < 2 &&
        (!(gModeFlags & 8) || D_800C34E8 < 1000)) {
        i = Scan();
        if (i != 3) {
            D_800B0744[i] = ((s8)D_800B074C + 0xD0) | 0xC000;
            D_800B074C = ((s8)D_800B074C + 1) % 7;
            if ((short)(i + 1) < 3)
                PutMusic(i + 1);
        }
    }
}
