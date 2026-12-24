#include "names.h"
typedef struct { unsigned char on, mode, f2; char pad[0x3D]; } Pad;
extern short D_800B0640[];
extern Pad D_800D4BEA[];

void SetPadMotor(short port, short v) {
    if (D_800B0640[port] == 7 && (D_800D4BEA[port].on != (v & 1) || D_800D4BEA[port].mode != (v & 0xFE))) {
        D_800D4BEA[port].on = v & 1;
        D_800D4BEA[port].mode = v & 0xFE;
        D_800D4BEA[port].f2 = 0;
    }
}
