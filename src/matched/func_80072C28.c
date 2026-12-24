#include "common.h"
/* UseOwnVehicle - if the picked kart is locked for the picked character, switches the player to that
 * character's own kart. IsSet: unlock bit test (gVehicleUnlocks[chr][2]). */
typedef struct { s8 car, chr; } Pick;
typedef struct { u8 pad[0x13]; u8 id; } CarInfo;
extern u16 gModeFlags;
extern Pick gMenuCursor[];
extern u8 D_800AC6A4[];
extern u8 D_800AC6C0[];
extern int gVehicleUnlocks[][2];
extern CarInfo gCharacterInfo[];
extern s8 D_800B07A8[];

static inline int IsSet(short car, short chr) {
    return gVehicleUnlocks[car][chr / 32] & (1 << (chr & 0x1F));
}

void UseOwnVehicle(short player, short check) {
    short car, chr;
    short i;
    s8 c;
    if (gModeFlags & 0x80)
        return;
    car = (s8)D_800AC6A4[gMenuCursor[player].car];
    chr = (s8)D_800AC6C0[gMenuCursor[player].chr];
    if (chr != -1 && check != 0) {
        if (IsSet(car, chr))
            return;
    }
    for (i = 0; i < 25; i++) {
        c = D_800AC6C0[i];
        if (c != -1 && c == gCharacterInfo[car].id) {
            D_800B07A8[player] = i;
            gMenuCursor[player].chr = i;
            return;
        }
    }
}
