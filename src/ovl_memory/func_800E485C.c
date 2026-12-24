#include "memcard.h"
int OpenEvent(unsigned, int, int, void *);
int EnableEvent(int);
int EnterCriticalSection(void);
int ExitCriticalSection(void);
#define SwCARD 0xF4000001
#define HwCARD 0xF0000011

/* opens and switches on the nine memory card events */
void OpenCardEvents(void) {
    EnterCriticalSection();
    gCard->swEvent[0] = OpenEvent(SwCARD, 4, 0x2000, 0);
    gCard->swEvent[1] = OpenEvent(SwCARD, 0x8000, 0x2000, 0);
    gCard->swEvent[2] = OpenEvent(SwCARD, 0x100, 0x2000, 0);
    gCard->swEvent[3] = OpenEvent(SwCARD, 0x2000, 0x2000, 0);
    gCard->hwEvent[0] = OpenEvent(HwCARD, 4, 0x2000, 0);
    gCard->hwEvent[1] = OpenEvent(HwCARD, 0x8000, 0x2000, 0);
    gCard->hwEvent[2] = OpenEvent(HwCARD, 0x100, 0x2000, 0);
    gCard->hwEvent[3] = OpenEvent(HwCARD, 0x2000, 0x2000, 0);
    gCard->swNew = OpenEvent(SwCARD, 0x200, 0x2000, 0);
    ExitCriticalSection();
    gCard->tries[0] = 0;
    gCard->tries[1] = 0;
    EnableEvent(gCard->swEvent[0]);
    EnableEvent(gCard->swEvent[1]);
    EnableEvent(gCard->swEvent[2]);
    EnableEvent(gCard->swEvent[3]);
    EnableEvent(gCard->hwEvent[0]);
    EnableEvent(gCard->hwEvent[1]);
    EnableEvent(gCard->hwEvent[2]);
    EnableEvent(gCard->hwEvent[3]);
    EnableEvent(gCard->swNew);
}
