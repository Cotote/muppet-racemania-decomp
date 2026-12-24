/* verify-rodata: 0x800E4364 */
#include "fmv.h"
int printf(char *, ...);
extern ISOFILE gFiles[16];
void iso_int_to_pos(u32, CdlLOC *);
int CdControlF(int, void *);
int WaitEvent(int);
int CdRead(int, void *, int);
int CdReadSync(int, void *);
extern int gCdEvent;
void *DAlloc(HEAP *, int);
int OpenEvent(int, int, int, void *);
int EnableEvent(int);
void EnterCriticalSection(void);
void ExitCriticalSection(void);
int CdSync(int, u8 *);
extern u8 gCdStatus[];
extern HEAP *gIsoHeap;
extern int gPathTableSize;
extern u8 *gPathTable;
extern int gOpenFiles;
extern u32 gTrackStart;
#define BCD(n) (((n) >> 4) * 10 + ((n) & 15))

/* iso_init: finds out how the disc is laid out and loads its list of folders */
int iso_init(HEAP *h) {
    u8 sector[0x1000];
    CdlLOC loc;
    int size;
    int i;

    EnterCriticalSection();
    gCdEvent = OpenEvent(0xF0000003, 0x20, 0x2000, 0);
    EnableEvent(gCdEvent);
    ExitCriticalSection();
    CdSync(1, gCdStatus);
    gTrackStart = BCD(gCdStatus[5]) * 75 + BCD(gCdStatus[6]);
    iso_int_to_pos(16, &loc);
    CdControlF(0x15, &loc);
    WaitEvent(gCdEvent);
    CdRead(1, sector, 0x80);
    CdReadSync(0, 0);
    if (sector[0] != 1) {
        printf("iso9660.c:iso_init: Wrong prim volume descriptor\n");
        return 0;
    }
    gIsoHeap = h;
    gPathTableSize = *(int *)&sector[0x84];
    size = (gPathTableSize + 0x7FF) >> 11 << 11;
    gPathTable = DAlloc(h, size);
    if (gPathTable == 0) {
        printf("iso9660.c:iso_init: failed to allocate memory for path table\n");
        return 0;
    }
    iso_int_to_pos(*(int *)&sector[0x8C], &loc);
    CdControlF(0x15, &loc);
    WaitEvent(gCdEvent);
    CdRead(size / 2048, gPathTable, 0x80);
    CdReadSync(0, 0);
    gOpenFiles = 0;
    for (i = 0; i < 16; i++)
        gFiles[i].fd = 0;
}
