#include "memcard.h"
int TestEvent(int);

/* clears old hardware events */
void ClearHwEvents(void) {
    TestEvent(gCard->hwEvent[0]);
    TestEvent(gCard->hwEvent[1]);
    TestEvent(gCard->hwEvent[2]);
    TestEvent(gCard->hwEvent[3]);
    TestEvent(gCard->swNew);
}
