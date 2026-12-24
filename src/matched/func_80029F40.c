#include "common.h"
/* RenderView - main 3D frame render: sets up the viewport and camera, draws the track sections and
 * racers (split-screen aware via gSplitScreen/gViewIndex), then the far/sky pass at 1/4 scale, then finds the
 * scenery node nearest the camera (squared distance, positions /2 vs camera /8) and flushes its pending
 * texture-upload list through func_80019F6C.
 * Notes: resetting cx at the end of the search loop body makes GCC keep the last /8 quotient in its own
 * register (matches the target's copy); the slot temp t is block-local for the same reason. */
typedef struct { int vx, vy, vz; } VEC3;
typedef struct { int a, b, c, d; } Q4;
typedef struct {
    Q4 q;                   /* 0x00 */
    int x, y, z;            /* 0x10 */
    int fog;                /* 0x1C */
    MATRIX m;               /* 0x20 */
    MATRIX m2;              /* 0x40 */
} Cam;
typedef struct {
    char pad[0x4B4];
    u8 f4B4;
    char pad4B5[0x4F8 - 0x4B5];
    s8 f4F8;
    char pad4F9[0x504 - 0x4F9];
} Racer;
typedef struct { char pad[0x18]; u16 *list[3]; } Inst;
typedef struct { int x, y, z; char padC[4]; Inst *inst; } Obj;
typedef struct { char pad[0xA]; u16 f; } LevInfo;

int D_800B0B18;
int D_800B0B64;
int D_800B0BB0;
int D_800B0CB8;
int D_800B0CD0;
int gDrawDistance;
int D_800B0DE8;
int D_800B0F00;
int D_800B0FB4;
extern LevInfo gCourseInfo[];
extern s8 D_800B07CB;
extern int D_800B0A70;
extern void *D_800B0A9C;
extern s8 gViewIndex;
extern int D_800B0C2C;
extern short gNumExtraRacers;
extern s8 gSplitScreen;
extern void *D_800B0CA8;
extern short *D_800B0D20;
extern int D_800B0D3C;
extern short gMode;
extern int D_800B0D54;
extern u32 gPrimEnd;
extern u16 gDrawFlags;
extern int gDrawBuf;
extern int D_800B0DA0;
extern int D_800B0DF0;
extern int D_800B0DF4;
extern short gNumRacers;
extern u16 *D_800B0E2C;
extern int D_800B0E90;
extern int gPrimPtr;
extern int D_800B0F08;
extern int gCourse;
extern int D_800BA758;
extern int D_800BBC70;
extern int D_800C1E68;
extern int D_800C2268;
extern int D_800C3008;
extern Racer gRacers[];
extern int D_800C5020;
extern int D_800CB788;
extern int D_800D1DD0;
extern int D_800D6890;
extern Obj *D_800D8010[];
extern Obj *D_800D8014[];
extern int D_800DD850;
int func_80010000(int, void *, void *);
int func_8001031C(int, void *, void *);
void func_80010504(void *, VEC3 *);
void func_80010E90(int, int, int);
int func_80011774(int, void *, void *);
void func_800122AC(int, int, int, int);
void func_80012304(void);
void func_80012364(void);
void func_80019F6C(int, int, int, u16 **);
void func_8001F54C(void *, void *);
void HeapCompact(int);
void DrawMenuCrowd(void);
void DrawRacerBody(Racer *, int);
void DrawRacerModel(Racer *, int);
void DrawObjectsLit(void *, int, int, int);
void DrawObjects(void *, int, int, int);
void UpdateVisibleItems(int, int *, void *, void *);
void DrawRacerReflection(Racer *);
void RestoreFreeSlots(void);
void DrawGroundDecals(void);
void SetDrawDistance(int);
void ResetSprites3D(void);
void FlushSprites3D(void);
void DrawMarkers(void);
void DrawStreaks(void);
void DrawFlashes(void);
void ResetCameraMatrix(void);
void DrawMeshObjects(void);
void DrawMenuRacers(void);
void DrawRacerEffects(void);
void UpdateVisibilityMap(void);
void AddWorldSprites(void);
void SetRotMatrix(void *, int);
void SetGeomOffset(int, int);
void DrawSync(int);

#define VIEWPORT()                                  \
    if (gSplitScreen != 0) {                          \
        if (gViewIndex == 0) {                      \
            SetGeomOffset(0x100, 0xB4);             \
            func_800122AC(0, 0x200, 0x78, 0xF0);    \
        } else {                                    \
            SetGeomOffset(0x100, 0x3C);             \
            func_800122AC(0, 0x200, 0, 0x78);       \
        }                                           \
    } else {                                        \
        SetGeomOffset(0x100, 0x78);                 \
        func_800122AC(0, 0x200, 0, 0xF0);           \
    }

