#include "memcard.h"
extern int TestEvent(int);

/* waits for one of the four hardware card events and says which */
int WaitHwEvent(void) {
    while (1) {
        if (TestEvent(gCard->hwEvent[0]) == 1)
            return 0;
        if (TestEvent(gCard->hwEvent[1]) == 1)
            return 1;
        if (TestEvent(gCard->hwEvent[2]) == 1)
            return 2;
        if (TestEvent(gCard->hwEvent[3]) == 1)
            return 3;
    }
}
