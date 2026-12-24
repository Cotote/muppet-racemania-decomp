/* verify-rodata: 0x800E42C8 */
#include "memcard.h"
unsigned strlen(char *);
unsigned strlen(char *);
int sprintf(char *, char *, ...);
void TextToSjis(u8 *, u16 *);

/* fills in the Sony header of a new save file */
void MakeCardHeader(CARD_HEADER *h, char *title, u8 blocks) {
    char buf[40];
    short i, j;

    h->magic[0] = 'S';
    h->magic[1] = 'C';
    h->type = gCard->iconFrames + 0x10;
    h->blocks = blocks;
    if (strlen(title) + (sizeof("MUPPET RACEMANIA: ") - 1) >= 32)
        title[13] = 0;
    sprintf(buf, "%s%s", "MUPPET RACEMANIA: ", title);
    for (i = 0; i < 32; i++)
        h->title[i] = 0;
    TextToSjis(buf, h->title);
    for (i = 0; i < 28; i++)
        h->reserve[i] = 0;
    if (gCard->iconFrames != 0) {
        for (i = 0; i < 16; i++)
            h->clut[i] = gCard->clut[i];
    }
    for (j = 0; j < gCard->iconFrames; j++) {
        for (i = 0; i < 128; i++)
            h->icon[j][i] = gCard->icon[j][i];
    }
}
