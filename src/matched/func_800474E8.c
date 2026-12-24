#include "common.h"
/* DrawText - draws string `s` at (x, y) as SPRT glyphs from the font table (size 0/1/2 picks
 * the font), aligned by `align` bits (1/4 vertical, 2/8 horizontal) and clipped to the screen window.
 * Accented letters (bytes >= 0x80, via SplitAccent) get an extra accent sprite; "#d" / "#a"-"#f"
 * changes the colour; t/o/x/s map to button icons. Ends with a draw-mode prim for the font tpage.
 * The (u8)ch casts on the compares are needed to match. */
#include "libgpu.h"
typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    short x0, y0;
    u8 u0, v0; u16 clut;
    short w, h;
} SPRT;
typedef struct { u8 u, v, w, h; } Glyph;
#define setShadeTex(p, tge) ((tge) ? setcode(p, getcode(p) | 0x01) : setcode(p, getcode(p) & ~0x01))
#define S ((SPRT *)gPrimPtr)
#define ROOM 0x34 /* the game checks for room for a POLY_GT4 (52 bytes) */
short D_800B0688, D_800B068A;
u8 gTextR, gTextG, gTextB;
short D_800B0B22;
char *gPrimEnd;
char *gDrawBuf;
char *gPrimPtr;
extern u8 D_800ABBAB[];
extern u8 D_800ABBDC[];
extern u8 D_800ABC0C[];
extern Glyph D_800ABC18[];
extern Glyph D_800ABF18[];
extern int D_800AFED8;
extern short gViewX0, gViewX1;
typedef struct { short tpage, clut; } TP;
extern TP D_800DFFF0;
extern void SplitAccent(u8 *, short *);
extern void SetDrawMode(char *, int, int, int, int *);

