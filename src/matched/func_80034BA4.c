#include "common.h"
/* FixupModels - fixes up loaded models: swaps two face bytes and clears a flag, scales quad
 * offsets by 12 (first one made positive) and relocates their pointers into the scratchpad. */
typedef struct { u8 pad[8]; u8 a, b, c, d; } Face;
typedef struct { short a, b, c, d; int addr; } Quad;
typedef struct {
    Face *faces;        /* 0x00 */
    Quad *quads;        /* 0x04 */
    u8 pad08[0x24 - 8];
    short nFaces;       /* 0x24 */
    short nQuads;       /* 0x26 */
    u8 pad28[4];
} Model;
extern Model *D_800B0C64;
extern short D_800B0C82;

void FixupModels(void) {
    Model *m;
    Face *f;
    Quad *q;
    int i, j;
    u8 t;
    m = D_800B0C64;
    for (i = 0; i < D_800B0C82; i++, m++) {
        q = m->quads;
        f = m->faces;
        for (j = 0; j < m->nFaces; j++, f++) {
            t = f->c;
            f->c = f->a;
            f->a = t;
            f->d = 0;
        }
        for (j = 0; j < m->nQuads; j++, q++) {
            if (q->a < 0)
                q->a = -q->a;
            q->a *= 12;
            q->b *= 12;
            q->c *= 12;
            q->d *= 12;
            q->addr += 0x1F800020;
        }
    }
}
