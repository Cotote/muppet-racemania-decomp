#include "memcard.h"
int open(char *, int);
int close(int);
int write(int, void *, int);

/* writes the header and the save data */
int WriteSaveFile(CARD_HEADER *h, char *name, void *data) {
    int fd = open(name, 2);

    if (fd >= 0 && write(fd, h, 0x200) == 0x200 && write(fd, data, 0x480) == 0x480) {
        close(fd);
        return 1;
    }
    close(fd);
    return 0;
}
