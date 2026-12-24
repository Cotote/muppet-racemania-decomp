#include "fmv.h"
extern u8 gCdStatus[];

/* the disc drive's last reply */
u8 *iso_status(void) {
    return gCdStatus;
}
