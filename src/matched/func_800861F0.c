#include "common.h"
/* AddShadowQuad - queues a ground shadow quad (4 corners rotated by the surface normal) with flag-dependent colours. */
typedef struct 
{
  short x;
  short z;
} Corner;
typedef struct 
{
  short vx;
  short vy;
  short vz;
} SV3;
typedef struct 
{
  u8 pad[8];
  short nx;
  short ny;
  short nz;
} Normal;
typedef struct 
{
  int x;
  int y;
  int z;
  SV3 v[4];
  u8 r;
  u8 g;
  u8 b;
  u8 a;
  u8 f28;
  u8 f29;
  u8 f2A;
  u8 f2B;
  short f2C;
  short pad2E;
} Shadow;
extern u8 D_800B0DCD;
extern Shadow D_800CB058[];
extern Corner D_800AC168[];
extern short gAimYaw;
extern short gAimPitch;
extern void AimAt(int, int, int);
extern char MakeMatrixZY(short, short, MATRIX *);
void AddShadowQuad(int x, int y, int z, Normal *n, short size, u16 f29, u16 f2B, u16 flags)
{
  MATRIX m;
  Shadow *s;
  short i;
  int c;
  if (D_800B0DCD < 32)
  {
    s = &D_800CB058[D_800B0DCD];
    s->x = x;
    s->y = y;
    s->z = z;
    if (n != 0)
    {
      AimAt(n->nx, n->ny, n->nz);
    }
    else
    {
      gAimYaw = 0;
      gAimPitch = 0;
    }
    MakeMatrixZY(gAimPitch, gAimYaw, &m);
    for (i = 0; i < 4; i++)
    {
      s->v[i].vx = ((((D_800AC168[i].x * size) / 16) * m.m[0][0]) + (((D_800AC168[i].z * size) / 16) * m.m[0][2])) >> 12;
      s->v[i].vy = ((((D_800AC168[i].x * size) / 16) * m.m[1][0]) + (((D_800AC168[i].z * size) / 16) * m.m[1][2])) >> 12;
      s->v[i].vz = ((((D_800AC168[i].x * size) / 16) * m.m[2][0]) + (((D_800AC168[i].z * size) / 16) * m.m[2][2])) >> 12;
    }

    if (flags & 1)
    {
      s->r = 0x80;
      s->g = 0x10;
      s->b = 0xC0;
      s->f2C = 0x40;
      s->a = 0x10;
      s->f28 = 0x15;
    }
    else
      if (flags & 2)
    {
      s->r = 0x68;
      s->g = 0x18;
      s->b = 0xA8;
      s->f2C = 0x20;
      s->a = 0x18;
      s->f28 = 0x14;
    }
    else
    {
      s->r = 0xA0;
      s->g = 0x20;
      s->a = 0x20;
      s->f2C = 0x40;
      s->b = 0;
      s->f28 = 0x14;
    }
    s->f29 = f29;
    s->f2B = f2B;
    s->f2A = 1;
    D_800B0DCD++;
  }
}
