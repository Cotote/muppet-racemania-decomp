#include "common.h"
/* LoadModelSet - loads model set `slot` (if not loaded yet): the header file NAME+ext (or a preloaded
 * one), then its textures, registers the texture index range in the header and, if the last texture is
 * of type 12, hands it back through out1/out2 instead of keeping it.
 * FindSelectSlot - grid position (row * 5 + column) of a character on the 5x5 select grid, or -1. */
typedef struct { short f0, f2, first, end; } Hdr;
typedef struct { int f0; u8 pad4[0x12]; s8 type; u8 pad17[0x55]; } Tex;   /* 0x6C */
typedef struct { short a, b, c, d; } Pair;
extern char D_800B0A34[];
extern Pair D_800B0F80;
extern Tex D_800BC688[];
typedef struct { int *head; } List;
extern List D_800D78BC;
extern u8 *D_800D8D08[];
extern u8 *D_800D8E90[];
extern u8 *gModelGroups[];
extern s8 gCharacterGrid[5][5];
extern void strcpy_(char *, char *);
extern void strcat(char *, char *);
extern int LoadFile(char *, u8 *);
extern void RelocateSoundBank(Hdr *, int);
extern int LoadModelFile(char *, int, u8 **);
extern int RegisterTextures(int, u8 **);
extern void LinkFaceEdges(short);

void LoadModelSet(char *name, int *idx, u8 **mem, short slot, int *out1, Pair *out2) {
    char buf[256];
    u8 *p;
    Hdr *h;
    int *q;

    if (gModelGroups[slot] == 0) {
        if (D_800D8E90[slot] == 0) {
            strcpy_(buf, name);
            strcat(buf, D_800B0A34);
            p = *mem;
            *mem += (LoadFile(buf, *mem) + 3) / 4 * 4;
        } else {
            p = D_800D8E90[slot];
        }
        gModelGroups[slot] = p;
        h = (Hdr *)p;
        h->f0 = 1;
        h->first = *idx;
        RelocateSoundBank(h, 1);
        if (D_800D8D08[slot] == 0) {
            strcpy_(buf, name);
            *idx += LoadModelFile(buf, *idx, mem);
        } else {
            p = D_800D8D08[slot];
            *idx += RegisterTextures(*idx, &p);
        }
        if (D_800BC688[*idx - 1].type == 12) {
            *idx = *idx - 1;
            *out1 = D_800BC688[*idx].f0;
            *out2 = D_800B0F80;
        }
        h->end = *idx;
        for (q = D_800D78BC.head; q != 0; q = (int *)q[-1])
            ;
        LinkFaceEdges(h->first);
    }
}

short FindSelectSlot(short chr) {
    short i, j;
    for (i = 0; i < 5; i++)
        for (j = 0; j < 5; j++)
            if (gCharacterGrid[i][j] == chr)
                return i * 5 + j;
    return -1;
}
