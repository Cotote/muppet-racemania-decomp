#include "common.h"
/* QueueVoiceJingle - queues a character's voice jingle (table value + extra) in the first free slot after
 * the last used one, then the course music after it (not in mode 13).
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

void QueueVoiceJingle(short car, int extra) {
    int i;
    short v;

    if (D_800B0BD2 != 0)
        return;
    if (!(gCharacterIcons[car].flags & 1))
        return;
    v = gCharacterIcons[car].v;
    if (v == 0xFF)
        return;
    i = Scan();
    if (i == 3)
        return;
    D_800B0744[i] = (v + extra) | 0x8000;
    if ((short)(i + 1) < 3 && gMode != 0xD)
        PutMusic(i + 1);
}
