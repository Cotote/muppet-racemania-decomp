#include "common.h"
typedef struct { u8 pad[0x32]; u16 flags; u8 pad2[7]; u8 x3B; } Obj;
void SetPolyCode(Obj *o) {
    o->x3B = 0x2C;
    if ((o->flags & 0x60) != 0x60) {
        o->x3B = 0x2E;
    }
}
