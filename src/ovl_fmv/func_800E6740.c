#include "fmv.h"
extern int gPathTableSize;
extern u8 *gPathTable;

/* next entry in the list of folders, 0 at the end */
u8 *iso_next_folder(u8 *p) {
    p += (*p + 9) & 0xFE;
    p = (u32)(p - gPathTable) < gPathTableSize ? p : 0;
    return p;
}
