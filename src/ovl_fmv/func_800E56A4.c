/* verify-rodata: 0x800E3FD8 */
#include "fmv.h"
int printf(char *, ...);

/* error report: the message itself never gets printed, only "Warning!!!!" */
void DError(char *msg, int fatal) {
    printf("Warning!!!  ");
}
