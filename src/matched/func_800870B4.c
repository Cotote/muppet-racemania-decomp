#include "names.h"
extern char gParticles[];
extern int D_800B0C60;
extern void memset(void *, int, int);
void ClearParticles(void) {
    memset(gParticles, 0, 0xF00);
    D_800B0C60 = 0;
}