void DrawText(u8 *s, int x, int y, short align, short size, u16 col, int layer) {
    u8 c;
    short acc;
    u8 *p;
    int ch;
    short ty;
    u8 d;
    short w;
    u16 h;
    short hh, y0, sp, yc;
    short ai;
    short white;
    u32 *ot;
    Glyph *g, *a;
    u16 gw;

    if (size == 1) {
        h = 0x18;
    } else {
        h = 0x10;
        if (size == 2)
            h = 0xC;
    }
    if ((align & 5) == 4)
        y += 1 - h;
    else if ((align & 5) != 1)
        y -= h >> 1;
    if (y > D_800B068A || y + (h - 1) < D_800B0688)
        goto end;
    y0 = y;
    if (size == 2) {
        sp = 2;
    } else {
        sp = 3;
        if (size == 1)
            sp = 5;
    }
    w = 0;
    for (p = s; (ch = *p) != 0; p++) {
        c = ch;
        if ((u8)ch == 0xA8) {
            c = 0x40;
        } else if ((u8)ch == 0xF8) {
            c = 0x26;
        } else if ((u8)ch >= 0x80) {
            SplitAccent(&c, &acc);
            if (acc == -1)
                continue;
        } else if ((u8)ch == '#') {
            if (p[1] != 0) {
                p++;
                continue;
            }
        } else if ((u8)ch == 't') {
            c = 0x5B;
        } else if ((u8)ch == 'o') {
            c = 0x5C;
        } else if ((u8)ch == 'x') {
            c = 0x5D;
        } else if ((u8)ch == 's') {
            c = 0x5E;
        } else if (ch - 'a' < 26u || ch - 0x20 >= 0x40u) {
            continue;
        }
        if (size == 2)
            c -= 0x20;
        else if (size == 1)
            c += 0x60;
        else
            c += 0x20;
        w = w + (D_800ABC18[c].w + 1) - sp;
    }
    w += sp;
    D_800B0B22 = w;
    if ((align & 0xA) == 8)
        x += 1 - w;
    else if ((align & 0xA) != 2)
        x -= w / 2;
    if (x > 0x200 || x + w < 0)
        goto end;
    if (layer == 0x20) {
        white = 0;
    } else if (gTextR != 0x80 || gTextG != gTextR || gTextB != gTextG) {
        col = 0;
        white = 0;
    } else {
        white = 1;
    }
    hh = h;
    yc = 0;
    col = D_800ABC0C[(short)col];
    if (y < D_800B0688) {
        yc = D_800B0688 - y;
        hh -= yc;
        y = D_800B0688;
    }
    ty = y + (hh - 1);
    if (ty > D_800B068A)
        hh -= ty - D_800B068A;
    ot = (u32 *)(gDrawBuf + 0x2C0);
    for (p = s; *p != 0; p++) {
        acc = -1;
        ai = -1;
        ch = *p;
        c = ch;
        if ((u8)ch == 0xA8) {
            c = 0x40;
        } else if ((u8)ch == 0xF8) {
            c = 0x26;
        } else if ((u8)ch >= 0x80) {
            SplitAccent(&c, &acc);
            if (acc == -1)
                continue;
        } else if ((u8)ch == '#') {
            d = p[1];
            if (d >= '0' && d <= '9') {
                col = D_800ABBDC[d];
                p++;
            } else if (d >= 'a' && d <= 'f') {
                col = D_800ABBAB[d];
                p++;
            } else if (d != 0) {
                p++;
            }
            continue;
        } else if ((u8)ch == 't') {
            c = 0x5B;
            ai = 4;
        } else if ((u8)ch == 'o') {
            c = 0x5C;
            ai = 4;
        } else if ((u8)ch == 'x') {
            c = 0x5D;
            ai = 4;
        } else if ((u8)ch == 's') {
            c = 0x5E;
            ai = 4;
        } else if (ch - 'a' < 26u || ch - 0x20 >= 0x40u) {
            continue;
        }
        if (size == 2)
            c -= 0x20;
        else if (size == 1)
            c += 0x60;
        else
            c += 0x20;
        g = &D_800ABC18[c];
        if (g->h == 0)
            continue;
        gw = g->w;
        if (*p != ' ') {
            if (acc != -1 && gPrimPtr + ROOM < gPrimEnd) {
                a = &D_800ABF18[acc];
                if (size == 1)
                    a += 0x10;
                else if (size == 0)
                    a += 8;
                setlen(S, 4);
                setcode(S, 0x64);
                if (layer == 0x60)
                    setSemiTrans(S, 0);
                else
                    setSemiTrans(S, 1);
                if (ai == -1) {
                    if (white)
                        setShadeTex(S, 1);
                    else
                        setShadeTex(S, 0);
                    if (!white) {
                        S->r0 = gTextR;
                        S->g0 = gTextG;
                        S->b0 = gTextB;
                    }
                } else {
                    setShadeTex(S, 1);
                }
                S->u0 = a->u;
                S->v0 = a->v;
                ty = y0 - (a->h - 1);
                S->x0 = (x + (gw >> 1)) - (a->w >> 1);
                S->y0 = ty;
                S->w = a->w;
                S->h = a->h;
                S->clut = D_800DFFF0.clut + (ai == -1 ? (short)col : ai);
                addPrim(ot, gPrimPtr);
                gPrimPtr += sizeof(SPRT);
            }
            if (x <= gViewX1 && x + (gw - 1) >= gViewX0) {
                if (gPrimPtr + ROOM < gPrimEnd) {
                    setlen(S, 4);
                    setcode(S, 0x64);
                    if (layer == 0x60)
                        setSemiTrans(S, 0);
                    else
                        setSemiTrans(S, 1);
                    if (ai == -1) {
                        if (white)
                            setShadeTex(S, 1);
                        else
                            setShadeTex(S, 0);
                        if (!white) {
                            S->r0 = gTextR;
                            S->g0 = gTextG;
                            S->b0 = gTextB;
                        }
                    } else {
                        setShadeTex(S, 1);
                    }
                    S->u0 = g->u;
                    S->v0 = yc + g->v;
                    S->x0 = x;
                    S->y0 = y;
                    S->w = gw;
                    S->h = hh;
                    S->clut = D_800DFFF0.clut + (ai == -1 ? (short)col : ai);
                    addPrim(ot, gPrimPtr);
                    gPrimPtr += sizeof(SPRT);
                }
            }
        }
        x += gw + 1;
        x -= sp;
    }
    if (gPrimPtr + ROOM < gPrimEnd) {
        SetDrawMode(gPrimPtr, 1, 1, D_800DFFF0.tpage + layer, &D_800AFED8);
        addPrim(ot, gPrimPtr);
        gPrimPtr += 0xC;
    }
end:
    gTextB = 0x80;
    gTextG = 0x80;
    gTextR = 0x80;
}
