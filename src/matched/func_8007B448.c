#include "common.h"
/* InitPickups - builds the item/pickup spot table gPickups (192 x 32 bytes) from level sections
 * 21 (bonus spots), 14 (11-16 item boxes: 10 normal, 1 special; registers the rest via MoveObjectTo
 * and caches their track section), and 20 (up to 128 spots with a random 0-3 tag); clears 4 slot flags. */
typedef struct { int x, y, z; } P3;
typedef struct { u16 n; short pad; P3 e[1]; } P3Tbl;
typedef struct {
    int x, y, z, w;     /* 0x00 */
    int f10;            /* 0x10 */
    short active;       /* 0x14 */
    u8 pad16[8];
    u8 f1E;             /* 0x1E */
    s8 f1F;             /* 0x1F */
} Item;
typedef struct { u8 f; u8 pad[0x47]; } Slot48;
extern Item gPickups[];
extern int D_800DD698[];
extern Slot48 D_800DDC7E[];
extern P3Tbl *gLevelSections[];
s8 D_800B0B60;
s8 D_800B0EBC;
s8 D_800B0A58;
s8 D_800B0A52;
s8 D_800B0B98;
extern void MoveObjectTo(int, int, int, int);
extern int GetTrackProgress(int, int);
extern int rand(void);

void InitPickups(void) {
    int i;
    int j;
    P3Tbl *tbl;
    P3 *p;
    int k;
    for (i = 0; i < 192; i++) {
        gPickups[i].active = 0;
        gPickups[i].f1E = 0;
        gPickups[i].f10 = 0;
    }
    D_800B0B60 = 0;
    D_800B0EBC = 0;
    D_800B0A58 = 0;
    D_800B0A52 = 0;
    tbl = gLevelSections[21];
    if (tbl != 0 && tbl->n != 0 && tbl->n <= 48) {
        D_800B0B60 = tbl->n;
        for (i = 0; i < tbl->n; i++) {
            gPickups[i].active = 1;
            gPickups[i].x = tbl->e[i].x;
            gPickups[i].y = tbl->e[i].y << 5;
            gPickups[i].z = tbl->e[i].z;
            gPickups[i].w = gPickups[i].y;
        }
    }
    tbl = gLevelSections[14];
    if (tbl != 0 && tbl->n >= 11 && tbl->n <= 16) {
        p = tbl->e;
        j = 0;
        D_800B0EBC = 10;
        D_800B0B98 = 1;
        D_800B0A58 = tbl->n - 11;
        for (i = 0; i < tbl->n; i++, p++) {
            if (i < D_800B0EBC || i >= D_800B0EBC + D_800B0B98)
                MoveObjectTo(j++ + 0x20, p->x, p->y, p->z);
            gPickups[i + 48].active = 1;
            gPickups[i + 48].x = tbl->e[i].x;
            gPickups[i + 48].y = tbl->e[i].y << 5;
            gPickups[i + 48].z = tbl->e[i].z;
            gPickups[i + 48].w = gPickups[i + 48].y;
            if (i < D_800B0EBC)
                D_800DD698[i] = GetTrackProgress(tbl->e[i].x, tbl->e[i].z);
        }
    }
    tbl = gLevelSections[20];
    if (tbl != 0 && tbl->n != 0 && tbl->n <= 128) {
        D_800B0A52 = tbl->n;
        for (i = 0; i < tbl->n; i++) {
            gPickups[i + 64].active = 1;
            gPickups[i + 64].x = tbl->e[i].x;
            gPickups[i + 64].y = tbl->e[i].y << 5;
            gPickups[i + 64].z = tbl->e[i].z;
            gPickups[i + 64].f1F = rand() / 8192;
            gPickups[i + 64].w = gPickups[i + 64].y;
        }
    }
    for (k = 3 * sizeof(Slot48); k >= 0; k -= sizeof(Slot48))
        ((Slot48 *)((char *)D_800DDC7E + k))->f = 0;
}
