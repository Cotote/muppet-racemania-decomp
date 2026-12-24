#include "common.h"
/* UploadSpriteFrame - uploads frame `n` of an animated sprite texture into VRAM at the sprite's texture-page
 * position (LoadImage): 4-bit frames from D_800BBB20, 8-bit frames (after a palette) from D_800CB680. */
typedef struct { short x, y, w, h; } RECT;
typedef struct { short tex; short pad2; u16 tpage; u16 f6; u8 uv[2]; } Spr;
typedef struct { short w, h; } Anim4;
typedef struct { u16 w, h; short f4; short ncol; } Anim8;
extern Anim4 *D_800BBB20[];
extern Anim8 *D_800CB680[];
extern Spr *D_800D1B40[];
extern int LoadImage(RECT *, void *);

void UploadSpriteFrame(short idx, short frame, short n) {
    RECT r;
    u8 *p;
    if (D_800BBB20[idx] != 0) {
        r.x = (D_800D1B40[idx]->uv[frame * 2] >> 2) + ((D_800D1B40[idx]->tpage & 0xF) << 6);
        r.y = D_800D1B40[idx]->uv[frame * 2 + 1] + ((D_800D1B40[idx]->tpage & 0x10) << 4);
        r.w = D_800BBB20[idx]->w / 4;
        r.h = D_800BBB20[idx]->h;
        p = (u8 *)D_800BBB20[idx];
        LoadImage(&r, p + (n * ((Anim4 *)p)->w * ((Anim4 *)p)->h / 2 + 4));
    } else if (D_800CB680[idx] != 0) {
        r.x = (D_800D1B40[idx]->uv[frame * 2] >> 1) + ((D_800D1B40[idx]->tpage & 0xF) << 6);
        r.y = D_800D1B40[idx]->uv[frame * 2 + 1] + ((D_800D1B40[idx]->tpage & 0x10) << 4);
        r.w = (short)D_800CB680[idx]->w / 2;
        r.h = D_800CB680[idx]->h;
        p = (u8 *)D_800CB680[idx];
        LoadImage(&r, p + (((Anim8 *)p)->ncol * 3 + n * (short)((Anim8 *)p)->w * (short)((Anim8 *)p)->h + 8));
    }
}
