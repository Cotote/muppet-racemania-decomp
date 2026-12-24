#include "names.h"
/* Keys: v = b->buttons; v = ~v; stick bytes are lx, rx, ly, ry. */
/* ReadPad - reads pad `port`: polls the pad (PadGetState), handles (re)connection, and for an
 * analog pad (type 0x50) or a dual-analog pad (type 0x70) converts the sticks into D_800B0CC0/CC4
 * (stick mode in D_800B0644) and the buttons into the game's bit mask; digital pads (0x40) return the
 * inverted raw buttons. */
typedef struct {
    unsigned char status, type;
    unsigned short buttons;
    unsigned char lx, rx, ly, ry;
    char pad8[0x22 - 8];
} PadBuf;
typedef struct {
    char pad0[2];
    short f2;
    unsigned char f4;
    char pad5[0x40 - 5];
} PadState;
typedef struct { char pad[6]; } Act;
short D_800B0A62;
extern int gTicks;
extern PadBuf D_800DFEA0[];
extern PadState D_800D4BE8[];
extern short D_800B063C[];
extern short D_800B0640[];
extern unsigned short D_800B0F48[];
extern Act D_800ABC00[];
unsigned short D_800B0644;
int D_800B0CC0;
int D_800B0CC4;
int D_800B0EF4;
int D_800B0F14;
int PadGetState(int);
short PadInfoMode(int, int, int);
int PadSetActAlign(int, Act *);
void PadSetAct(int, short *, int);

#define STICKS(b)                                                                  \
    switch (D_800B0644 & 3) {                                                      \
    case 0:                                                                        \
    default:                                                                       \
        D_800B0CC0 = (b->ly - 0x80) << 8;                                          \
        break;                                                                     \
    case 1:                                                                        \
        D_800B0CC0 = (b->lx - 0x80) << 8;                                          \
        break;                                                                     \
    case 2:                                                                        \
        D_800B0CC0 = (b->ly - 0x80) << 8;                                          \
        if (-D_800B0EF4 < D_800B0CC0 && D_800B0CC0 < D_800B0EF4) {                 \
            D_800B0CC0 = (b->lx - 0x80) << 8;                                      \
            if (!(-D_800B0EF4 < D_800B0CC0 && D_800B0CC0 < D_800B0EF4))            \
                D_800B0644 = (D_800B0644 & 0xC) | 1;                               \
        } else {                                                                   \
            D_800B0644 &= 0xC;                                                     \
        }                                                                          \
        break;                                                                     \
    }                                                                              \
    switch (D_800B0644 & 0xC) {                                                    \
    case 0:                                                                        \
    default:                                                                       \
        D_800B0CC4 = (0x80 - b->ry) << 8;                                          \
        break;                                                                     \
    case 4:                                                                        \
        D_800B0CC4 = (0x80 - b->rx) << 8;                                          \
        break;                                                                     \
    case 8:                                                                        \
        D_800B0CC4 = (0x80 - b->ry) << 8;                                          \
        if (-D_800B0F14 < D_800B0CC4 && D_800B0CC4 < D_800B0F14) {                 \
            D_800B0CC4 = (0x80 - b->rx) << 8;                                      \
            if (!(-D_800B0F14 < D_800B0CC4 && D_800B0CC4 < D_800B0F14))            \
                D_800B0644 = (D_800B0644 & 3) | 4;                                 \
        } else {                                                                   \
            D_800B0644 &= 3;                                                       \
        }                                                                          \
        break;                                                                     \
    }                                                                              \
    v = 0;                                                                         \
    if (D_800B0CC0 < -D_800B0EF4)                                                  \
        v |= 0x80;                                                                 \
    if (D_800B0EF4 < D_800B0CC0)                                                   \
        v |= 0x20;                                                                 \
    if (D_800B0CC4 < -D_800B0F14)                                                  \
        v |= 0x40;                                                                 \
    if (D_800B0F14 < D_800B0CC4)                                                   \
        v |= 0x10;                                                                 \
    if (!(b->buttons & 0x80)) {                                                    \
        v |= 0x80;                                                                 \
        D_800B0CC0 = -0x7FFF;                                                      \
    }                                                                              \
    if (!(b->buttons & 0x20)) {                                                    \
        v |= 0x20;                                                                 \
        D_800B0CC0 = 0x7FFF;                                                       \
    }                                                                              \
    if (!(b->buttons & 0x10)) {                                                    \
        v |= 0x10;                                                                 \
        D_800B0CC4 = 0x7FFF;                                                       \
    }                                                                              \
    if (!(b->buttons & 0x40)) {                                                    \
        v |= 0x40;                                                                 \
        D_800B0CC4 = -0x7FFF;                                                      \
    }

int ReadPad(short port) {
    PadBuf *b;
    PadState *s;
    int r, v, ch, i;
    unsigned short k;
    int t;

    if (D_800B0A62 == 0)
        return 0;
    i = port;
    ch = i * 16;
    b = &D_800DFEA0[i];
    s = &D_800D4BE8[i];
    r = PadGetState(ch);
    if (r == 1)
        s->f4 = 0;
    if (s->f4 == 0) {
        PadSetAct(ch, &s->f2, 2);
        if (r == 2) {
            s->f4 = 1;
        } else if (r == 6) {
            D_800B0640[i] = PadInfoMode(ch, 4, 1);
            if (PadSetActAlign(ch, &D_800ABC00[i]) != 0)
                s->f4 = 1;
        }
    }
    if (b->status == 0xFF) {
        if (D_800B0F48[port] >= 6) {
            D_800B063C[port] = 3;
            D_800B0640[port] = 0;
        } else {
            D_800B0F48[port] += gTicks;
        }
    } else {
    D_800B0F48[port] = 0;
    t = b->type & 0xF0;
    if (t == 0x40) {
        D_800B063C[port] = 0;
        v = b->buttons;
        v = ~v;
        return v & 0xFFFF;
    }
    if (t == 0x50) {
        D_800B063C[port] = 2;
        D_800B0EF4 = 0x1800;
        D_800B0F14 = 0x1800;
        STICKS(b);
        k = b->buttons;
        if (!(k & 0x8000))
            v |= 0x200;
        if (!(k & 0x2000))
            v |= 0x2000;
        if (!(k & 0x1000))
            v |= 0x800;
        if (!(k & 0x4000))
            v |= 0x4000;
        if (!(k & 8))
            v |= 8;
        if (!(k & 0x800))
            v |= 0x1000;
        if (!(k & 0x200))
            v |= 0x400;
        if (!(k & 0x400))
            v |= 0x8000;
        if (!(k & 0x100))
            v |= 0x100;
        return v;
    }
    if (t == 0x70) {
        D_800B063C[port] = 1;
        D_800B0EF4 = 0x2BC0;
        D_800B0F14 = 0x2BC0;
        STICKS(b);
        k = b->buttons;
        if (!(k & 1))
            v |= 1;
        if (!(k & 0x8000))
            v |= 0x8000;
        if (!(k & 0x2000))
            v |= 0x2000;
        if (!(k & 0x1000))
            v |= 0x1000;
        if (!(k & 0x4000))
            v |= 0x4000;
        if (!(k & 8))
            v |= 8;
        if (!(k & 0x800))
            v |= 0x800;
        if (!(k & 0x200))
            v |= 0x200;
        if (!(k & 0x400))
            v |= 0x400;
        if (!(k & 0x100))
            v |= 0x100;
        return v;
    }
    }
    return 0;
}
