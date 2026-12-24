#include "memcard.h"
extern int TestEvent(int);

/* waits for one of the four software card events and says which */
int WaitSwEvent(void) {
    while (1) {
        if (TestEvent(gCard->swEvent[0]) == 1)
            return 0;
        if (TestEvent(gCard->swEvent[1]) == 1)
            return 1;
        if (TestEvent(gCard->swEvent[2]) == 1)
            return 2;
        if (TestEvent(gCard->swEvent[3]) == 1)
            return 3;
    }
}
