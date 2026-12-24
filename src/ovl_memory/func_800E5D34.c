/* verify-rodata: 0x800E42F0 */
#include "memcard.h"
int open(char *, int);
int close(int);
int sprintf(char *, char *, ...);
int read(int, void *, int);

/* reads file I of the card in PORT into BUF */
int ReadSaveFile(int port, int i, void *buf, int max) {
    char name[40];
    DIRENTRY *d;
    int fd;
    CARD_HEADER *h;

    d = &gCard->dir[port][i];
    if (max < d->size || (h = &gCard->header[port][i], 0) || h->magic[0] == 'E')
        return 0;
    sprintf(name, "bu%d0:%s", port, d->name);
    fd = open(name, 1);
    if (fd >= 0 && read(fd, buf, d->size) == d->size) {
        close(fd);
        return 1;
    }
    close(fd);
    return 0;
}
