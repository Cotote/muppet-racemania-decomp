#include "memcard.h"
void StartPads(void);
void StopPads(void);
void EndCard(void);
void CheckCard(int);
int GetCardState(int);
int ReadCardDir(int);
void InitCardSystem(void);
void LoadGame(void);
extern char *gWorkBuffer;
extern int gCardState;
extern short gCardChanged;
extern int D_800E90E4, gCardResult, D_800E90EC, D_800E9110;
extern int gMenu[8];

/* called once when the game starts: loads the first save file it finds */
void AutoLoadGame(void) {
    int i;
    int *p;

    D_800E90EC = 0;
    D_800E9110 = 0;
    D_800E90E4 = 0;
    gCardResult = 0;
    for (i = 0; i < 8; i++)
        gMenu[i] = 0;
    gCardChanged = 0;
    gCardState = -1;
    gCard = (CARD *)(gWorkBuffer + 0x20000);
    p = (int *)gCard;
    for (i = 0; i < sizeof(CARD) / 4; i++)
        *p++ = 0;
    gMenu[0] = 0;
    gCardResult = 0;
    for (i = 0; i < 8; i++)
        gMenu[i] = 0;
    StopPads();
    InitCardSystem();
    CheckCard(0);
    CheckCard(0);
    GetCardState(0);
    StartPads();
    if (gCard->state[0] == 0 || gCard->state[0] == 3) {
        ReadCardDir(0);
        for (i = 0; i < 15; i++) {
            if (gCard->isOurs[0][i] == 1) {
                gMenu[0] = i;
                gMenu[1] = i;
                LoadGame();
                i = 16;
            }
        }
    }
    StopPads();
    EndCard();
    StartPads();
}
