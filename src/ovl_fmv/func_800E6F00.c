#include "fmv.h"
extern ISOFILE gFiles[16];
extern int gOpenFiles;

/* iso_close */
void iso_close(int fd) {
    if (gFiles[fd - 1].fd != 0) {
        gFiles[fd - 1].fd = 0;
        gOpenFiles--;
    }
}
