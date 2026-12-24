#include "common.h"
/* DrawDirectionArrow - draws a 7-point outline (rotated by ang, optionally projected through racer k's
 * matrix) as LINE_F2 primitives at height y0; shows a label first when the racer's f503 >= 15.
 * Notes: one short `i` holds the scale (sc) in both scale loops; loop 2 has no do{}while(0) wraps so
 * gcc keeps the stack-array base inside the loop like the original. */

typedef struct 
{
  unsigned addr : 24;
  unsigned len : 8;
  unsigned char r0;
  unsigned char g0;
  unsigned char b0;
  unsigned char code;
} P_TAG;
typedef struct 
{
  unsigned int tag;
  unsigned char r0;
  unsigned char g0;
  unsigned char b0;
  unsigned char code;
  short x0;
  short y0;
  unsigned char u0;
  unsigned char v0;
  unsigned short clut;
  short x1;
  short y1;
  unsigned char u1;
  unsigned char v1;
  unsigned short tpage;
  short x2;
  short y2;
  unsigned char u2;
  unsigned char v2;
  unsigned short pad1;
  short x3;
  short y3;
  unsigned char u3;
  unsigned char v3;
  unsigned short pad2;
} POLY_FT4;
typedef struct 
{
  short v[8];
} S8;
typedef struct 
{
  unsigned int tag;
  u8 r0;
  u8 g0;
  u8 b0;
  u8 code;
  short x0;
  short y0;
  short x1;
  short y1;
} LINE_F2;
typedef struct 
{
  char pad[0x2C0];
  u32 ot;
} DrawEnv;
typedef struct 
{
  short m[3][3];
  u8 pad[0x70 - 0x12];
} Obj70;
typedef struct 
{
  u8 pad[0x503];
  s8 f503;
} Racer;
extern S8 D_80020F1C;
extern S8 D_80020F2C;
extern Obj70 gCameras[];
extern short gEvent;
extern short gMode;
extern short gSinTable[];
extern short *gCosTable;
extern Racer gRacers[];
extern s8 gSplitScreen;
extern s8 D_800B0E38;
extern char *D_800AB448[];
extern char *gPrimPtr;
extern DrawEnv *gDrawBuf;
extern unsigned short DrawText(char *, short, short, int, short, short, int);
void DrawDirectionArrow(short y0, short ang, short k)
{
  short px[8];
  short py[8];
  S8 ax;
  S8 az;
  Obj70 *o;
  short s;
  short c;
  short i;
  int sc;
  short a;
  short b;
  short p;
  short q;
  int X;
  int Y;
  short Z;
  short x0;
  short y0_;
  short x1;
  short y1;
  ax = D_80020F1C;
  az = D_80020F2C;
  o = &gCameras[k];
  if ((gEvent != 3) && (((((u16) (gMode - 1)) < 2) || (gMode == 7)) || (gMode == 0x14)))
  {
    s = gSinTable[ang];
    c = gCosTable[ang];
    if (gRacers[k].f503 >= 15)
    {
      DrawText(D_800AB448[0], 0x100, y0, 0, (gSplitScreen) ? (2) : (0), 7, 0x60);
    }
    if (D_800B0E38 >= 7)
    {
      sc = 15;
      if (gSplitScreen != 0)
      {
        sc = 10;
      }
      for (k = 0; k < 7; k++)
      {
        i = sc;
        a = ax.v[k];
        b = az.v[k];
        x0 = i;
        p = ((a * c) + (b * s)) / 0x4000;
        q = ((-(a * s)) + (b * c)) / 0x4000;
        px[k] = (p * (x0 << 9)) / 81920;
        py[k] = (-(q * x0)) / 256;
      }

    }
    else
    {
      sc = 12;
      if (gSplitScreen != 0)
      {
        sc = 8;
      }
      for (k = 0; k < 8; k++)
      {
        a = ax.v[k];
        b = az.v[k];
        p = ((a * c) + (b * s)) / 0x4000;
        q = ((-(a * s)) + (b * c)) / 0x4000;
        X = ((p * o->m[0][0]) + (q * o->m[0][2])) / 4096;
        Y = ((p * o->m[1][0]) + (q * o->m[1][2])) / 4096;
        Z = (((p * o->m[2][0]) + (q * o->m[2][2])) / 4096) + 0x300;
        px[k] = (X << 16) / (Z * 320);
        py[k] = (((short) (Y + 0x180)) << 7) / Z;
      }

      for (k = 0; k < 7; k++)
      {
        i = sc;
        py[k] -= py[7];
        px[k] = (px[k] * i) / 32;
        py[k] = (py[k] * i) / 32;
      }

    }
    for (k = 0; k < 7; k++)
    {
      x0 = px[k] + 0x100;
      y0_ = y0 + py[k];
      x1 = px[(k + 1) % 7] + 0x100;
      y1 = y0 + py[(k + 1) % 7];
      ((P_TAG *) ((LINE_F2 *) gPrimPtr))->len = (unsigned char) 3;
      ((P_TAG *) ((LINE_F2 *) gPrimPtr))->code = (unsigned char) 0x40;
      ((LINE_F2 *) gPrimPtr)->x0 = x0;
      ((LINE_F2 *) gPrimPtr)->y0 = y0_;
      ((LINE_F2 *) gPrimPtr)->x1 = x1;
      ((LINE_F2 *) gPrimPtr)->y1 = y1;
      ((LINE_F2 *) gPrimPtr)->r0 = 0xFF;
      ((LINE_F2 *) gPrimPtr)->g0 = 0xFF;
      ((LINE_F2 *) gPrimPtr)->b0 = 0xFF;
      ((P_TAG *) gPrimPtr)->addr = (unsigned int) ((unsigned int) ((P_TAG *) (&gDrawBuf->ot))->addr), ((P_TAG *) (&gDrawBuf->ot))->addr = (unsigned int) gPrimPtr;
      gPrimPtr += 0x10;
    }

  }
}