/* Marks a pool block as free (its header sits just before the data). */
#define SET_FREE(p) do { (p)[-4] = 0; } while (0)

void RenderView(void) {
    Q4 saved;
    VEC3 v;
    char unused[0x50];
    Cam *cam;
    Racer *p;
    int i;
    int s4, s6;
    int ok;
    int r;
    int s1;
    Obj *o;
    int best, d, dx, dy, dz, bi;
    int j, cx;
    Obj **q;
    u16 *e;
    u16 **slot;
    int n;
    short c;
    Cam *c2;
    int *l1, *l2;

    D_800B0CA8 = &D_800CB788;
    D_800B0A9C = &D_800BA758;
    ok = 0;
    SetDrawDistance(gSplitScreen);
    VIEWPORT();
    cam = (Cam *)0x1F800374;
    RestoreFreeSlots();
    *(int *)0x1F800390 = -0x127;
    gDrawDistance = D_800B0DE8;
    D_800B0A70 = (int)((char *)gDrawBuf + (gViewIndex * 0x15E0 + 0x2C4));
    SetRotMatrix(&D_800C3008, D_800B0DE8);
    if (gCourseInfo[gCourse].f & 1)
        ResetCameraMatrix();
    DrawMeshObjects();
    gDrawDistance = 0x1388;
    ResetSprites3D();
    DrawGroundDecals();
    DrawFlashes();
    DrawStreaks();
    AddWorldSprites();
    DrawRacerEffects();
    DrawMarkers();
    FlushSprites3D();
    gDrawDistance = D_800B0DE8;
    if (gCourse == 0x1E && gMode == 0xD) {
        DrawMenuCrowd();
    } else if (gMode == 0x11 || D_800B07CB != 0) {
        DrawMenuRacers();
    } else if (gDrawFlags & 1) {
        p = gRacers;
        for (i = 0; i < gNumRacers + gNumExtraRacers; i++, p++) {
            if (p->f4B4 < 0x10 || gCourse == 0x1E) {
                DrawRacerBody(p, 1);
                DrawRacerModel(p, 1);
            }
            if (p->f4F8 != -1)
                DrawRacerReflection(p);
        }
    }
    v.vz = 0;
    v.vy = 0;
    v.vx = 0;
    func_80010504(&cam->m, &v);
    if ((u32)(gPrimPtr + 0xD00) < gPrimEnd)
        func_80010E90(cam->q.a, cam->q.b, cam->q.c);
    l1 = &D_800D1DD0;
    l2 = &D_800D6890;
    s1 = D_800B0F00;
    if (gSplitScreen != 0)
        SetGeomOffset(0x100, 0x78);
    if (D_800B0CB8 != 1) {
        UpdateVisibilityMap();
        func_8001F54C(&D_800B0F08, &cam->m2);
        if (gSplitScreen == 1) {
            cam->m2.m[1][0] = cam->m2.m[1][0] * 3 / 2;
            cam->m2.m[1][1] = cam->m2.m[1][1] * 3 / 2;
            cam->m2.m[1][2] = cam->m2.m[1][2] * 3 / 2;
        }
        s4 = func_80010000(s1, &cam->m2, &cam->x);
        s6 = s4 >> 16;
        s4 &= 0xFFFF;
    }
    if (gSplitScreen != 0) {
        if (gViewIndex == 0) {
            SetGeomOffset(0x100, 0xB4);
            func_800122AC(0, 0x200, 0x78, 0xF0);
        } else {
            SetGeomOffset(0x100, 0x3C);
            func_800122AC(0, 0x200, 0, 0x78);
        }
    }
    if (gViewIndex == 0) {
        UpdateVisibleItems(s4, &D_800B0DA0, &D_800D1DD0, &D_800BBC70);
        UpdateVisibleItems(s6, &D_800B0DF4, &D_800D6890, &D_800C2268);
    } else {
        UpdateVisibleItems(s4, &D_800B0DF0, &D_800D1DD0, &D_800C1E68);
        UpdateVisibleItems(s6, &D_800B0E90, &D_800D6890, &D_800C5020);
    }
    v.vx = 0;
    v.vy = 0;
    v.vz = 0;
    func_80010504(&cam->m, &v);
    gDrawDistance = D_800B0CD0;
    VIEWPORT();
    func_80012304();
    gDrawDistance = D_800B0DE8;
    if (!(D_800B0B18 & 2))
        DrawObjectsLit(l1, s4, D_800B0A70, 0);
    gDrawDistance = D_800B0CD0;
    if (!(D_800B0B18 & 2))
        DrawObjectsLit(l2, s6, D_800B0A70, 0);
    if (D_800B0CB8 == 1) {
        if (!(D_800B0B18 & 2))
            DrawObjectsLit(l1, s4, D_800B0A70, 1);
        gDrawDistance = D_800B0CD0;
        if (!(D_800B0B18 & 2))
            DrawObjectsLit(l2, s6, D_800B0A70, 1);
    }
    saved = cam->q;
    if (!(D_800B0B18 & 1)) {
        cam->q.a /= 4;
        cam->q.b /= 4;
        cam->q.c /= 4;
        cam->x /= 4;
        cam->y /= 4;
        cam->z /= 4;
        l1 = &D_800D1DD0;
        s1 = D_800B0FB4;
        D_800B0CD0 -= 0x11C;
        if (gSplitScreen != 0)
            SetGeomOffset(0x100, 0x78);
        if (D_800B0CB8 == 1) {
            func_8001F54C(&D_800B0F08, &cam->m2);
            r = func_80011774(s1, &cam->m2, &cam->x);
        } else {
            func_8001F54C(&D_800B0F08, &cam->m2);
            if (gSplitScreen == 1) {
                cam->m2.m[1][0] = cam->m2.m[1][0] * 3 / 2;
                cam->m2.m[1][1] = cam->m2.m[1][1] * 3 / 2;
                cam->m2.m[1][2] = cam->m2.m[1][2] * 3 / 2;
            }
            r = func_8001031C(s1, &cam->m2, &cam->x);
        }
        s4 = r & 0xFFFF;
        func_80012364();
        ok = *D_800B0D20 == 0;
        if (gViewIndex == 0)
            UpdateVisibleItems(s4, &D_800B0B64, &D_800D1DD0, D_800D8010);
        else
            UpdateVisibleItems(s4, &D_800B0C2C, &D_800D1DD0, &D_800DD850);
        VIEWPORT();
        func_80012304();
        v.vx = 0;
        v.vy = 0;
        v.vz = 0;
        gDrawDistance = D_800B0BB0;
        func_80010504(&cam->m, &v);
        if (gCourse != 0x13 || gSplitScreen == 0) {
            DrawObjects(l1, s4, D_800B0A70, 0);
            if (D_800B0CB8 == 1)
                DrawObjects(l1, s4, D_800B0A70, 1);
        }
        D_800B0CD0 += 0x11C;
    }
    func_80012364();
    DrawSync(0);
    cam->q = saved;
    cam->x = cam->q.a / 32;
    cam->y = cam->q.b / 32;
    cam->z = cam->q.c / 32;
    if (D_800B0B64 > 0 && ok) {
        c2 = (Cam *)0x1F800374;
        bi = 0;
        o = D_800D8010[0];
        cx = *(int *)0x1F800384;
        dx = o->x / 2 - cx / 8;
        dx *= dx;
        cx = *(int *)0x1F800388;
        dy = o->y / 2 - cx / 8;
        dx += dy * dy;
        cx = *(int *)0x1F80038C;
        dz = o->z / 2 - cx / 8;
        best = dx + dz * dz;
        for (j = 1; j < D_800B0B64; j++) {
            o = D_800D8014[j - 1];
            cx = c2->x;
            dx = o->x / 2 - cx / 8;
            dx *= dx;
            cx = c2->y;
            d = o->y / 2 - cx / 8;
            dx += d * d;
            cx = c2->z;
            d = o->z / 2 - cx / 8;
            d = dx + d * d;
            cx = 0;
            if (best < d && o->inst->list[gViewIndex] != 0) {
                best = d;
                bi = j;
            }
        }
        if (((u16 **)(gViewIndex * 4 + (int)D_800D8010[bi]->inst))[6] != 0) {
            u16 **t = (u16 **)(gViewIndex * 4 + (int)D_800D8010[bi]->inst) + 6;
            e = *t;
            SET_FREE(e);
            for (n = ((short)e[-3] - 4) >> 1, slot = t; n > 0; n--, e += 2) {
                if (*(int *)e & 0x7FFF7FFF) {
                    c = e[0] & 0x7FFF;
                    if (c != 0) {
                        func_80019F6C(c, D_800B0D3C, D_800B0D54, &D_800B0E2C);
                        *D_800B0E2C++ = c;
                    }
                    c = e[1] & 0x7FFF;
                    if (c != 0) {
                        func_80019F6C(c, D_800B0D3C, D_800B0D54, &D_800B0E2C);
                        *D_800B0E2C++ = c;
                    }
                }
            }
            *slot = 0;
        }
    }
    HeapCompact(0);
}
