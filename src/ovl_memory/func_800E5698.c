/* verify-rodata: 0x800E3E04 */
#include "memcard.h"
int sprintf(char *, char *, ...);
int format(char *);

/* formats a card; 1 if it worked */
int FormatCard(int port) {
    char dev[16];

    sprintf(dev, "bu%.2x:", port);
    return format(dev);
}
