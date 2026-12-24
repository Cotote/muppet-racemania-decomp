/* verify-rodata: 0x800E4308 */
#include "fmv.h"
int printf(char *, ...);
extern ISOFILE gFiles[16];

/* iso_filesize */
int iso_filesize(int fd) {
    if (gFiles[fd - 1].fd != fd) {
        printf("iso9660.c:iso_filesize:this fd is not valid\n");
        return -1;
    }
    return gFiles[fd - 1].size;
}
