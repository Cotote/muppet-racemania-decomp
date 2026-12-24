#include "names.h"
typedef struct { unsigned char minute, second, sector, track; unsigned int size; char name[16]; } CdlFILE;
typedef struct { char *name; int start; int end; } CdTrack;
int CdSearchFile(CdlFILE *, char *);
int CdPosToInt(CdlFILE *);
void CdReadyCallback(void (*)(void));
void XaReadyCallback(void);
extern CdTrack D_800ABF78[];
int D_800B0738;

/* finds the 16 music files on the CD and records their sector ranges */
void FindMusicFiles(void) {
    CdlFILE fp;

    for (D_800B0738 = 0; D_800B0738 < 16; D_800B0738++) {
        if (CdSearchFile(&fp, D_800ABF78[D_800B0738].name) == 0) {
            D_800ABF78[D_800B0738].start = 0;
            D_800ABF78[D_800B0738].end = 0;
        } else {
            D_800ABF78[D_800B0738].start = CdPosToInt(&fp);
            D_800ABF78[D_800B0738].end = D_800ABF78[D_800B0738].start + (fp.size >> 11) - 1;
        }
    }
    CdReadyCallback(XaReadyCallback);
}
