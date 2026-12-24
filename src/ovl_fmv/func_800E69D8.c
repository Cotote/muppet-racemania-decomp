/* verify-rodata: 0x800E43D8 */
#include "fmv.h"
int printf(char *, ...);
void iso_int_to_pos(u32, CdlLOC *);
int CdControlF(int, void *);
int WaitEvent(int);
int CdRead(int, void *, int);
int CdReadSync(int, void *);
extern int gCdEvent;
/* one entry of a folder on the disc (numbers are split in halves because they aren't aligned) */
typedef struct {
    u8 length, extLength;
    u16 locLo, locHi; /* 0x02 */
    u16 locBig[2];
    u16 sizeLo, sizeHi; /* 0x0A */
    u16 sizeBig[2];
    u8 date[7]; /* 0x12 */
    u8 flags;   /* 0x19 2 = folder */
    u8 unit, gap;
    u16 volume[2]; /* 0x1C */
    u8 nameLength; /* 0x20 */
    char name[1];
} ENTRY;
extern u8 gSectorCache[0x2000];
extern int gCacheSector, gCacheFolder, gFolderSize;
extern int gCacheSize;
int iso_scan_folder(char *, int *);

static inline void ReadFolder(int sector) {
    CdlLOC loc;

    gCacheSize = 0x2000;
    iso_int_to_pos(sector, &loc);
    CdControlF(0x15, &loc);
    WaitEvent(gCdEvent);
    CdRead(4, gSectorCache, 0x80);
    CdReadSync(0, 0);
}

/* find_file: searches a folder for a file; remembers the last folder it read */
int find_file(char *name, int folder, int *out) {
    int r, last, s;

    if (folder != gCacheSector && folder != gCacheFolder) {
        ReadFolder(folder);
        gCacheFolder = folder;
        gCacheSector = folder;
        gFolderSize = ((ENTRY *)gSectorCache)->sizeLo | (((ENTRY *)gSectorCache)->sizeHi << 16);
    }
    r = iso_scan_folder(name, out);
    if (r == 1)
        return 1;
    if (r == -1 && gFolderSize <= 0x2000) {
        printf("iso9660:find_file: Can't find file in directory path (and dir fitted in cache!)\n");
        return 0;
    }
    last = gCacheSector;
    s = gCacheFolder;
    do {
        if (s == last) {
            s += 4;
            if ((s - gCacheFolder) * 2048 >= gFolderSize) {
                printf("iso9660:find_file: Can't find file in directory path (skipped last cache)\n");
                return 0;
            }
        }
        ReadFolder(s);
        gCacheSector = s;
        r = iso_scan_folder(name, out);
        s += 4;
    } while (r == 0);
    if (r == 1)
        return 1;
    printf("iso9660:find_file: Can't find file in directory path(exhausted)\n");
    return 0;
}
