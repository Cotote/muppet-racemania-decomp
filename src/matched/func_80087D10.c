#include "names.h"
typedef struct { unsigned char f0, speed, accel, handling; char pad[4]; } Stats;
int FindCharacterSlot(int);
extern Stats D_800ACDB0[];
extern short D_800B0CE2;
extern short D_800B0CE4;
extern short D_800B0DEC;
extern short D_800B0DEE;
extern short D_800B0F2C;
extern short D_800B0F30;

void CalcStatRanges(void) {
    short i;

    D_800B0DEC = 999;
    D_800B0CE2 = 999;
    D_800B0F2C = 999;
    D_800B0DEE = -1;
    D_800B0CE4 = -1;
    D_800B0F30 = -1;
    for (i = 0; i < 48; i++) {
        if (FindCharacterSlot(i) != -1) {
            if (D_800ACDB0[i].accel < D_800B0F2C) {
                D_800B0F2C = D_800ACDB0[i].accel;
            }
            if (D_800ACDB0[i].accel > D_800B0F30) {
                D_800B0F30 = D_800ACDB0[i].accel;
            }
            if (D_800ACDB0[i].handling < D_800B0CE2) {
                D_800B0CE2 = D_800ACDB0[i].handling;
            }
            if (D_800ACDB0[i].handling > D_800B0CE4) {
                D_800B0CE4 = D_800ACDB0[i].handling;
            }
            if (D_800ACDB0[i].speed < D_800B0DEC) {
                D_800B0DEC = D_800ACDB0[i].speed;
            }
            if (D_800ACDB0[i].speed > D_800B0DEE) {
                D_800B0DEE = D_800ACDB0[i].speed;
            }
        }
    }
}
