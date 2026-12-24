/* verify-rodata: 0x800E459C */
#include "fmv.h"
int printf(char *, ...);
extern ISOFILE gFiles[16];
void iso_int_to_pos(u32, CdlLOC *);
int CdControlF(int, void *);
int WaitEvent(int);
int CdRead(int, void *, int);
int CdReadSync(int, void *);
extern int gCdEvent;

/* iso_read: reads whole sectors, returns how many */
u32 iso_read(void *buf, u32 count, int fd) {
    CdlLOC loc;
    int r;

    if (count == 0)
        return 0;
    if (gFiles[fd - 1].fd != fd) {
        printf("iso9660.c:iso_read:this fd is not valid\n");
        return 0;
    }
    fd--;
    if (gFiles[fd].pos - gFiles[fd].loc + ((gFiles[fd].size + 0x7FF) >> 11) < count)
        return 0;
    iso_int_to_pos(gFiles[fd].pos, &loc);
    do {
        CdControlF(0x15, &loc);
        WaitEvent(gCdEvent);
        CdRead(count, buf, 0x80);
        while ((r = CdReadSync(1, 0)) > 0)
            ;
    } while (r == -1);
    gFiles[fd].pos += count;
    return count;
}
