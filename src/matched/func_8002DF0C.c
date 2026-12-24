#include "names.h"
typedef struct { int x, y, z; } Vec3;
typedef struct { char pad[0x14]; Vec3 *pos; } Inner;
typedef struct { char pad[0x10]; Inner *inner; } Item;
typedef struct { int count; Item *items[1]; } ItemList;
ItemList *gObjects;  /* defined in this module ($gp) */
void GetObjectPos(short idx, Vec3 *out) {
    ItemList *l = gObjects;
    Item *it = l->items[idx];
    if (it != 0 && idx <= l->count && idx >= 0) {
        Vec3 *p = it->inner->pos;
        out->x = p->x;
        out->y = p->y;
        out->z = p->z;
    }
}
