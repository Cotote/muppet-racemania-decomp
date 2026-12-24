/* verify-rodata: 0x800E4540 */
#include "fmv.h"
int printf(char *, ...);
extern ISOFILE gFiles[16];
extern int gOpenFiles;
int iso_get_file_info(char *, int *);

/* iso_open */
int iso_open(char *name) {
    int i;

    i = 0;
    while (gFiles[i].fd != 0) {
        i++;
        if (i == 16) {
            printf("iso9660.c:iso_open:No file descriptors free\n");
            return -1;
        }
    }
    if (iso_get_file_info(name, &gFiles[i].loc)) {
        gOpenFiles++;
        gFiles[i].fd = i + 1;
        gFiles[i].pos = gFiles[i].loc;
        return i + 1;
    }
    printf("iso9660.c:iso_open:Failed to open file %s \n", name);
    return -1;
}
