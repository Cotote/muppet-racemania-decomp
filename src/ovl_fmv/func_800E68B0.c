#include "fmv.h"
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
int iso_same_file(char *, char *, u8);

/* looks for a file in the 4 sectors in memory: 1 = found, 0 = not here, -1 = end of folder */
int iso_scan_folder(char *name, int *out) {
    int pos;
    ENTRY *e;

    pos = 0;
    e = (ENTRY *)gSectorCache;
    for (;;) {
        if (!(e->flags & 2) && iso_same_file(name, e->name, e->nameLength)) {
            out[0] = e->locLo | (e->locHi << 16);
            out[1] = e->sizeLo | (e->sizeHi << 16);
            return 1;
        }
        pos += e->length;
        if ((gCacheSector - gCacheFolder) * 2048 + pos >= gFolderSize)
            return -1;
        if (pos >= 0x2000)
            return 0;
        e = (ENTRY *)&gSectorCache[pos];
        if (e->length == 0) {
            pos = ((pos + 0x7FF) >> 11) << 11;
            if ((gCacheSector - gCacheFolder) * 2048 + pos >= gFolderSize)
                return -1;
            if (pos >= 0x2000)
                return 0;
            e = (ENTRY *)&gSectorCache[pos];
        }
    }
}
