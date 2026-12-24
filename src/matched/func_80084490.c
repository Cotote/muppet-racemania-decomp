#include "names.h"
/* verify-rodata: 0x80023378 */
/* InitLevelObjects - sets up the per-level object table D_800D8630[32] (0x1C-byte records).
 * If the data at gLevelSections[19] holds a multiple of 3, makes n/3 (max 8) random start pairs in
 * D_800BC648[] (random position /8, direction +-5, x3 on levels 26/27). Clears all 32 records,
 * then a switch on the level id gCourse (cases 3..31, jump table at 0x80023378) fills in the
 * level's objects one by one (D_800D8630[D_800B0F2E++]); finally copies each velocity to its
 * "previous" slot and clears unk16.
 * Notes: the section pointer is read twice because the byte store before the test makes GCC forget table entries;
 * the last statement of a strength-reduced loop body decides which field the pointer register
 * points at (offset 0x17 in the clear loop, 0x16 in the final loop).
 * Matches byte-for-byte with: GCC 2.7.2 -O2 -G8, maspsx 2.56, GNU as -G0
 *   verify.py: EXACT InitLevelObjects: all 5468 bytes identical at 0x80084490, plus 116 bytes of rodata at 0x80023378
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef signed char s8;

typedef struct {
    short x, y, z;          /* 0x00 */
    short vx, pvx;          /* 0x06 */
    short vy, pvy;          /* 0x0A */
    short vz, pvz;          /* 0x0E */
    short id;               /* 0x12 */
    short link;             /* 0x14 */
    u8 unk16;
    s8 unk17;
    u8 type;                /* 0x18 */
    u8 unk19;
    s8 unk1A;
    u8 pad1B;
} Obj;

typedef struct { short a, b; } Pair;

extern u8 D_800B0B2A;
extern s8 *gRandomBytes;
extern short D_800B0F2E;
extern int gCourse;
extern Pair D_800BC648[];
extern u16 *gLevelSections[];
extern Obj D_800D8630[];

extern int rand();

#define NEW() (p = &D_800D8630[D_800B0F2E++])

