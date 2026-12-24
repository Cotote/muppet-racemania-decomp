#include "names.h"
typedef struct { char s[2]; } Str2;
typedef struct { unsigned char minute, second, sector, track; unsigned int size; char name[16]; } CdlFILE;
char *strcpy_(char *, char *);
char *strcat(char *, char *);
int CdSearchFile(CdlFILE *, char *);
extern char D_800B0764[];
char D_800B0768[2] = "\\";
extern char D_800B076C[];
extern char gCdPath[];

static inline void StrToUpper(char *s) {
    short i;

    i = 0;
    while (s[i] != 0) {
        if (s[i] >= 'a' && s[i] <= 'z') {
            s[i] += 0xE0;
        }
        i++;
    }
}

static inline void MakeCdPath(char *name) {
    *(Str2 *)gCdPath = *(Str2 *)D_800B0768;
    strcat(gCdPath, name);
    strcat(gCdPath, D_800B076C);
}

static inline int WaitCdFile(char *name) {
    CdlFILE fp;

    while (!CdSearchFile(&fp, name)) {
    }
    return fp.size;
}

/* returns the size of a file on the CD */
int GetFileSize(char *name) {
    char path[160];

    strcpy_(path, D_800B0764);
    strcat(path, name);
    StrToUpper(path);
    MakeCdPath(path);
    return WaitCdFile(gCdPath);
}

void CdControlB(int, char *, int);
void CdSetDebug(int);
void CdMix(unsigned char *);
void CdControl(int, int, int);
extern short gMusicVolume;

/* restarts CD audio playback at the music volume */
void RestartCdAudio(void) {
    char mode;

    mode = 5;
    CdControlB(14, &mode, 0);
    CdSetDebug(0);
    {
        unsigned char attr[4];

        attr[1] = 0;
        attr[3] = 0;
        attr[0] = gMusicVolume;
        attr[2] = gMusicVolume;
        CdMix(attr);
    }
    CdControl(12, 0, 0);
}
