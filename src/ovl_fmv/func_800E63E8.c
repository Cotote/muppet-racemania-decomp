#include "fmv.h"
extern u32 gTrackStart;
#define TOBCD(n) (((n) / 10) * 16 + (n) % 10)

/* sector number to minute/second/sector, counting from the start of the track */
void iso_int_to_pos(u32 sector, CdlLOC *p) {
    sector += gTrackStart;
    p->track = 1;
    p->minute = TOBCD(sector / (75 * 60));
    p->second = TOBCD(sector % (75 * 60) / 75);
    p->sector = TOBCD(sector % 75);
}
