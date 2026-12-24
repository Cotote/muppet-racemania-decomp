#include "names.h"
/* ReadFile - CD file reader. The read mode starts at 0 and gets the
 * double-speed bit (0x80) just before the read. */
typedef struct { unsigned char minute, second, sector, track; int size; char name[16]; } CdlFILE;
void CdControl(int, int, int);
int CdSearchFile(CdlFILE *, char *);
int CdControlB(int, void *, int);
int CdRead(int, char *, int);
int CdReadSync(int, int);
void memcpy(void *, void *, int);
int D_800B0750;
short gMusicFlags;
extern char D_800D4220[];

/* reads a whole CD file into buf; returns its size, 1 if empty, 0 on failure */
int ReadFile(char *name, char *buf) {
    CdlFILE fp;
    int size;
    int sectors;
    int mode = 0;

    D_800B0750 = 0;
    gMusicFlags = 0;
    CdControl(11, 0, 0);
    while (CdSearchFile(&fp, name) == 0) {
    }
    size = fp.size;
    if (size == 0)
        return 1;
    if (CdControlB(21, &fp, 0) == 0)
        return 0;
    sectors = (size + 2047) / 2048;
    if (size < sectors * 2048)
        memcpy(D_800D4220, buf + size, sectors * 2048 - size);
    mode |= 0x80;
    if (CdRead(sectors, buf, mode) == 0)
        return 0;
    while (CdReadSync(1, 0) > 0) {
    }
    if (size < sectors * 2048)
        memcpy(buf + size, D_800D4220, sectors * 2048 - size);
    return size;
}
