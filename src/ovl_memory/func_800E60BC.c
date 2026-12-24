/* verify-rodata: 0x800E4308 */
#include "memcard.h"
void memcpy(void *, void *, int);
int sprintf(char *, char *, ...);
unsigned strlen(char *);
void SjisToText(u16 *, char *);
void DeleteSaveFile(int, char *);
u8 SaveNewFile(char *, int, void *);
extern s8 gStatusChanged;
extern short gSaveDataSize;
extern char gSavedTimes[];
extern SAVE_DATA gBestTimes;
extern int gCardResult;
extern int gMenu[];

/* saves the game: picks the next free number for the title, then writes the file */
void SaveGame(void) {
    char title[192];
    char used[100];
    int *p;
    int sum;
    unsigned k;
    int f;
    short i, num, top;

    gCardResult = 0;
    for (i = 0; i < 100; i++)
        used[i] = 0;
    top = -1;
    for (f = 0; f < gCard->count[0]; f++) {
        if (gCard->isOurs[0][f] == 1) {
            SjisToText(gCard->header[0][f].title, title);
            k = strlen(title);
            num = (title[k - 2] - '0') * 10 + (title[k - 1] - '0');
            if (num > top)
                top = num;
            used[num] = 1;
        }
    }
    num = top + 1;
    if (num >= 100) {
        num = 99;
        for (i = 0; i < 100; i++) {
            if (used[i] == 0) {
                num = i;
                break;
            }
        }
    }
    sprintf(title, "%.2d/%i:%.2d", gBestTimes.percent, 31, num);
    if (gCard->header[0][gMenu[0]].magic[0] != 'E')
        DeleteSaveFile(0, gCard->dir[0][gMenu[0]].name);
    gCard->file[0].data = gBestTimes;
    sum = 0;
    p = (int *)&gCard->file[0].data;
    for (f = 0; f < sizeof(SAVE_DATA); f += 4)
        sum += *p++;
    gCard->file[0].checksum = sum;
    if (SaveNewFile(title, 0, &gCard->file[0].checksum) == 1)
        gCardResult = 4;
    else
        gCardResult = 3;
    if (gCardResult == 4) {
        memcpy(gSavedTimes, &gBestTimes, gSaveDataSize);
        gStatusChanged = 0;
    }
}
