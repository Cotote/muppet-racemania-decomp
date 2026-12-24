#include "memcard.h"
int DrawSync(int);
void LoadImage(RECT *, void *);

/* puts the icon of one file on the card into video memory */
void LoadFileIcon(int port, int i) {
    RECT r;
    int n, j;

    if (gCard->showIcons != 0) {
        r.x = gCard->iconX + port * 12 + (i >> 2) * 32;
        r.y = gCard->iconY + (i % 4) * 16 + 0xA0;
        r.w = 4;
        r.h = 16;
        n = gCard->header[port][i].type - 16;
        if (n > 3)
            n = 3;
        for (j = 0; j < n; j++) {
            DrawSync(0);
            LoadImage(&r, gCard->header[port][i].icon[j]);
            r.x += 4;
        }
        r.x = gCard->clutX;
        r.y = gCard->clutY + i + port * 15;
        r.w = 16;
        r.h = 1;
        DrawSync(0);
        LoadImage(&r, gCard->header[port][i].clut);
    }
}
