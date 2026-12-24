#include "memcard.h"
void memcpy(void *, void *, int);
u8 ReadSaveFile(int, int, void *, int);
extern s8 gStatusChanged;
extern short gSaveDataSize;
extern char gSavedTimes[];
extern SAVE_DATA gBestTimes;
extern int gCardResult;
extern int gMenu[];

/* loads the chosen save file: gCardResult becomes 1 = loaded, 2 = bad file */
void LoadGame(void) {
    int *p;
    int sum;
    unsigned i;

    gCardResult = 0;
    if (ReadSaveFile(0, gMenu[0], &gCard->file[0], 0x2000)) {
        sum = 0;
        p = (int *)&gCard->file[0].data;
        for (i = 0; i < sizeof(SAVE_DATA); i += 4)
            sum += *p++;
        if (gCard->file[0].checksum == sum) {
            gCardResult = 1;
            gBestTimes = gCard->file[0].data;
        } else {
            gCardResult = 2;
        }
    } else {
        gCardResult = 2;
    }
    if (gCardResult == 1) {
        memcpy(gSavedTimes, &gBestTimes, gSaveDataSize);
        gStatusChanged = 0;
    }
}
