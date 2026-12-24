/* verify-rodata: 0x8002290C */
#include "common.h"
typedef struct {
    u8 pad[0x444];
    short f444;               /* 0x444 */
    u8 pad446[0x468 - 0x446];
    u16 f468;                 /* 0x468 */
    u8 pad46A[0x48E - 0x46A];
    short f48E;               /* 0x48E */
    u8 pad490[0x4D7 - 0x490];
    s8 team;                  /* 0x4D7 */
    u8 pad4D8[0x4F1 - 0x4D8];
    s8 icon;                  /* 0x4F1 */
    u8 pad4F2[0x4F9 - 0x4F2];
    u8 f4F9;                  /* 0x4F9 */
    u8 pad4FA[2];
    s8 msg;                   /* 0x4FC */
} Player;
typedef struct { u8 pad[10]; u8 u, v, clut, on; u8 pad2[6]; } Icon;
char *txtHit, *txtHits, *txt1NewVehicle, *txtSpecialMove;
short D_800B0B4C, D_800B0C6A, D_800B0D60, D_800B0D8E;
s8 gSplitScreen;
extern short gSinTable[];
extern char *D_800AB424[];
extern Icon gCharacterIcons[];
extern char D_800B0690[];
extern char D_800B0694[];
extern s8 D_800B07F4;
extern u16 D_800B07F6;
extern short gMode;
extern int gFrameCount;
extern s8 D_800B0E95;
extern char gTextBuf[];
extern void sprintf(char *, char *, ...);
extern void strcpy_(char *, char *);
extern void strcat(char *, char *);
extern void DrawText(char *, int, int, int, int, int, int);
extern void DrawSpriteRotated(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
extern void DrawDirectionArrow(int, int, int);

void DrawPickupBanner(Player *p) {
    short y, x, mode, font;
    short show; int i;

    if (D_800B07F4 != -1) {
        if (gSplitScreen != 0) {
            y = 0xB4;
            if (p->team == 0) y = 0x3C;
        } else {
            y = 0x78;
        }
        if (p->team == D_800B0E95) {
            if ((short)D_800B07F6 < 0x5A && (short)((short)D_800B07F6 % 30) < 15)
                DrawText(txtSpecialMove, 0x100, y, 0, 1, 5, 0x60);
        } else if (p->icon != -1) {
            x = ((short)p->f468 << 10) / 300 - 0x100;
            if ((short)((short)p->f468 % 30) < 15)
                DrawText(txtSpecialMove, x, y, 0, 1, 7, 0x60);
            i = p->icon;
            if (gCharacterIcons[i].on) {
                DrawSpriteRotated(x - 0xA0, y, 0x18, 0x18, 0, 0, gCharacterIcons[i].u, gCharacterIcons[i].v, 0x2F, 0x2F, 0x80, 0x80, 0x80, gCharacterIcons[i].clut, 0, 0x60);
                DrawSpriteRotated(x + 0xA0, y, 0x18, 0x18, 0, 0, gCharacterIcons[i].u + 0x2F, gCharacterIcons[i].v, -0x2F, 0x2F, 0x80, 0x80, 0x80, gCharacterIcons[i].clut, 0, 0x60);
            }
        }
    }
    if (!(p->f4F9 & 0x7F)) {
        if (gSplitScreen != 0) {
            y = 0x94;
            if (p->team == 0) y = 0x1C;
        } else {
            y = 0x3C;
        }
        DrawDirectionArrow(y, p->f48E, p->team);
    }
    if (p->msg != -1) {
        if (gSplitScreen == 1) {
            y = 0xD0;
            if (p->team == 0) y = 0x58;
            mode = 0;
        } else {
            y = 0xB4;
            if (gMode == 2) y = 0xD2;
            mode = 1;
        }
        show = 1;
        switch (p->msg) {
        case 12:
            DrawSpriteRotated(0x100, y, 0x14, 0x14, 0, (gSinTable[(gFrameCount & 0x3F) << 6] / 128) & 0xFFF, 0x90, 0x90, 0x2F, 0x2F, 0x80, 0x80, 0x80, 9, 0, 0x60);
            show = 0;
            break;
        case 14:
            if (p->f444 == 1) strcpy_(gTextBuf, txt1NewVehicle);
            else sprintf(gTextBuf, D_800AB424[p->msg], p->f444);
            font = 7;
            if (p->f444 > 0) font = 5;
            break;
        case 10:
        case 11:
        case 13:
        case 15:
            sprintf(gTextBuf, p->f444 < 0 ? D_800B0690 : D_800B0694, p->f444);
            if (p->msg == 15) {
                int a = p->f444;
                if (a < 0) a = -a;
                strcat(gTextBuf, a >= 2 ? txtHits : txtHit);
            } else {
                strcat(gTextBuf, D_800AB424[p->msg]);
            }
            font = 7;
            if (p->f444 > 0) font = 5;
            break;
        default:
            strcpy_(gTextBuf, D_800AB424[p->msg]);
            font = 5;
            break;
        }
        if (show) DrawText(gTextBuf, 0x100, y, 0, mode, font, 0x60);
    }
}

void ToMinSec(int t) {
    int m;
    t /= 3;
    D_800B0B4C = t % 100;
    m = t / 6000;
    D_800B0D8E = m;
    D_800B0D60 = t / 100 - m * 60;
    D_800B0C6A = D_800B0B4C / 10;
}
