#include "names.h"
void SetPadMotor(int, int);
void PlaySound(int, int, int, int);
void SetVolumes(short, short);
void ResumeMusic(void);
void VehicleSelectInput(short, short);
void MenuColumnInput(void);
void VolumeInput(short);
short MenuInput(short);
void DrawFrame(void);
void UpdateFade(void);
extern short gMusicLevels[];
extern short gSoundLevels[];
extern short D_800B063C[];
extern signed char D_800B07CD;
extern signed char D_800B07CE;
extern int D_800B07D0;
extern short D_800B07D8;
extern short D_800B07DA;
extern short D_800B0A74;
extern unsigned short gPadPrev[];
extern short D_800B0BD0;
extern short D_800B0C10;
extern short D_800B0CE0;
extern unsigned short gPadHeld[];
extern unsigned char D_800B0E18;
extern unsigned char gMenuCursor[][2];
extern unsigned char gFadeDone;
extern signed char gMusicSetting;
extern signed char D_800E0391;

void UpdateMenu(void) {
    short res;

    SetPadMotor(0, 0);
    SetPadMotor(1, 0);
    res = -1;
    if (gFadeDone != 0 || D_800B0CE0 == 0) {
        if (D_800B07CE != 0) {
            VehicleSelectInput(0, 0);
            MenuColumnInput();
        } else if (D_800B07CD != 0) {
            VehicleSelectInput(D_800B0C10, D_800B0C10);
            VolumeInput(D_800B0C10);
        } else {
            VehicleSelectInput(D_800B0C10, D_800B0C10);
            res = MenuInput(D_800B0C10);
        }
    }
    UpdateFade();
    D_800B0A74 = 0x1000 - (D_800B07D8 << 10) / 60;
    DrawFrame();
    if (res != 1) {
        if (D_800B0CE0 == 0 && gFadeDone != 0 && (gPadHeld[D_800B0C10] & 8) &&
            !(gPadPrev[D_800B0C10] & 8) && D_800B063C[D_800B0C10] != 3) {
            PlaySound(15, 0x1800, 0x60, 0x60);
            goto reset;
        }
    } else {
reset:
        D_800B0BD0 = 0;
        D_800B07DA = 0;
        D_800B07CE = 0;
        if (D_800B07CD != 0) {
            SetVolumes(gMusicLevels[gMusicSetting], gSoundLevels[D_800E0391]);
            D_800B0E18 = gMenuCursor[D_800B0C10][0];
            D_800B07CD = 0;
        }
        D_800B07D0 = 0;
        ResumeMusic();
    }
}
