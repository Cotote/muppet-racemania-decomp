#include "names.h"
int gNumSprites3D;  /* defined in this module ($gp) */
extern char gSprites3D[];
extern void func_80011E3C(char *, int);
void FlushSprites3D(void) {
    func_80011E3C(gSprites3D, gNumSprites3D);
    gNumSprites3D = 0;
}
