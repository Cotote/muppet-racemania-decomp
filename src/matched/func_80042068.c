#include "names.h"
extern char gTextBuf[];
extern char D_800DD6E8[];
extern char D_800AFF10[];
int D_800B0A5C;  /* defined in this module ($gp) */
extern void strcpy_(char *, char *);
extern void strcat(char *, char *);
extern int LoadFile(char *, int);
void LoadTerFile(int *a) {
    strcpy_(gTextBuf, D_800DD6E8);
    strcat(gTextBuf, D_800AFF10);
    D_800B0A5C = LoadFile(gTextBuf, *a);
}
