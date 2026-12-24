#include "names.h"
unsigned short gMusicFlags;  /* defined in this module ($gp) */
int IsMusicPlaying(void) {
    return gMusicFlags & 1;
}
