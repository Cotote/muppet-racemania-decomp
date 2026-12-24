#include "common.h"
/* DrawItemIcons - draws the item icons of slot `i` of player `p` at (x, y), size w: when the count
 * p->f4D4[i] is 0x40 or below 4 just the main icon p->items[i].a (layer 0x60), otherwise the secondary
 * icon p->items[i].b and then the main one (layer 0). Kinds 0..3 each have their own sprite; 2 colour-
 * cycles through D_800A8848, 3 wobbles (and always uses layer 0x60). */
typedef struct { s8 a, b; } Item;
typedef struct {
    u8 pad[0x4D0];
    Item items[2];          /* 0x4D0 */
    s8 f4D4[2];             /* 0x4D4 */
} Player;
extern short gSinTable[];
extern short D_800A8848[][3];
extern int gFrameCount;
extern void DrawSpriteRotated(short, short, int, int, int, int, int, int, int, int, int, int, int, int, int, int);

#define ICON(kind, last3)                                                                          \
    switch (kind) {                                                                                \
    case 0:                                                                                        \
        DrawSpriteRotated(x, y, w * 42 / 80, w * 42 / 80, 0, (gFrameCount & 0x3F) << 6, 0x40, 0x56,      \
                      0x29, 0x29, 0x80, 0x80, 0x80, 0x15, 5, last3);                               \
        break;                                                                                     \
    case 1:                                                                                        \
        DrawSpriteRotated(x, y, w * 20 / 96, w * 56 / 96, 0, (gFrameCount & 0x3F) << 6, 0xC0, 0xC0,     \
                      0x13, 0x37, 0x80, 0x80, 0x80, 0x15, 0xF, last3);                             \
        break;                                                                                     \
    case 2:                                                                                        \
        a = (gFrameCount & 0x3F) << 6;                                                              \
        c = D_800A8848[(short)((a + 0x92) & 0xFFF) / 293];                                         \
        DrawSpriteRotated(x, y, w / 2, w / 2, 0, (gSinTable[a] / 128) & 0xFFF, c[0], c[1], c[2], 0x1F, \
                      0x80, 0x80, 0x80, 0x14, 7, last3);                                           \
        break;                                                                                     \
    case 3:                                                                                        \
        DrawSpriteRotated(x, y, w * 40 / 128, w * 62 / 128, 0, (gSinTable[(gFrameCount & 0xF) << 8] / 128) & 0xFFF, \
                      0x40, 0x82, 0x27, 0x3D, 0x80, 0x80, 0x80, 0x14, 9, 0x60);                    \
        break;                                                                                     \
    }

void DrawItemIcons(short x, short y, Player *p, short i, short w) {
    s8 k;
    u16 a;
    short *c;

    k = p->f4D4[i];
    if (k == -1)
        return;
    if (k == 0x40 || k / 4 == 0) {
        if (p->items[i].a != -1) {
            ICON(p->items[i].a, 0x60);
        }
    } else {
        if (p->items[i].b != -1) {
            ICON(p->items[i].b, 0);
        }
        if (p->items[i].a != -1) {
            ICON(p->items[i].a, 0);
        }
    }
}
