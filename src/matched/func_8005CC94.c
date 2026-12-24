#include "common.h"
/* InitSpriteTable - sprite table init: clears the 64 sprite pointers, copies the 48 defaults, then gives each
 * sprite a CLUT slot (GetTPage) and its texture page/CLUT word from the texture table. */
typedef struct { short tpage; u16 clut; short x, y; short mode; short pad[3]; } TexInfo;
typedef struct { short tex; short pad2; short clut; u16 tpage; u8 f8, f9; } Spr;
typedef struct { Spr *p[48]; } SprInit;
extern Spr *D_800D1B40[];
extern SprInit D_800ACF40;
extern TexInfo gTextures[];
extern short GetTPage(int, int, int, int);

void InitSpriteTable(void) {
    short i;
    for (i = 0; i < 64; i++)
        D_800D1B40[i] = 0;
    *(SprInit *)D_800D1B40 = D_800ACF40;
    for (i = 0; i < 64; i++) {
        if (D_800D1B40[i] != 0) {
            if (gTextures[D_800D1B40[i]->tex].mode == 0) {
                D_800D1B40[i]->clut = GetTPage(0, 0, gTextures[D_800D1B40[i]->tex].x, gTextures[D_800D1B40[i]->tex].y);
                D_800D1B40[i]->tpage = gTextures[D_800D1B40[i]->tex].clut + (D_800D1B40[i]->f8 >> 6) + ((D_800D1B40[i]->f9 & 0xC0) >> 4);
            } else {
                D_800D1B40[i]->clut = GetTPage(1, 0, gTextures[D_800D1B40[i]->tex].x, gTextures[D_800D1B40[i]->tex].y);
                D_800D1B40[i]->tpage = gTextures[D_800D1B40[i]->tex].clut;
            }
        }
    }
}
