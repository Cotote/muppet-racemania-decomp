/* verify-rodata: 0x80020B14 */
#include "common.h"
/* CountModelPolys - counts the polygons in a model's primitive list (skips verts/normals when the count is
 * negative; quads count 2; clears flag 8 on the textured-strip types). Hidden helpers after it:
 * CountModelFaces counts entries in a model's part lists, func_80025D84 is empty. */

int CountModelPolys(int *mdl, int *out) {
    short *p;
    int n;
    int c;
    int total;
    int m;
    short *q;
    *out = 0;
    n = mdl[0];
    p = (short *)(mdl + 1);
    if (n < 0) {
        m = -n;
        q = p + m * 4;
        q += 2;
        p = q + m * 2;
        mdl[0] = n;
    } else {
        p += n * 4;
    }
    total = 0;
    while (p[0] != -1) {
        switch (*(u16 *)p & 0x1F) {
        case 0:
        case 2:
        case 4:
        case 6:
            c = p[1];
            p += 2;
            for (; c > 0; c--) {
                total++;
                p += 6;
            }
            break;
        case 8:
        case 10:
        case 12:
        case 14:
            c = p[1];
            p += 2;
            for (; c > 0; c--) {
                total += 2;
                p += 6;
            }
            break;
        case 1:
        case 3:
            c = p[1];
            p += 2;
            for (; c > 0; c--) {
                total++;
                p += 6;
            }
            break;
        case 9:
        case 11:
            c = p[1];
            p += 2;
            for (; c > 0; c--) {
                total += 2;
                p += 6;
            }
            break;
        case 16:
        case 18:
        case 20:
        case 22:
        case 24:
        case 26:
        case 28:
        case 30:
            c = p[1];
            p[0] &= ~8;
            p += 2;
            for (; c > 0; c--) {
                total++;
                p += 2;
            }
            break;
        case 17:
        case 19:
        case 25:
        case 27:
            c = p[1];
            p[0] &= ~8;
            p += 2;
            for (; c > 0; c--) {
                total++;
                p += 2;
            }
            break;
        }
    }
    return total;
}


int CountModelFaces(int *mdl)
{
  int total;
  int n;
  int c;
  int *p;
  int *q;
  total = 0;
  p = mdl;
  n = p[0];
  q = p + 1;
  p = q + (n * 3);
  for (; n > 0; n--)
  {
    c = *p;
    p++;
    for (; c > 0; c--)
    {
      total++;
      p += 11;
    }

  }

  return total;
}

void func_80025D84(void) {
}
