#include "memcard.h"
void InitCARD(int);
void StartCARD(void);
void _bu_init(void);
void OpenCardEvents(void);
int func_800958F8(RECT *, void *);
extern short D_800DFF72;
extern struct {
    short x, y;
} D_800DFF74;

/* starts the card system and fetches the save icon from video memory */
void InitCardSystem(void) {
    RECT r;

    InitCARD(0);
    StartCARD();
    _bu_init();
    OpenCardEvents();
    gCard->state[0] = 1;
    gCard->state[1] = 1;
    gCard->showIcons = 1;
    gCard->iconX = D_800DFF74.x;
    gCard->iconY = D_800DFF74.y;
    gCard->clutX = 0x3C0;
    gCard->clutY = 0xA0;
    gCard->iconFrames = 1;
    r.x = D_800DFF74.x;
    r.y = D_800DFF74.y;
    r.w = 4;
    r.h = 16;
    func_800958F8(&r, gCard->icon);
    r.w = 16;
    r.h = 1;
    r.x = 0x300;
    r.y = (D_800DFF72 / 64) & 0xFF;
    func_800958F8(&r, gCard->clut);
}
