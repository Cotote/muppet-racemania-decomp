#include "names.h"
extern void DrawSync(int);
extern void VSync(int);
extern void StopCallback(void);
extern void StopPads(void);
extern void ResetGraph(int);
void ShutdownSystem(void) {
    DrawSync(0);
    DrawSync(0);
    VSync(0);
    VSync(0);
    StopCallback();
    StopPads();
    ResetGraph(3);
}
