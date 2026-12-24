#include "common.h"
/* ConfirmCharacter - confirms a player's character pick (must be unlocked and not taken by another active
 * player); hidden ConfirmVehicle confirms the kart pick (unlock bits per character, gVehicleUnlocks[chr][2]). */
typedef struct { s8 car, kart; } Pick;
extern Pick gMenuCursor[];
extern u8 D_800AC6A4[];
extern u8 D_800AC6C0[];
extern u8 D_800B07CB;
extern u16 gModeFlags;
extern u8 D_800B0B28[];
extern u8 D_800B0C18[];
extern s8 D_800B0DCE[];
extern int D_800E02BC;
extern int gVehicleUnlocks[][2];

static inline int CharUnlocked(short chr) {
    return D_800E02BC & (1 << chr);
}

static inline int KartUnlocked(short chr, short kart) {
    return gVehicleUnlocks[chr][kart / 32] & (1 << (kart & 0x1F));
}

int ConfirmCharacter(short player) {
    short chr;
    short i;
    chr = (s8)D_800AC6A4[gMenuCursor[player].car];
    if (chr == -1)
        return 0;
    for (i = 0; i < (s8)D_800B07CB; i++) {
    if (!CharUnlocked(chr) || (i != player && D_800B0DCE[i] != 0 && chr == D_800B0B28[i]))
        return 0;
    }
    D_800B0B28[player] = chr;
    return 1;
}

int ConfirmVehicle(short player) {
    short kart;
    if (gModeFlags & 0x80) {
        D_800B0C18[player] = 8;
        return 1;
    }
    kart = (s8)D_800AC6C0[gMenuCursor[player].kart];
    if (kart != -1 && KartUnlocked(D_800B0B28[player], kart)) {
        D_800B0C18[player] = kart;
        return 1;
    }
    return 0;
}