void InitLevelObjects(void) {
    Obj *p;
    short i;
    short s;
    u16 n;
    short s2;

    D_800B0B2A = 0;
    if (gLevelSections[19] != 0) {
        n = *gLevelSections[19];
        if (n % 3 == 0) {
            D_800B0B2A = n / 3;
            if (D_800B0B2A > 8) {
                D_800B0B2A = 8;
            }
            for (i = 0; i < D_800B0B2A; i++) {
                D_800BC648[i].a = rand() / 8;
                D_800BC648[i].b = rand() < 0x4000 ? 5 : -5;
                if (gCourse == 26 || gCourse == 27) {
                    D_800BC648[i].b *= 3;
                }
            }
        }
    }
    p = D_800D8630;
    for (i = 0; i < 32; i++, p++) {
        p->x = 0;
        p->vx = 0;
        p->y = 0;
        p->vy = 0;
        p->z = 0;
        p->vz = 0;
        p->id = -1;
        p->link = -1;
        p->type = 0;
        p->unk19 = 0;
        p->unk1A = -1;
        p->unk17 = -1;
    }
    D_800B0F2E = 0;
    switch (gCourse) {
    case 26:
    case 27:
        for (i = 0; i < 6; i++) {
            NEW();
            p->y = rand() / 8;
            p->vy = D_800BC648[i].b;
            p->id = i + 1;
            p->type = 1;
        }
        break;
    case 23:
        NEW(); p->type = 5; p->unk19 = 1; p->unk17 = 0; p->id = 1; p->link = 0;
        NEW(); p->type = 5; p->unk19 = 1; p->unk17 = 1; p->id = 6; p->link = 1;
        NEW(); p->id = 11; p->type = 6; p->unk19 = 1; p->unk17 = 2; p->link = 2;
        NEW(); p->id = 17; p->type = 5; p->unk19 = 1; p->unk17 = 3; p->link = 3;
        NEW(); p->id = 22; p->link = 4; p->type = 5; p->unk19 = 1; p->unk17 = 4;
        NEW(); p->type = 5; p->unk19 = 1; p->unk17 = 5; p->id = 80; p->link = 5;
        NEW(); p->type = 5; p->unk19 = 1; p->unk17 = 6; p->id = 85; p->link = 6;
        NEW(); p->type = 5; p->unk19 = 1; p->unk17 = 7; p->id = 90; p->link = 7;
        NEW(); p->id = 108; p->type = 5; p->unk19 = 1; p->unk17 = 8; p->link = 8;
        NEW(); p->y = rand() / 8; p->vy = D_800BC648[0].b; p->type = 1; p->id = 113;
        NEW(); p->y = rand() / 8; p->vy = rand() < 0x4000 ? 5 : -5; p->id = 101; p->type = 7;
        break;
    case 28:
        NEW(); p->type = 1; p->unk17 = 0; p->id = 1;
        NEW(); p->type = 1; p->unk17 = 1; p->id = 2;
        NEW(); p->id = 3; p->type = 1; p->unk17 = 2;
        break;
    case 18:
        NEW(); p->y = rand() / 8; p->vy = *gRandomBytes++ < 0 ? 5 : -5; p->id = 1; p->type = 1;
        break;
    case 3:
        NEW(); p->id = 1; p->type = 1; p->link = 0; p->unk19 = 1; p->unk17 = 0;
        break;
    case 22:
        NEW(); p->y = rand() / 8; p->vy = D_800BC648[0].b; p->type = 1; p->id = 1;
        NEW(); p->y = rand() / 8; p->vy = D_800BC648[0].b; p->type = 1; p->id = 1;
        NEW(); p->y = rand() / 8; p->vy = D_800BC648[1].b; p->type = 1; p->id = 2;
        NEW(); p->y = rand() / 8; p->vy = D_800BC648[2].b; p->type = 1; p->id = 3;
        NEW(); p->y = rand() / 8; p->vy = D_800BC648[3].b; p->type = 1; p->id = 4;
        NEW(); p->y = rand() / 8; p->vy = D_800BC648[4].b; p->type = 1; p->id = 5;
        NEW(); p->y = rand() / 8; p->vy = D_800BC648[5].b; p->type = 1; p->id = 24;
        NEW(); p->type = 5; p->unk19 = 1; p->unk17 = 0; p->id = 6; p->link = 0;
        NEW(); p->type = 5; p->unk19 = 1; p->unk17 = 1; p->id = 11; p->link = 1;
        NEW(); p->type = 5; p->unk19 = 1; p->unk17 = 2; p->id = 16; p->link = 2;
        NEW(); p->type = 1; p->unk19 = 1; p->unk17 = 3; p->id = 21; p->link = 3;
        NEW(); p->type = 1; p->unk19 = 1; p->unk17 = 4; p->id = 22; p->link = 4;
        NEW(); p->id = 23; p->type = 1; p->link = 5; p->unk19 = 1; p->unk17 = 5;
        break;
    case 9:
        NEW(); p->id = 31; p->type = 1; p->link = 0; p->unk19 = 1; p->unk17 = 0;
        break;
    case 6:
        NEW(); p->id = 1; p->type = 4; p->link = 0; p->unk19 = 2; p->unk17 = 0;
        break;
    case 8:
        NEW(); p->type = 3; p->unk19 = 1; p->unk17 = 0; p->id = 1; p->link = 0;
        NEW(); p->id = 4; p->type = 3; p->link = 1; p->unk19 = 1; p->unk17 = 1;
        break;
    case 12:
        NEW(); p->y = rand() / 8; p->vy = D_800BC648[0].b; p->type = 2; p->id = 5;
        NEW(); p->y = rand() / 8; p->vy = D_800BC648[1].b; p->type = 2; p->id = 3;
        NEW(); p->y = 414; p->z = rand() / 8; p->type = 1; p->vz = 8; p->id = 7;
        NEW(); p->y = 289; p->z = rand() / 8; p->type = 1; p->vz = -12; p->id = 8;
        NEW(); p->y = 169; p->z = rand() / 8; p->vz = 16; p->id = 9; p->type = 1;
        break;
    case 31:
        for (i = 0; i < 12; i++) {
            NEW();
            p->y = rand() / 8;
            s = (u8)*gRandomBytes++ / 29;
            if (i >= 8) { s2 = s + 24; } else { s2 = s + 8; }
            p->vy = *gRandomBytes++ < 0 ? -s2 : s2;
            p->id = i + 1;
            p->type = 1;
        }
        NEW(); p->type = 2; p->unk19 = 1; p->unk17 = 0; p->id = 13; p->link = 0;
        NEW(); p->id = 15; p->type = 2; p->link = 1; p->unk19 = 1; p->unk17 = 1;
        for (i = 0; i < 5; i++) {
            NEW(); p->id = i + 17; p->type = 1; p->link = i + 2; p->unk19 = 1; p->unk17 = i + 2;
        }
        NEW(); p->y = rand() / 8; p->vy = D_800BC648[0].b; p->id = 22; p->type = 1;
        break;
    case 15:
        NEW(); p->y = rand() / 8; p->vy = D_800BC648[0].b; p->type = 2; p->id = 1;
        NEW(); p->y = rand() / 8; p->type = 1; p->unk1A = 1; p->vy = 96; p->id = 3;
        NEW(); p->x = rand() / 8; p->vx = 96; p->id = 4; p->type = 1; p->unk1A = 0;
        break;
    case 29:
        NEW(); p->x = rand() / 8; p->type = 2; p->vx = -28; p->id = 1;
        NEW(); p->x = rand() / 8; p->vx = -24; p->id = 3; p->type = 2;
        break;
    case 25:
        for (i = 0; i < 8; i++) {
            NEW();
            p->y = rand() / 8;
            p->vy = D_800BC648[i].b;
            p->id = i + 1;
            p->type = 1;
        }
        for (i = 0; i < 19; i++) {
            NEW();
            p->id = i + 9;
            p->type = 1;
            p->unk1A = i;
            if (i == 8) {
                p->x = rand() / 8;
                p->vx = 96;
            } else if ((i >= 2 && i < 8) || (i >= 12 && i < 14)) {
                p->z = rand() / 8;
                p->vz = 96;
            } else {
                p->y = rand() / 8;
                p->vy = 96;
            }
        }
        break;
    }
    p = D_800D8630;
    for (i = 0; i < 32; i++, p++) {
        p->pvx = p->vx;
        p->pvy = p->vy;
        p->pvz = p->vz;
        p->unk16 = 0;
    }
}
