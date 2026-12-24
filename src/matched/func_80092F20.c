#include "names.h"
/* verify-rodata: 0x80023B60 */
typedef struct { char data[0x6C]; } Obj6C;
void HeapInit(void);
void memset(void *, int, int);
void LoadCharacter(int, short *, int *, int);
void LoadVehicle(int, short *, int *, int);
extern unsigned short D_800B0AE6;
extern unsigned short D_800B0AFC;
unsigned short D_800B0B38;
short D_800B0C88;
short D_800B0C8A;
short D_800B0D30;
extern unsigned short D_800B0F36;
extern int D_800B0F58;
unsigned short D_800B0F78;
extern int gCourse;
extern Obj6C gModelParts[];
extern unsigned char D_800C3048[];
extern unsigned char D_800D1573[];
extern int D_800D8D08[];
extern int D_800D8E90[];
extern int gModelGroups[];

void LoadBossAssets(int *count, int arg1) {
    short n;

    HeapInit();
    D_800B0C8A = 0;
    D_800B0AFC = D_800B0B38;
    D_800B0AE6 = D_800B0B38;
    D_800B0F36 = D_800B0F78;
    memset(&gModelParts[D_800B0C88], 0, (200 - D_800B0C88) * sizeof(Obj6C));
    for (n = D_800B0D30; n < 64; n++) {
        gModelGroups[n] = 0;
        D_800D8E90[n] = 0;
        D_800D8D08[n] = 0;
    }
    D_800C3048[0] = 0xFF;
    D_800C3048[1] = 0xFF;
    D_800C3048[2] = 0xFF;
    D_800C3048[3] = 0xFF;
    D_800C3048[4] = 0xFF;
    D_800C3048[5] = 0xFF;
    D_800C3048[6] = 0xFF;
    D_800C3048[7] = 0xFF;
    D_800C3048[8] = 0xFF;
    D_800D1573[0] = 0xFF;
    D_800D1573[1] = 0xFF;
    D_800D1573[5] = 0xFF;
    D_800D1573[2] = 0xFF;
    D_800D1573[3] = 0xFF;
    D_800D1573[4] = 0xFF;
    n = D_800B0D30;
    switch (gCourse) {
    case 5:
        LoadCharacter(0x20, &n, count, arg1);
        LoadVehicle(0x13, &n, count, arg1);
        break;
    case 19:
        LoadCharacter(0x21, &n, count, arg1);
        LoadVehicle(0x14, &n, count, arg1);
        break;
    case 20:
        LoadCharacter(0x22, &n, count, arg1);
        LoadCharacter(0x23, &n, count, arg1);
        LoadCharacter(0x24, &n, count, arg1);
        LoadVehicle(0x18, &n, count, arg1);
        break;
    case 13:
        LoadCharacter(0x25, &n, count, arg1);
        LoadCharacter(0x26, &n, count, arg1);
        LoadVehicle(0x15, &n, count, arg1);
        break;
    case 21:
        LoadCharacter(0x27, &n, count, arg1);
        LoadVehicle(0x16, &n, count, arg1);
        break;
    case 14:
        LoadCharacter(0x28, &n, count, arg1);
        LoadVehicle(0x17, &n, count, arg1);
        break;
    }
    if (*count > 200) {
        D_800B0F58 = 1;
    }
    D_800B0C8A = *count - D_800B0C88;
}
