#include "names.h"
/* verify-rodata: 0x80023144 */
/* CheckPlayersReady: c is a short loaded through a (signed char) cast (gives the lbu+sll+sra pair). */
/* CheckPlayersReady - character/kart select update: copies the selections, lets each joined player confirm
 * (ConfirmCharacter) a choice it has unlocked, gives confirmed racers a random colour bit, and when everybody
 * is ready picks the next menu state from the game mode (D_800B0EA2); players backing out leave. */
typedef struct { signed char a, b; } Sel;
typedef struct { char pad[0x4DD]; unsigned char f4DD; char pad4DE[0x504 - 0x4DE]; } Player;
extern signed char D_800B07CB;
extern short D_800B0AF4;
extern short D_800B0F10;
extern Sel gMenuCursor[];
extern unsigned char D_800B07A4[];
extern unsigned char D_800B07A8[];
extern signed char D_800B0DCE[];
extern Player gRacers[];
extern signed char D_800B0794[];
extern signed char D_800B0798[];
extern unsigned short gModeFlags;
extern signed char D_800B0C18[];
extern unsigned char D_800AC6C0[];
extern unsigned char D_800B0B28[];
extern int gVehicleUnlocks[][2];
extern unsigned char *gRandomBytes;
extern short D_800B0EA2;
extern short gEvent;
extern int gCourse;
extern short D_800B07E8;
extern short D_800B07E6;
extern unsigned char D_800C1DE8;
extern signed char D_800E37DC;
extern short D_800B0BD0;
extern short D_800B0E78;
extern unsigned char D_800E0C00[];
extern short gMode;
extern unsigned char D_800E37D8[];
extern short D_800B0E8A;
extern unsigned char D_800E1B20[];
extern short D_800B0CE0;
short ConfirmCharacter(int);
void InitRaceGrid(void);
void GetMenuSize(void);
void StartFade(int, int);

void CheckPlayersReady(void) {
    signed char n;
    short i, j;
    int ok;
    short c;

    n = 0;
    D_800B0AF4 = -1;
    D_800B0F10 = -1;
    for (i = 0; i < D_800B07CB; i++) {
        D_800B07A4[i] = gMenuCursor[i].a;
        n += D_800B0DCE[i];
        D_800B07A8[i] = gMenuCursor[i].b;
        gRacers[i].f4DD = 0;
    }
    for (i = 0; i < D_800B07CB; i++) {
        if (D_800B0794[i] != 0) {
            if (ConfirmCharacter(i) == 0)
                continue;
            if (gModeFlags & 0x80) {
                D_800B0C18[i] = 8;
                ok = 1;
            } else {
                c = (signed char)D_800AC6C0[gMenuCursor[i].b];
                if (c != -1 && (ok = gVehicleUnlocks[D_800B0B28[i]][c / 32] & (1 << (c & 0x1F))) != 0) {
                    D_800B0C18[i] = c;
                    ok = 1;
                } else {
                    ok = 0;
                }
            }
            if (ok == 0)
                continue;
            if (D_800B0DCE[i] == 0) {
                n++;
                gRacers[i].f4DD |= 1 << (*gRandomBytes++ % 6);
            }
            D_800B0DCE[i] = 1;
            if (n != D_800B07CB)
                continue;
            switch (D_800B0EA2) {
            case 8:
                if (gModeFlags & 1)
                    D_800B0F10 = 2;
                else if (gModeFlags & 0x40)
                    D_800B0F10 = 20;
                else
                    D_800B0F10 = 1;
                break;
            case 10:
                if (gModeFlags & 1)
                    D_800B0F10 = 2;
                else if (gModeFlags & 4)
                    D_800B0F10 = 3;
                else if (gModeFlags & 0x40)
                    D_800B0F10 = 20;
                break;
            case 11:
                if (gModeFlags & 0x40)
                    D_800B0F10 = 20;
                else if (gModeFlags & 1)
                    D_800B0F10 = 2;
                else
                    D_800B0F10 = 1;
                break;
            case 12:
                if (gModeFlags & 0x40)
                    D_800B0F10 = 20;
                else
                    D_800B0F10 = 2;
                break;
            case 0:
            case 9:
                switch (gEvent) {
                case 0:
                case 1:
                    D_800B0F10 = 1;
                    if (gCourse == 0x1F)
                        gModeFlags = 8;
                    break;
                case 2:
                    if (D_800B07E8 != 0)
                        D_800B0F10 = 7;
                    else if (gModeFlags & 0x40)
                        D_800B0F10 = 20;
                    else
                        D_800B0F10 = 2;
                    break;
                case 3:
                    D_800B0F10 = 3;
                    break;
                }
                break;
            case 4:
            case 7:
                InitRaceGrid();
                if (gCourse != D_800C1DE8) {
                    D_800B0AF4 = D_800C1DE8;
                    break;
                }
                D_800E37DC = 0;
                D_800B0EA2 = 4;
                gMenuCursor[0].a = 0;
                for (j = 0; j < D_800B07CB; j++)
                    D_800B0DCE[j] = 0;
                D_800B07CB = 0;
                break;
            case 6:
                if (D_800B07E6 != 0)
                    D_800B0F10 = 11;
                break;
            }
        } else if (D_800B0798[i] != 0) {
            if (D_800B0DCE[i] != 0 || n == 0)
                n--;
            D_800B0DCE[i] = 0;
            if (n == -1)
                D_800B07CB = 0;
        }
    }
    if (D_800B07CB == 0) {
        if (D_800B0BD0 != 0)
            gMenuCursor[0].a = D_800E0C00[D_800B0E78];
        else if (gMode == 0)
            gMenuCursor[0].a = D_800E37D8[D_800B0EA2];
        else if (gMode == 0x10)
            gMenuCursor[0].a = D_800E1B20[D_800B0E8A];
        GetMenuSize();
    }
    if (D_800B0AF4 != -1 || D_800B0F10 != -1) {
        StartFade(0, 8);
        D_800B0CE0 = 1;
    }
}
