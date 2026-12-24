/* verify-rodata: 0x800E4338 */
#include "fmv.h"
int printf(char *, ...);
extern ISOFILE gFiles[16];

/* iso_fileloc */
int iso_fileloc(int fd) {
    if (gFiles[fd - 1].fd != fd) {
        printf("iso9660.c:iso_fileloc:this fd is not valid\n");
        return -1;
    }
    return gFiles[fd - 1].loc;
}
