#include "common.h"
/* DrawLine3D - draws a 3D line: culls the start point against the camera box, transforms it with
 * the camera matrix, projects both ends (RotTransPers4) into a LINE_G2 (gouraud colours, semi-trans
 * unless tex == 0x60), adds it to the depth-sorted OT, then a DR_MODE (SetDrawMode) for page
 * gTextures[15] + tex. The page is read from the texture table as an array element: that is what
 * keeps its load after the OT store, like the original.
 * DrawLine - flat LINE_F2 added to the frame's main OT. */
#include "libgpu.h"
typedef struct { int vx, vy, vz, pad; } VECTOR;
typedef struct { short vx, vy, vz, pad; } SVECTOR;
typedef struct { u32 tag; u8 r0, g0, b0, code; short x0, y0; u8 r1, g1, b1, p1; short x1, y1; } LINE_G2;
typedef struct { u32 tag; u8 r0, g0, b0, code; short x0, y0; short x1, y1; } LINE_F2;
typedef struct { char pad[0x2C0]; u32 ot; } DrawEnv;
typedef struct { int cx, cy, cz, pad; MATRIX m; } Cam;
extern int *D_800B0A70;
extern short *D_800B0CA8;
extern char *gPrimEnd;
extern DrawEnv *gDrawBuf;
extern char *gPrimPtr;
extern char D_800AFED8[];
typedef struct { short tpage; short clut; char pad[12]; } TexInfo;
extern TexInfo gTextures[];
void TransMatrix(MATRIX *, VECTOR *);
void SetRotMatrix();
void SetTransMatrix(MATRIX *);
int RotTransPers4(SVECTOR *, SVECTOR *, SVECTOR *, SVECTOR *, short *, short *, short *, short *, int *, int *);
void SetLineG2(void *);
void SetDrawMode(void *, int, int, int, void *);

#define CAM ((Cam *)0x1F800384)
#define L ((LINE_G2 *)gPrimPtr)
#define setLineF2(p) setlen(p, 3), setcode(p, 0x40)

void DrawLine3D(int x, int y, int z, u8 r0, u8 g0, u8 b0, int x2, int y2, int z2, u8 r1, u8 g1, u8 b1, short tex) {
    VECTOR v;
    SVECTOR a, b;
    int p, flag;
    int dx, dy, dz, n;

    if (gPrimPtr + 0x68 < gPrimEnd) {
        dx = x - CAM->cx;
        if ((u32)(dx + 0x2000) <= 0x4000) {
            dz = z - CAM->cz;
            if ((u32)(dz + 0x2000) <= 0x4000) {
                dy = y - CAM->cy;
                if ((u32)(dy + 0x2000) <= 0x4000) {
                    v.vx = (dx * CAM->m.m[0][0] + dy * CAM->m.m[0][1] + dz * CAM->m.m[0][2]) / 4096;
                    v.vy = (dx * CAM->m.m[1][0] + dy * CAM->m.m[1][1] + dz * CAM->m.m[1][2]) / 4096;
                    v.vz = (dx * CAM->m.m[2][0] + dy * CAM->m.m[2][1] + dz * CAM->m.m[2][2]) / 4096;
                    SetRotMatrix(&CAM->m);
                    TransMatrix(&CAM->m, &v);
                    SetTransMatrix(&CAM->m);
                    a.vx = 0;
                    a.vy = 0;
                    a.vz = 0;
                    b.vx = x2 - x;
                    b.vy = y2 - y;
                    b.vz = z2 - z;
                    n = RotTransPers4(&a, &b, &a, &b, &L->x0, &L->x1, &L->x0, &L->x1, &p, &flag);
                    if ((u32)(n - 1) < 11999) {
                        SetLineG2(gPrimPtr);
                        if (tex == 0x60) setSemiTrans(L, 0);
                        else setSemiTrans(L, 1);
                        L->r0 = r0; L->g0 = g0; L->b0 = b0;
                        L->r1 = r1; L->g1 = g1; L->b1 = b1;
                        addPrim(D_800B0A70 + D_800B0CA8[n * 2] / 4, gPrimPtr);
                        gPrimPtr += sizeof(LINE_G2);
                        SetDrawMode(gPrimPtr, 1, 1, gTextures[15].tpage + tex, D_800AFED8);
                        addPrim(D_800B0A70 + D_800B0CA8[n * 2] / 4, gPrimPtr);
                        gPrimPtr += 0xC;
                    }
                }
            }
        }
    }
}

void DrawLine(short x0, short y0, short x1, short y1, u8 r, u8 g, u8 b) {
    setLineF2((LINE_F2 *)gPrimPtr);
    ((LINE_F2 *)gPrimPtr)->x0 = x0; ((LINE_F2 *)gPrimPtr)->y0 = y0;
    ((LINE_F2 *)gPrimPtr)->x1 = x1; ((LINE_F2 *)gPrimPtr)->y1 = y1;
    ((LINE_F2 *)gPrimPtr)->r0 = r; ((LINE_F2 *)gPrimPtr)->g0 = g; ((LINE_F2 *)gPrimPtr)->b0 = b;
    addPrim(&gDrawBuf->ot, gPrimPtr);
    gPrimPtr += sizeof(LINE_F2);
}
