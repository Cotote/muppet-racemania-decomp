#include "memcard.h"
int open(char *, int);
int close(int);

/* makes a new empty file */
int CreateSaveFile(char *name, int blocks) {
    int fd = open(name, (blocks << 16) | 0x200);

    if (fd < 0) {
        close(fd);
        return 0;
    }
    close(fd);
    return 1;
}
