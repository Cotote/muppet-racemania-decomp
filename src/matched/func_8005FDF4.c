#include "names.h"
typedef struct { char s[2]; } Str2;
char *strcpy_(char *, char *);
char *strcat(char *, char *);
int ReadFileRetry(char *, int);
short D_800B073C;
short D_800B073E;
signed char gMusicTrack;
int D_800B0750;
int D_800B075C;
short gMusicFlags;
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

static inline void MakeCdPathTail(char *name) {
    *(Str2 *)gCdPath = *(Str2 *)D_800B0768;
    strcat(gCdPath, name);
    strcat(gCdPath, D_800B076C);
}

/* starts streaming a music file from the CD */
int LoadFile(char *name, int mode) {
    char path[160];
    int r;

    strcpy_(path, D_800B0764);
    strcat(path, name);
    D_800B073E = 60;
    D_800B073C = 60;
    gMusicTrack = -1;
    D_800B0750 = 0;
    gMusicFlags = 0;
    StrToUpper(path);
    MakeCdPathTail(path);
    r = ReadFileRetry(gCdPath, mode);
    D_800B075C++;
    return r;
}
