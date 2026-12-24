/* verify-rodata: 0x800E4324 */
#include "memcard.h"
#include "libgpu.h"

void PlayMusicLooped(int);
int PickRandomMusic(void);
void SetSkyScroll(int, int);
void StartFade(int, int);
void WaitAndFlip(int);
void UpdateFade(void);
void DrawText(char *, int, int, int, int, int, int);
void DrawSpriteScaled(int, int, int, int, int, int, int, int, int, int, int, int, int, int);
void StopPads(void);
void StartPads(void);
void StopAllVoices(void);
void PauseMusic(void);
void PlaySound(int, int, int, int);
int VSync(int);
int sprintf(char *, char *, ...);
u16 GetTPage(int, int, int, int);
int DrawCardTitle(void *, void *);
void EndCard(void);
int GetCardState(int);
void CheckCard(int);
void ReadCardDir(int);
int FormatCard(int);
void InitCardSystem(void);
void LoadGame(void);
void SaveGame(void);
void ResetDrawMode(void);

extern char *txtPleaseWait, *txtSquareLoad, *txtCrossSave, *txtTriangleExit, *txt1BlockUsed, *txtBlocksUsed;
extern char *txtEmpty, *txtNotAMuppetRacemaniaSaveGame, *txtPressCrossToLoad, *txtPressCrossToSave,
    *txtPressCrossToOverwrite, *txtRequires1Block;
extern char *txtMemoryCardIsFull, *txtConfirmLoad, *txtConfirmSave, *txtConfirmOverwrite, *txtPressCrossToConfirm,
    *txtPressTriangleToExit;
extern char *txtGameLoaded, *txtFailedToLoad, *txtFailedToSave, *txtGameSaved, *txtLoading, *txtSaving;
extern char *txtMemoryCardIsUnformatted, *txtSquareFormat, *txtFormatMemoryCard, *txtAreYouSure, *txtNowFormatting,
    *txtFormattingComplete;
extern char *txtCheckingMemoryCard, *txtFailedToFormat, *txtPleaseInsertMemoryCard, *txtInMemoryCardSlot1,
    *txtMemoryCardSlot1, *txtNoMemoryCardDetected;
extern char *txtDoNotRemoveMemoryCard;
extern short gFadeR, gFadeB, gFadeG;
extern u8 gTextR, gTextG, gTextB;
extern short D_800B07D8, D_800B07DA;
extern int gTicks;
extern short gPadPrev, gPadHeld;
extern char *gWorkBuffer;
extern char *gDrawBuf;
extern char *gPrimPtr;
extern u8 gFadeDone;
extern char gTextBuf[];
typedef struct {
    u16 tpage, clut, x, y;
    short depth, f0A, f0C, f0E;
} TEXTURE;
extern TEXTURE gTextures[];
extern char D_800E4318[]; /* "%i %s" */
extern int gCardState;
extern char *gTitleBuf;
extern short gCardChanged;
extern s8 gAskToSave;
extern int D_800E90E4;
extern int gCardResult;
extern int D_800E90EC;
extern int gMenu[];
extern int D_800E9110;

#define CURSOR                gMenu[0] /* which save is picked */
#define MODE                  gMenu[1] /* 0 = asking, 1 = load, 2 = save */
#define TIMER                 gMenu[2]
#define POLY                  ((POLY_FT4 *)gPrimPtr)
#define TEXT(s, y, font, col) DrawText(s, 0x100, y, 0, font, col, 0x60)
#define COLOUR(r, g, b)       gTextR = r, gTextG = g, gTextB = b
#define BLIP()                PlaySound(0xF, 0x1800, 0x50, 0x50)
#define PRESSED(b)            ((gPadHeld & (b)) && !(gPadPrev & (b)))
#define CROSS                 0x4000
#define SQUARE                0x8000
#define TRIANGLE              0x1000
#define LEFT                  0x80
#define RIGHT                 0x20
#define getClut(x, y)         (((y) << 6) | (((x) >> 4) & 0x3F))

