#include "fmv.h"
void EnterCriticalSection(void);
int CloseEvent(int);
void ExitCriticalSection(void);
extern int gCdEvent;

/* iso_close: stops listening for the disc drive */
void iso_exit(void) {
    EnterCriticalSection();
    CloseEvent(gCdEvent);
    ExitCriticalSection();
}
