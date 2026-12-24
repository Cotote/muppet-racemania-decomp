#include "names.h"
extern char D_800AFEE8[];
extern void strcpy_(char *, char *);
extern void strcat(char *, char *);
extern void LoadFile(char *, int);
extern void RegisterTextures(int, int *);
void LoadModelFile(char *name, int b, int *c) {
    char buf[128];
    strcpy_(buf, name);
    strcat(buf, D_800AFEE8);
    LoadFile(buf, *c);
    RegisterTextures(b, c);
}
