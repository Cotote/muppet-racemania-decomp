#include "memcard.h"
int sprintf(char *, char *, ...);
void MakeCardHeader(CARD_HEADER *, char *, u8);
u8 CreateSaveFile(char *, int);
u8 WriteSaveFile(CARD_HEADER *, char *, void *);
extern char D_800E3DF4[]; /* "BASLUS-01237", shared with ReadCardDir */
extern char D_800E42E4[]; /* "bu%d0:%s%s" */

/* writes a complete new save file */
int SaveNewFile(char *title, int port, void *data) {
    CARD_HEADER h;
    char name[64];
    int blocks;

    blocks = (gCard->iconFrames + 0x414) / 0x2000 + 1;
    MakeCardHeader(&h, title, blocks);
    sprintf(name, D_800E42E4, port, D_800E3DF4, title);
    if (CreateSaveFile(name, blocks))
        return WriteSaveFile(&h, name, data) != 0;
    return 0;
}
