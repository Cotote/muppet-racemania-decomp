#include "common.h"
/* DrawSpriteRotated - queues a rotated, flippable sprite as a POLY_FT4: builds the 4 corner offsets of a
 * w x h box (flip bits 1/2/4/8 anchor it to an edge; 5 and 10 cancel out), rotates them by `rot` (the
 * unflipped case only rotates corners 0 and 3 and mirrors the others) and scales x by 512/320, culls
 * against the 512x240 screen, then fills the primitive and adds it to the frame's OT.
 * `t`/`ty` are the rotation temps and then also corner 0's screen x/y: the original reused them, which
 * is what gives its register pressure (one product lives on the stack). */
#include "libgpu.h"
typedef struct { char pad[0x2C0]; u32 ot; } DrawEnv;
typedef struct { short tpage; short clut; char pad[12]; } TexInfo;
extern short gSinTable[];
extern short *gCosTable;
extern short D_800B0B08;
extern char *gPrimEnd;
extern DrawEnv *gDrawBuf;
extern char *gPrimPtr;
extern TexInfo gTextures[];
#define gFT4 ((POLY_FT4 *)gPrimPtr)

void DrawSpriteRotated(int x, int y, short w, short h, int flip, u16 rot, u16 u, u16 v, u16 tw, u16 th,
                   u8 r, u8 g, u8 b, u16 tex, u16 clut, u16 mode) {
    short px[4], py[4];
    short f;
    short i;
    short a;
    short s, c;
    int t;
    int ty;
    int x1, y1, x2, y2, x3, y3;

    if (gPrimPtr + 0x34 < gPrimEnd) {
        f = flip & 0xF;
        if (f == 0) {
            px[0] = px[3] = -w;
            px[1] = px[2] = w;
            py[0] = py[1] = -h;
            py[2] = py[3] = h;
        } else {
            if ((flip & 5) == 5) {
                f ^= 5;
            }
            if ((f & 0xA) == 0xA) {
                f ^= 0xA;
            }
            if (f & 4) {
                py[0] = py[1] = -(h * 2);
                py[2] = py[3] = 0;
            } else if (f & 1) {
                py[0] = py[1] = 0;
                py[2] = py[3] = h * 2;
            } else {
                py[0] = py[1] = -h;
                py[2] = py[3] = h;
            }
            if (f & 8) {
                px[0] = px[3] = -(w * 2);
                px[1] = px[2] = 0;
            } else if (f & 2) {
                px[0] = px[3] = 0;
                px[1] = px[2] = w * 2;
            } else {
                px[0] = px[3] = -w;
                px[1] = px[2] = w;
            }
        }
        a = rot;
        if (a != 0) {
            s = gSinTable[a];
            c = gCosTable[a];
            if (f == 0) {
                t = (px[0] * c - py[0] * s) / 16384;
                ty = (px[0] * s + py[0] * c) / 16384;
                py[0] = ty;
                px[0] = (t << 9) / 320;
                t = (px[3] * c - py[3] * s) / 16384;
                ty = (px[3] * s + py[3] * c) / 16384;
                py[3] = ty;
                px[3] = (t << 9) / 320;
                px[1] = -px[3];
                py[1] = -py[3];
                px[2] = -px[0];
                py[2] = -py[0];
            } else {
                for (i = 0; i < 4; i++) {
                    t = (px[i] * c - py[i] * s) / 16384;
                    ty = (px[i] * s + py[i] * c) / 16384;
                    py[i] = ty;
                    px[i] = (t << 9) / 320;
                }
            }
        } else {
            px[0] = (px[0] << 9) / 320;
            py[0] = py[0];
            px[2] = (px[2] << 9) / 320;
            py[2] = py[2];
        }
        if (rot != 0) {
            t = x + px[0];
            x1 = x + px[1];
            x2 = x + px[3];
            x3 = x + px[2];
            if (t < 0 && x1 < 0 && x2 < 0 && x3 < 0) {
                return;
            }
            if (t >= 512 && x1 >= 512 && x2 >= 512 && x3 >= 512) {
                return;
            }
            ty = y + py[0];
            y1 = y + py[1];
            y2 = y + py[3];
            y3 = y + py[2];
            if (ty < 0 && y1 < 0 && y2 < 0 && y3 < 0) {
                return;
            }
            if (ty >= 240 && y1 >= 240 && y2 >= 240 && y3 >= 240) {
                return;
            }
        } else {
            t = x2 = x + px[0];
            if (t >= 512) {
                return;
            }
            x1 = x3 = x + px[2];
            if (x1 < 0) {
                return;
            }
            ty = y1 = y + py[0];
            if (ty >= 240) {
                return;
            }
            y2 = y3 = y + py[2];
            if (y2 < 0) {
                return;
            }
        }
        setPolyFT4(gFT4);
        if ((short)mode == 0x60) {
            setSemiTrans(gFT4, 0);
        } else {
            setSemiTrans(gFT4, 1);
        }
        setXY4(gFT4, t, ty, x1, y1, x2, y2, x3, y3);
        setUV4(gFT4, u, v, u + tw, v, u, v + th, u + tw, v + th);
        setRGB0(gFT4, r, g, b);
        gFT4->clut = gTextures[(short)tex].clut + clut;
        gFT4->tpage = gTextures[(short)tex].tpage + mode;
        addPrim(&gDrawBuf->ot, gPrimPtr);
        gPrimPtr += sizeof(POLY_FT4);
        D_800B0B08 = tex;
    }
}
