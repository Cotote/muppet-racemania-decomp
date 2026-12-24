#include "names.h"
typedef struct { char s[2]; } Str2;
typedef struct { unsigned char minute, second, sector, track; unsigned int size; char name[16]; } CdlFILE;
void CdMix(unsigned char *);
char *strcat(char *, char *);
int CdSearchFile(CdlFILE *, char *);
extern short gMusicVolume;
extern short gSoundVolume;
char D_800B0768[2] = "\\";
extern char D_800B076C[];
extern char gCdPath[];

void SetVolumes(short music, short sfx) {
    unsigned char attr[4];

    gMusicVolume = music;
    attr[0] = music;
    attr[2] = music;
    gSoundVolume = sfx;
    attr[1] = 0;
    attr[3] = 0;
    CdMix(attr);
}

/* upper-cases a string in place */
void StrToUpper(char *s) {
    short i;

    i = 0;
    while (s[i] != 0) {
        if (s[i] >= 'a' && s[i] <= 'z') {
            s[i] += 0xE0;
        }
        i++;
    }
}

/* builds "\NAME;1" in the CD path buffer */
void MakeCdPath(char *name) {
    *(Str2 *)gCdPath = *(Str2 *)D_800B0768;
    strcat(gCdPath, name);
    strcat(gCdPath, D_800B076C);
}

/* waits until the CD file is found; returns its size */
int WaitCdFile(char *name) {
    CdlFILE fp;

    while (!CdSearchFile(&fp, name)) {
    }
    return fp.size;
}
