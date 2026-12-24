#include "names.h"
typedef struct { short x, y, w, h; } RECT;
void InitGeom(void);
void SetGeomOffset(int, int);
void SetGeomScreen(int);
void ClearImage(RECT *, int, int, int);
void DrawSync(int);
void InitFrameBuffers(void);
void HeapInit(void);
void VSyncCallback(void (*)(void));
void CdReadyCallback(void (*)(void));
void SetDispMask(int);
void VSyncHandler(void);
void XaReadyCallback(void);

void InitGraphics(void) {
    RECT r;

    InitGeom();
    SetGeomOffset(256, 120);
    SetGeomScreen(160);
    r.x = 0;
    r.y = 0;
    r.w = 0x3FF;
    r.h = 0x1FF;
    ClearImage(&r, 0, 0, 0);
    r.x = 0;
    r.y = 0x1FF;
    r.w = 0x3FF;
    r.h = 1;
    ClearImage(&r, 0, 0, 0);
    r.x = 0x3FF;
    r.y = 0;
    r.w = 1;
    r.h = 0x1FF;
    ClearImage(&r, 0, 0, 0);
    r.x = 0x3FF;
    r.y = 0x1FF;
    r.w = 1;
    r.h = 1;
    ClearImage(&r, 0, 0, 0);
    DrawSync(0);
    InitFrameBuffers();
    HeapInit();
    VSyncCallback(VSyncHandler);
    CdReadyCallback(XaReadyCallback);
    SetDispMask(1);
}
