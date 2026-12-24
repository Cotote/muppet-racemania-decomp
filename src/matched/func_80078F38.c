#include "names.h"
typedef struct { char pad0[0x6E]; signed char retry; char pad6F; } View;
void AddDrawEnvHud(void);
void DrawFrontEnd(void);
void DrawFogBands(void);
void SetupViewCamera(View *);
void SetViewRect(int);
void UpdateRacerVisibility(View *);
void RenderView(void);
void AddDrawEnvTop(void);
void AddDrawEnvBottom(void);
void RestartDrawBuffer(void);
extern signed char gViewIndex;
extern signed char gSplitScreen;
extern unsigned short gDrawFlags;
extern short gNumCameras;
extern signed char D_800B0E54;
extern View *gCamera;
extern int D_800B0EB0;
extern int D_800B0EB4;
extern View gCameras[];

void DrawFrame(void) {
    View *views;

again:
    AddDrawEnvHud();
    DrawFrontEnd();
    if (gSplitScreen == 0) {
        gViewIndex = 0;
        DrawFogBands();
        D_800B0E54 = 0;
        gCamera = &gCameras[0];
        SetupViewCamera(&gCameras[0]);
        SetViewRect(D_800B0EB0);
        if (gDrawFlags & 1) {
            UpdateRacerVisibility(gCamera);
        }
        RenderView();
    } else {
        views = gCameras;
        gViewIndex = 0;
        DrawFogBands();
        gViewIndex = 1;
        DrawFogBands();
        gViewIndex = 0;
        D_800B0E54 = 1;
        gCamera = &views[1];
        SetupViewCamera(&views[1]);
        gViewIndex = 0;
        AddDrawEnvTop();
        SetViewRect(D_800B0EB0);
        if (gDrawFlags & 1) {
            UpdateRacerVisibility(gCamera);
        }
        RenderView();
        D_800B0E54 = 0;
        gCamera = &views[0];
        SetupViewCamera(&views[0]);
        gViewIndex = 1;
        AddDrawEnvBottom();
        SetViewRect(D_800B0EB4);
        if (gDrawFlags & 1) {
            UpdateRacerVisibility(gCamera);
        }
        RenderView();
        AddDrawEnvHud();
    }
    if (gCameras[0].retry != 0 || (gNumCameras >= 2 && gCameras[1].retry != 0)) {
        gCameras[0].retry = 0;
        gCameras[1].retry = 0;
        RestartDrawBuffer();
        goto again;
    }
}
