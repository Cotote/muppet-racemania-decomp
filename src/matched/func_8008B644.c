#include "common.h"
/* SetRacerCharacter - gives racer `p` character `chr` (a random unlocked one with a model if chr is 0xFF
 * or has no model): copies the character's model object (0x174 bytes) into the racer, scales its
 * handling stats, randomises the wheel/part spin phases and sets the ride height and start position. */
typedef struct { u8 pad[3]; u8 flags; } Flag4;
typedef struct { u8 b[4]; } Bytes4;
typedef struct {
    int pad00[0x1C / 4];
    u8 pad1C[2];
    short spin;             /* 0x1E */
    u8 pad20[6];
    u16 flags;              /* 0x26 */
    u8 pad28[3];
    u8 f2B;
} Part;                     /* 0x2C */
typedef struct {
    Part parts[7];
    u8 pad134[0x28];
    u8 count;               /* 0x15C */
    u8 pad15D[7];
    short f164, f166, f168, f16A, f16C;
    u8 pad16E[2];
    short height;           /* 0x170 */
    u8 pad172[2];
} Obj;                      /* 0x174 */
typedef struct {
    int x, y, z;            /* 0x000 */
    int pad0C[2];
    Obj obj;                /* 0x014 */
    short f188, f18A;       /* 0x188 */
    u8 pad18C[0x1A4];
    int f330, f334, f338, f33C, f340, f344;
    u8 pad348[0xF0];
    short f438, f43A;
    u8 pad43C[0x68];
    u8 f4A4;
    u8 pad4A5[0xC];
    u8 chr;                 /* 0x4B1 */
    u8 kart;                /* 0x4B2 */
} Racer;
extern Flag4 gVehicleInfo[];
extern u8 D_800D1560[];
extern Obj gVehicleTable[];
extern Bytes4 D_800AC038[];
extern int rand(void);

void SetRacerCharacter(Racer *p, short chr) {
    short d;
    short c;
    short i;

    if (chr == 0xFF || D_800D1560[chr] == 0xFF) {
        d = 683;
    again:
        c = rand() / d;
        if (!(gVehicleInfo[c].flags & 1))
            goto again;
        if (D_800D1560[c] == 0xFF)
            goto again;
        chr = c;
    }
    p->chr = chr;
    p->f4A4 = D_800D1560[(u8)chr];
    i = p->chr;
    p->obj = gVehicleTable[i];
    *(Bytes4 *)&p->f188 = D_800AC038[p->kart];
    p->obj.f164 = 0x40;
    p->obj.f166 = gVehicleTable[i].f166 * 75 / 100;
    p->obj.f168 = gVehicleTable[i].f168 * 96 / 100;
    p->obj.f16A = gVehicleTable[i].f16A * 36 / 100;
    p->obj.f16C = gVehicleTable[i].f16C * 128 / 100;
    for (i = 0; i < p->obj.count; i++) {
        p->obj.parts[i].spin = (p->obj.parts[i].flags & 0xC0) ? 0 : rand() / 8;
        p->obj.parts[i].f2B = 0;
    }
    p->f43A = 0;
    p->f438 = (p->obj.height - p->f188 - p->f18A) << 5;
    p->f330 = p->f334 = p->x;
    p->f338 = p->f33C = p->y + (p->obj.height << 5);
    p->f340 = p->f344 = p->z;
}
