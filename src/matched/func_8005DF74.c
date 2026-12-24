/* verify-rodata: 0x80022704 */
#include "common.h"
/* ShowNextPicture - shows the next full-screen picture: the title, Midway and two legal screens in turn
 * (D_800B0814 = -1, -5, -7, -8), otherwise a random loading screen "load_NN" different from the last. */
char *strcpy(char *, const char *);
extern int rand(void);
extern void LoadResourcePack(char *);
extern s8 D_800B0812;
extern short D_800B0814;
extern char gTextBuf[];
extern char gHeapArea[];
u8 D_800B0638;
char *gWorkBuffer;
int D_800B0FA0;

void ShowNextPicture(void) {
    short n;

    if (D_800B0638 != 0)
        gWorkBuffer = gHeapArea + D_800B0FA0;
    else
        gWorkBuffer = gHeapArea;
    D_800B0812 = 0;
    if (D_800B0814 == -1) {
        strcpy(gTextBuf, "gfx\\r_mania.raw");
        D_800B0814 = -2;
    } else if (D_800B0814 == -5) {
        strcpy(gTextBuf, "gfx\\midway.raw");
        D_800B0814 = -1;
    } else if (D_800B0814 == -7) {
        strcpy(gTextBuf, "gfx\\legal1.raw");
        D_800B0814 = -1;
    } else if (D_800B0814 == -8) {
        strcpy(gTextBuf, "gfx\\legal2.raw");
        D_800B0814 = -1;
    } else {
        strcpy(gTextBuf, "gfx\\load_??.raw");
    again:
        n = rand() / 1490;
        if (n == D_800B0814)
            goto again;
        D_800B0814 = n;
        gTextBuf[9] = n / 10 + '0';
        gTextBuf[10] = n % 10 + '0';
    }
    LoadResourcePack(gTextBuf);
}
