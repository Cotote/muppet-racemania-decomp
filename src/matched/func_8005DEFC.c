#include "names.h"
void EnterCriticalSection(void);
void ExitCriticalSection(void);
int gVSyncCount;
extern volatile int gFlipReady;

void WaitAndFlip(int n) {
    goto wait;
    do {
        ExitCriticalSection();
wait:
        EnterCriticalSection();
    } while (gVSyncCount < n);
    gVSyncCount = 0;
    ExitCriticalSection();
    gFlipReady = 1;
    while (gFlipReady == 1) {
    }
}
