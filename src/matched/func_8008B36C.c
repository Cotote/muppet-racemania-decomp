#include "common.h"
/* BuildRivalList - builds the list of rivals for character `ch` in D_800C2FE8: the character's own id
 * first, then every table entry (not -1, not that id) whose bit is set in the character's rival mask;
 * ends with -1 and stores the count in D_800B0B70. */
typedef struct { char pad0[0x13]; u8 id; } Char;
extern Char gCharacterInfo[];
extern s8 D_800AC6C0[];
s8 D_800B0B70;
extern s8 D_800C2FE8[];
extern int gVehicleUnlocks[][2];

static inline int IsSet(int car, short chr) {
    return gVehicleUnlocks[car][chr / 32] & (1 << (chr & 0x1F));
}

void BuildRivalList(s8 ch) {
    short n = 1;
    short i;
    short c;

    D_800C2FE8[0] = gCharacterInfo[ch].id;
    for (i = 0; i < 25; i++) {
        c = D_800AC6C0[i];
        if (c != -1 && c != D_800C2FE8[0] && IsSet(ch, c)) {
            D_800C2FE8[n] = c;
            n++;
        }
    }
    D_800C2FE8[n] = -1;
    D_800B0B70 = n;
}
