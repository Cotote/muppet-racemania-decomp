/* verify-rodata: 0x800E3DDC */
#include "memcard.h"
int sprintf(char *, char *, ...);
DIRENTRY *firstfile(char *, DIRENTRY *);
DIRENTRY *nextfile(DIRENTRY *, DIRENTRY *);
int open(char *, int);
int read(int, void *, int);
int close(int);
int func_800932F0(char *, char *, int);
void LoadFileIcon(int, int);

/* reads the directory and every file header of the card in PORT */
int ReadCardDir(int port) {
    char dev[8];
    char name[40];
    DIRENTRY *d;
    int i, fd, n;
    int size;
    u8 *own;

    gCard->count[port] = 0;
    sprintf(dev, "bu%d0", port);
    for (i = 0; i < 16; i++) {
        gCard->header[port][i].magic[0] = 'E';
        gCard->header[port][i].magic[1] = 'E';
    }
    gCard->gameFiles[port] = 0;
    gCard->freeBlocks[port] = 15;
    sprintf(name, "%s:*", dev);
    i = 0;
    d = firstfile(name, gCard->dir[port]);
    if (d != gCard->dir[port]) {
        gCard->noFiles[port] = 1;
        gCard->state[port] = 2;
    } else {
        gCard->noFiles[port] = 0;
        for (i = 0; i < 16;) {
            if (d != &gCard->dir[port][i])
                break;
            i++;
            d = nextfile(&gCard->dir[port][i], d);
        }
        gCard->count[port] = i;
        for (i--; i >= 0; i--) {
            size = 0x200;
            sprintf(name, "%s:%s", dev, gCard->dir[port][i].name);
            fd = open(name, 1);
            if (fd < 0) {
                close(fd);
                gCard->state[port] = 2;
                return 0;
            }
            if (read(fd, &gCard->header[port][i], 0x200) != size) {
                close(fd);
                gCard->state[port] = 2;
                return 0;
            }
            LoadFileIcon(port, i);
            gCard->freeBlocks[port] -= gCard->header[port][i].blocks;
            if (func_800932F0(gCard->dir[port][i].name, "BASLUS-01237", 12) == 0) {
                gCard->gameFiles[port]++;
                gCard->isOurs[port][i] = 1;
            } else {
                gCard->isOurs[port][i] = 0;
            }
            close(fd);
        }
    }
    for (i = 0; i < 16; i++) {
        gCard->header[port][i].reserve[0] = 0;
        gCard->header[port][i].reserve[1] = 0;
    }
    gCard->state[port] = 3;
    return 1;
}
