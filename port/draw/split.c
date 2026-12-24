/* Big triangles and quads near the camera are split into smaller ones, because the PS1 bends textures on big ones. The smaller
 * corners are kept in a table from picture to picture. This hands the table entries of a split shape back to the free list. */
#include "draw.h"
#include "split.h"
u16 *free_split(u8 *e, u8 *tab, u8 *tab2, u16 *list, int quad) {
    u32 off = e - tab, a, b; u8 *twin = tab2 + off; int i; u16 k[4];
    if ((s8)e[0x27] < 0) { e = twin; twin = tab + off; } /* the live copy is in the other table */
    a = *(u32 *)(e + 8); b = *(u32 *)(e + (quad ? 0x14 : 0x10));
    list[0] = k[0] = a & 0x7FFF; list[1] = k[1] = a >> 16; list[2] = k[2] = b & 0x7FFF; list[3] = k[3] = b >> 16; list += 4;
    e[0x27] = 0; twin[0x27] = 0;
    for (i = 0; i < 4; i++) { u8 *n = tab + k[i] * SLOT; if (n[0x27]) list = free_split(n, tab, tab2, list, quad); }
    return list;
}
void PSX(80019F6C, FreeSplitShape)(s32 i, u8 *tab, u8 *tab2, u16 **list) {
    u8 *e = tab + i * SLOT;
    if (e[0x27]) *list = free_split(e, tab, tab2, *list, e[7] & 4);
}
