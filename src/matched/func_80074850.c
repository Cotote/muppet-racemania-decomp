#include "common.h"
/* VolumeInput - options menu, volume row for player `p`: cancel restores the saved volumes, confirm
 * saves them, otherwise left/right changes the selected volume (0-15) with a tick sound; then (unless
 * the menu is locked) returns the cursor to the row it came from. */
typedef struct { s8 row, col; } Cursor;
extern s8 D_800B0798[];
extern s8 D_800B0794[];
extern int D_800B0AF0;
extern u8 gMusicSetting[];
extern u8 D_800B0E30[];
extern short gMusicLevels[];
extern short gSoundLevels[];
extern s8 D_800B07CD;
extern Cursor gMenuCursor[];
extern short D_800B0D34[];
extern u8 D_800B0E18;
extern short D_800B0BD0, D_800B0E78, D_800B0E8A;
extern u8 D_800E0C00[];
extern u8 D_800E1B20[];
extern void SetVolumes(int, int);
extern void PlaySound(int, int, int, int);
extern void GetMenuSize(void);

void VolumeInput(short p) {
    short old;
    short v;
    if (D_800B0798[p] != 0 || D_800B0AF0 >= 0x708) {
        SetVolumes(gMusicLevels[(s8)gMusicSetting[0]], gSoundLevels[(s8)gMusicSetting[1]]);
        D_800B07CD = 0;
    } else if (D_800B0794[p] != 0) {
        D_800B07CD = 0;
        gMusicSetting[0] = D_800B0E30[0];
        gMusicSetting[1] = D_800B0E30[1];
    } else {
        old = (s8)D_800B0E30[gMenuCursor[p].row];
        v = old + D_800B0D34[p];
        if (v < 0)
            v = 0;
        else if (v >= 16)
            v = 15;
        D_800B0E30[gMenuCursor[p].row] = v;
        if (v != old) {
            SetVolumes(gMusicLevels[(s8)D_800B0E30[0]], gSoundLevels[(s8)D_800B0E30[1]]);
            PlaySound(0xE, 0x1800, 0x60, 0x60);
        }
    }
    if (D_800B07CD == 0) {
        D_800B0E18 = gMenuCursor[p].row;
        if (D_800B0BD0 != 0)
            gMenuCursor[p].row = D_800E0C00[D_800B0E78];
        else
            gMenuCursor[p].row = D_800E1B20[D_800B0E8A];
        GetMenuSize();
    }
}