/* the memory card screen; returns 1 if a game was loaded */
int MemoryCardScreen(void) {
    RECT unused;
    int glow[16];
    int unused2[10];
    u8 frames[8];
    short state, checking;
    int shownFor, notOurs;
    short busy;
    int t, i, j, len, n, x, x0, blocks;
    short tries;
    int semi;
    short y, w, h;
    u8 warn; /* say "do not remove" */
    int *p;

    state = 0;
    checking = 0;
    shownFor = 0;
    notOurs = 0;
    PlayMusicLooped(PickRandomMusic());
    busy = 0;
    D_800B07DA = 0;
    D_800B07D8 = 0;
    D_800E90EC = 0;
    D_800E9110 = 0;
    D_800E90E4 = 0;
    gCardState = -1;
    gCardChanged = 0;
    gTitleBuf = gWorkBuffer;
    gCard = (CARD *)(gWorkBuffer + 0x2000);
    p = (int *)gCard;
    SetSkyScroll(0, -8);
    tries = 0;
    StartFade(0x80, 8);
    do {
        WaitAndFlip(1);
        UpdateFade();
        if (gFadeDone)
            tries++;
        TEXT(txtPleaseWait, 0xB4, 1, 7);
        ResetDrawMode();
    } while (gFadeDone == 0 || tries < 3);
    for (t = 0; t < sizeof(CARD) / 4; t++)
        p[t] = 0;
    gCardResult = 0;
    for (t = 15; t >= 0; t--)
        glow[t] = 0;
    for (t = 7; t >= 0; t--)
        gMenu[t] = 0;
    StopPads();
    InitCardSystem();
    VSync(0);
    CheckCard(0);
    VSync(0);
    CheckCard(0);
    VSync(0);
    GetCardState(0);
    VSync(0);
    VSync(0);
    VSync(0);
    StartPads();
    VSync(0);
    VSync(0);
    gTicks = 1;
    if (gAskToSave == 1) {
        CURSOR = 0;
        TIMER = 0;
        if (gCard->state[0] != 4)
            MODE = 2;
        else
            MODE = 1;
    }
    t = 32;
    do {
        WaitAndFlip(1);
        UpdateFade();
        if (TIMER < 2 && t > 14)
            state = GetCardState(0) + 1;
        switch (state) {
        case 0:
            TEXT(txtMemoryCardSlot1, 0xD2, 2, 4);
            CURSOR = 0;
            MODE = 0;
            TEXT(txtPleaseWait, 0xB4, 1, 7);
            break;
        case 1:
            switch (gCard->state[0]) {
            case 0:
            case 2:
                CheckCard(0);
                ReadCardDir(0);
                for (j = 15; j >= 0; j--)
                    glow[j] = 0;
                CURSOR = 0;
                state = 1;
                break;
            case 3:
                TEXT(txtMemoryCardSlot1, 0xD2, 2, 4);
                switch (MODE) {
                case 0:
                    if (gCard->gameFiles[0] == 0) {
                        COLOUR(0x68, 0x84, 0xDC);
                        TEXT(txtCrossSave, 0x6E, 0, 0);
                        COLOUR(0x10, 0xA4, 0x60);
                        TEXT(txtTriangleExit, 0x82, 0, 0);
                    } else {
                        COLOUR(0xDC, 0x60, 0xBC);
                        TEXT(txtSquareLoad, 0x64, 0, 0);
                        COLOUR(0x68, 0x84, 0xDC);
                        TEXT(txtCrossSave, 0x78, 0, 0);
                        COLOUR(0x10, 0xA4, 0x60);
                        TEXT(txtTriangleExit, 0x8C, 0, 0);
                    }
                    break;
                case 1:
                case 2:
                    if (gCard->header[0][CURSOR].magic[0] != 'E') {
                        len = DrawCardTitle(gCard->header[0][CURSOR].title, frames);
                        for (i = 0; i < len; i++)
                            ;
                        blocks = gCard->header[0][CURSOR].blocks;
                        if (blocks == 1) {
                            TEXT(txt1BlockUsed, 0x60, 2, 4);
                        } else if (blocks > 1) {
                            sprintf(gTextBuf, D_800E4318, blocks, txtBlocksUsed);
                            TEXT(gTextBuf, 0x60, 2, 4);
                        }
                    } else {
                        TEXT(txtEmpty, 0x1E, 0, 7);
                    }
                    DrawSpriteScaled(0, 0x12, 0x200, 0x18, 0xB, 0x4B, 1, 1, 0, 0, 0, 0xF, 4, 0);
                    y = 0x3C;
                    if (MODE == 1)
                        n = gCard->count[0];
                    else
                        n = gCard->count[0] + gCard->freeBlocks[0];
                    x = 0x100;
                    if (n > 0)
                        x = 0x100 - (n - 1) * 15;
                    semi = 0;
                    setPolyFT4(POLY);
                    setSemiTrans(POLY, semi);
                    setXY4(POLY, x + CURSOR * 30 - 26, y - 16, x + CURSOR * 30 + 26, y - 16, x + CURSOR * 30 - 26,
                           y + 16, x + CURSOR * 30 + 26, y + 16);
                    setRGB0(POLY, 0xA0, 0xA0, 0xA0);
                    if (gCard->header[0][CURSOR].magic[0] == 'E') {
                        setUV4(POLY, 0x40, 0, 0x4F, 0, 0x40, 0xF, 0x4F, 0xF);
                        setXY4(POLY, x + CURSOR * 30 - 26, y - 16, x + CURSOR * 30 + 26, y - 16, x + CURSOR * 30 - 26,
                               y + 16, x + CURSOR * 30 + 26, y + 16);
                        POLY->clut = gTextures[7].clut + 1;
                        POLY->tpage = gTextures[7].tpage;
                    } else {
                        POLY->clut = getClut(gCard->clutX, gCard->clutY + CURSOR);
                        setUV4(POLY, ((CURSOR & 4) >> 2) * 128, CURSOR % 4 * 16 + 0xA0,
                               (((CURSOR & 4) >> 2) * 128) + 15, CURSOR % 4 * 16 + 0xA0, ((CURSOR & 4) >> 2) * 128,
                               CURSOR % 4 * 16 + 0xAF, (((CURSOR & 4) >> 2) * 128) + 15, CURSOR % 4 * 16 + 0xAF);
                        if (CURSOR & 8)
                            POLY->tpage = GetTPage(0, 2, gCard->iconX + 0x40, gCard->iconY);
                        else
                            POLY->tpage = GetTPage(0, 2, gCard->iconX, gCard->iconY);
                    }
                    addPrim(gDrawBuf + 0x2C0, gPrimPtr);
                    gPrimPtr += sizeof(POLY_FT4);
                    w = 26;
                    h = 16;
                    for (i = 0; i < n; i++) {
                        if (i != CURSOR) {
                            semi = 0;
                            x0 = x - w / 2;
                            setPolyFT4(POLY);
                            setSemiTrans(POLY, semi);
                            setXYWH(POLY, x0, y - h / 2, w, h);
                            setRGB0(POLY, 0x60, 0x60, 0x60);
                            if (gCard->header[0][i].magic[0] == 'E') {
                                setUV4(POLY, 0x40, 0, 0x4F, 0, 0x40, 0xF, 0x4F, 0xF);
                                setXYWH(POLY, x0, y - h / 2, w, h);
                                POLY->clut = gTextures[7].clut + 1;
                                POLY->tpage = gTextures[7].tpage;
                            } else {
                                POLY->clut = getClut(gCard->clutX, gCard->clutY + i);
                                setUV4(POLY, ((i & 4) >> 2) * 128, i % 4 * 16 + 0xA0, (((i & 4) >> 2) * 128) + 15,
                                       i % 4 * 16 + 0xA0, ((i & 4) >> 2) * 128, i % 4 * 16 + 0xAF,
                                       (((i & 4) >> 2) * 128) + 15, i % 4 * 16 + 0xAF);
                                if (i & 8)
                                    POLY->tpage = GetTPage(0, 2, gCard->iconX + 0x40, gCard->iconY);
                                else
                                    POLY->tpage = GetTPage(0, 2, gCard->iconX, gCard->iconY);
                            }
                            addPrim(gDrawBuf + 0x2C0, gPrimPtr);
                            gPrimPtr += sizeof(POLY_FT4);
                        }
                        x += 30;
                    }
                    DrawSpriteScaled(0, 0x30, 0x200, 0x18, 0xB, 0x4B, 1, 1, 0, 0, 0, 0xF, 4, 0);
                    if (TIMER == 0) {
                        gCardResult = 0;
                        if (notOurs != 0) {
                            TEXT(txtNotAMuppetRacemaniaSaveGame, 0x78, 0, 7);
                            notOurs--;
                        } else if (MODE == 1) {
                            TEXT(txtPressCrossToLoad, 0xA0, 0, 4);
                        } else {
                            if (gCard->header[0][CURSOR].magic[0] == 'E')
                                TEXT(txtPressCrossToSave, 0xA0, 0, 4);
                            else
                                TEXT(txtPressCrossToOverwrite, 0xA0, 0, 4);
                            TEXT(txtRequires1Block, 0x8C, 2, 1);
                            if (gCard->freeBlocks[0] == 0)
                                TEXT(txtMemoryCardIsFull, 0x6E, 2, 7);
                        }
                    } else if (TIMER == 1) {
                        gCardResult = 0;
                        if (notOurs == 0) {
                            if (MODE == 1)
                                TEXT(txtConfirmLoad, 0x8C, 2, 1);
                            else if (gCard->header[0][CURSOR].magic[0] == 'E')
                                TEXT(txtConfirmSave, 0x8C, 2, 1);
                            else
                                TEXT(txtConfirmOverwrite, 0x8C, 2, 1);
                            TEXT(txtPressCrossToConfirm, 0xA0, 0, 4);
                        }
                    } else {
                        switch (gCardResult) {
                        case 1:
                            TEXT(txtGameLoaded, 0xB4, 1, 5);
                            shownFor++;
                            break;
                        case 2:
                            TEXT(txtFailedToLoad, 0xB4, 1, 7);
                            shownFor++;
                            break;
                        case 3:
                            TEXT(txtFailedToSave, 0xB4, 1, 7);
                            shownFor++;
                            break;
                        case 4:
                            TEXT(txtGameSaved, 0xB4, 1, 5);
                            shownFor++;
                            break;
                        default:
                            shownFor = 0;
                            if (MODE == 1)
                                TEXT(txtLoading, 0xB4, 1, 6);
                            else
                                TEXT(txtSaving, 0xB4, 1, 6);
                            TEXT(txtDoNotRemoveMemoryCard, 0x9D, 0, 7);
                            break;
                        }
                        if (gPadHeld != 0 && gPadPrev != 0 && t == 16 && shownFor > 10) {
                            t = 14;
                            BLIP();
                        }
                    }
                    if (TIMER < 2)
                        TEXT(txtPressTriangleToExit, 0xB4, 0, 4);
                    break;
                }
                break;
            case 4:
                TEXT(txtMemoryCardSlot1, 0xD2, 2, 4);
                if (t > 14) {
                    if (MODE == 0) {
                        COLOUR(0x68, 0x84, 0xDC);
                        TEXT(txtCrossSave, 0x6E, 0, 0);
                        COLOUR(0x10, 0xA4, 0x60);
                        TEXT(txtTriangleExit, 0x82, 0, 0);
                    }
                    if (TIMER == 0 && MODE != 0)
                        TEXT(txtMemoryCardIsUnformatted, 0x1E, 0, 7);
                    if (TIMER == 0 && MODE != 0) {
                        COLOUR(0xDC, 0x60, 0xBC);
                        TEXT(txtSquareFormat, 0x78, 0, 0);
                        COLOUR(0x10, 0xA4, 0x60);
                        TEXT(txtTriangleExit, 0x8C, 0, 0);
                        if (MODE == 1)
                            TEXT(txtFormatMemoryCard, 0x64, 2, 1);
                        else
                            TEXT(txtAreYouSure, 0x64, 2, 1);
                    }
                    if (TIMER != 0) {
                        warn = 0;
                        if (TIMER < 12) {
                            warn = 1;
                            TEXT(txtNowFormatting, 0xB4, 1, 6);
                        } else if (TIMER < 0x66) {
                            TEXT(txtFormattingComplete, 0xB4, 1, 5);
                        } else if (TIMER < 0x72) {
                            warn = 1;
                            TEXT(txtSaving, 0xB4, 1, 6);
                        } else if (TIMER < 0x800) {
                            TEXT(txtGameSaved, 0xB4, 1, 5);
                        } else {
                            TEXT(txtFailedToFormat, 0xB4, 1, 7);
                        }
                        if (warn)
                            TEXT(txtDoNotRemoveMemoryCard, 0x9D, 0, 7);
                    }
                }
                break;
            }
            break;
        case 2:
        case 3:
        default:
            notOurs = 0;
            COLOUR(0x10, 0xA4, 0x60);
            TEXT(txtTriangleExit, 0x78, 0, 0);
            CURSOR = 0;
            MODE = 0;
            TIMER = 0;
            gCardResult = 0;
            TEXT(txtNoMemoryCardDetected, 0x3C, 0, 7);
            TEXT(txtPleaseInsertMemoryCard, 0xAC, 2, 4);
            TEXT(txtInMemoryCardSlot1, 0xBC, 2, 4);
            break;
        case 4:
            if (checking == 0)
                checking = 1;
            notOurs = 0;
            CURSOR = 0;
            MODE = 0;
            gCardResult = 0;
            TEXT(txtCheckingMemoryCard, 0xB4, 1, 6);
            break;
        }
        if (checking != 0) {
            if (checking < 0) {
                checking--;
                if (checking < -50) {
                    CheckCard(0);
                    gCard->state[0] = 0;
                    if (gCard->state[0] == 0 || gCard->state[0] == 3) {
                        ReadCardDir(0);
                        for (j = 15; j >= 0; j--)
                            glow[j] = 0;
                        CURSOR = 0;
                        state = 1;
                    } else {
                        state = GetCardState(0) + 1;
                    }
                    checking = 0;
                }
            } else if (checking < 3) {
                checking++;
            } else {
                CheckCard(0);
                if (gCard->state[0] == 0 || gCard->state[0] == 3) {
                    ReadCardDir(0);
                    for (j = 15; j >= 0; j--)
                        glow[j] = 0;
                    CURSOR = 0;
                    state = 1;
                } else {
                    state = GetCardState(0) + 1;
                }
                checking = 0;
                VSync(0);
                VSync(0);
                VSync(0);
            }
        }
        if (t == 16)
            t = 18;
        if (t == 12)
            StartFade(0, 8);
        if (t == 8 && gFadeR != 0 && gFadeG != 0 && gFadeB != 0)
            t = 10;
        switch (state) {
        case 1:
            if (gCard->state[0] == 4) {
                if (PRESSED(TRIANGLE) && t > 16 && !busy) {
                    if (MODE > 0) {
                        notOurs = 0;
                        MODE = 0;
                        TIMER = 0;
                        gCardResult = 0;
                    } else {
                        t -= 2;
                    }
                    BLIP();
                } else if ((PRESSED(SQUARE) && MODE > 0) || (PRESSED(CROSS) && MODE == 0)) {
                    if (MODE < 2) {
                        CURSOR = 0;
                        MODE++;
                        BLIP();
                    } else if (TIMER == 0) {
                        TIMER = 1;
                    }
                    gPadPrev = gPadHeld;
                }
                if (TIMER > 0)
                    TIMER++;
                if (TIMER == 10) {
                    busy = 1;
                    if (FormatCard(0)) {
                        CheckCard(0);
                        if (GetCardState(0)) {
                            TIMER = 0x800;
                            gCard->state[0] = 4;
                        } else {
                            ReadCardDir(0);
                            for (j = 15; j >= 0; j--)
                                glow[j] = 0;
                            gCard->state[0] = 4;
                        }
                    } else {
                        TIMER = 0x800;
                    }
                }
                if (TIMER == 0x6E)
                    SaveGame();
                if (TIMER == 0xCC || TIMER == 0x83C) {
                    busy = 0;
                    if (t > 16)
                        t -= 2;
                    TIMER = 0;
                }
            } else {
                switch (MODE) {
                case 0:
                    if (PRESSED(TRIANGLE) && t > 16 && !busy) {
                        t -= 2;
                        BLIP();
                    } else if (PRESSED(CROSS)) {
                        CURSOR = 0;
                        TIMER = 0;
                        MODE = 2;
                        BLIP();
                    } else if (PRESSED(SQUARE) && gCard->gameFiles[0] != 0) {
                        CURSOR = 0;
                        TIMER = 0;
                        MODE = 1;
                        BLIP();
                    }
                    break;
                case 1:
                case 2:
                    if (TIMER < 2) {
                        if (notOurs == 0) {
                            if (PRESSED(LEFT) && CURSOR > 0) {
                                CURSOR--;
                                TIMER = 0;
                                BLIP();
                            }
                            if (PRESSED(RIGHT)) {
                                if (MODE == 1) {
                                    if (CURSOR < gCard->count[0] - 1) {
                                        CURSOR++;
                                        TIMER = 0;
                                        BLIP();
                                    }
                                } else if (CURSOR < gCard->count[0] + gCard->freeBlocks[0] - 1) {
                                    CURSOR++;
                                    TIMER = 0;
                                    BLIP();
                                }
                            }
                        }
                        for (j = 0; j < gCard->count[0] + gCard->freeBlocks[0]; j++) {
                            if (CURSOR == j) {
                                if (glow[j] < 10)
                                    glow[j] += 2;
                            } else if (glow[j] > 0) {
                                glow[j] -= 2;
                            }
                        }
                        if (PRESSED(CROSS)) {
                            if (MODE == 2 || gCard->isOurs[0][CURSOR] == 1) {
                                BLIP();
                                TIMER++;
                            } else if (MODE == 1) {
                                BLIP();
                                if (gCard->isOurs[0][CURSOR] != 1 && notOurs == 0)
                                    notOurs = 90;
                            }
                        }
                        if (PRESSED(TRIANGLE) && t > 16 && !busy) {
                            state = 1;
                            notOurs = 0;
                            MODE = 0;
                            TIMER = 0;
                            gCardResult = 0;
                            BLIP();
                        }
                    } else if (TIMER > 20) {
                        if (shownFor == 120 && t > 16)
                            t -= 2;
                    } else {
                        TIMER++;
                        if (TIMER == 10) {
                            gCardResult = 0;
                            if (MODE == 1)
                                LoadGame();
                            else
                                SaveGame();
                        }
                    }
                    break;
                }
            }
            break;
        case 2:
        case 3:
            if (PRESSED(TRIANGLE) && t > 16 && !busy) {
                t -= 2;
                BLIP();
            }
            break;
        }
        ResetDrawMode();
        t -= 2;
    } while (t >= 0);
    StopAllVoices();
    PauseMusic();
    StopPads();
    EndCard();
    StartPads();
    gAskToSave = 0;
    return gCardResult == 1;
}
