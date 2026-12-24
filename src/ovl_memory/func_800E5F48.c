/* verify-rodata: 0x800E42FC */
#include "memcard.h"
int sprintf(char *, char *, ...);
int erase(char *);

/* deletes a file */
void DeleteSaveFile(int port, char *file) {
    char name[64];

    sprintf(name, "bu%.2x:%s", port, file);
    erase(name);
}
