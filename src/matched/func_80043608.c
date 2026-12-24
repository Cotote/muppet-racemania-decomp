#include "common.h"
/* InitPads - controller setup for both ports: selects the wanted pad mode (analog), waits until the
 * pad is stable, records its mode id and, if it has actuators, sets up the rumble buffer/alignment. */
typedef struct { u8 pad0[2]; u8 act[2]; u8 pad4[0x3C]; } PadBuf;
typedef struct { u8 b[6]; } Align6;
extern short D_800B0640[];
extern PadBuf D_800D4BE8[];
extern Align6 D_800ABC00[];
int *D_800B0660;
int D_800B0DC8;
extern int PadInfoMode(int, int, int);
extern int PadGetState(int);
extern void PadSetMainMode(int, int, int);
extern void PadSetAct(int, u8 *, int);
extern int PadSetActAlign(int, u8 *);
extern void VSync(int);

void InitPads(void) {
    short i; int n; int j; int done; PadBuf *pb;
    for (i = 0; i < 2; i++) {
        D_800B0640[i] = 0;
        n = PadInfoMode(i * 16, 4, -1);
        VSync(5);
        for (j = 0; j < n; j++) {
            if (PadInfoMode(i * 16, 4, j) == *D_800B0660) {
                VSync(6);
                PadSetMainMode(i * 16, j, 2);
                break;
            }
        }
        done = 0;
        do {
            if (PadGetState(i * 16) == 6) {
                D_800B0640[i] = PadInfoMode(i * 16, 4, 1);
                if (PadInfoMode(i * 16, 2, 0) != 0) {
                    pb = &D_800D4BE8[i];
                    pb->act[0] = 0;
                    pb->act[1] = 0;
                    PadSetAct(i * 16, pb->act, 2);
                    VSync(0x14);
                    while (PadSetActAlign(i * 16, D_800ABC00[i].b) == 0) {
                        for (D_800B0DC8 = 0; D_800B0DC8 < 6; D_800B0DC8++)
                            VSync(0);
                    }
                }
                done = 1;
            }
            if (PadGetState(i * 16) == 2)
                done = 1;
            if (PadGetState(i * 16) == 0)
                done = 1;
        } while (!done);
    }
}
