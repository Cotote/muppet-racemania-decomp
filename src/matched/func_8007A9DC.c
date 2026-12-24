#include "names.h"
/* verify-rodata: 0x800232A8 */
/* AnimateTextures - per-level texture animation: flips two random blink timers, scrolls the level's
 * animated texture strips (ScrollTexture) for the current track (gCourse), then steps the shared
 * animated texture frames (UploadSpriteFrame) and the track-specific light chasers. */
typedef struct { unsigned char a, b; } Blink;
typedef struct { unsigned char a; char pad[0x13]; } Rec20;
extern Blink D_800B07B0[];
extern Blink D_800B07B1[];
extern int gTicks;
extern unsigned char *gRandomBytes;
extern int gCourse;
extern int gFrameCount;
extern signed char D_800B0E01;
extern Rec20 D_800DD71B[];
extern short gMode;
extern unsigned char D_800C305A;
unsigned short D_800B07AC;
extern unsigned char D_800AC158[];
void ScrollTexture(int, int, int, int, int, int, int, int, int);
void UploadSpriteFrame(int, int, int);
void UpdateLevelObjects(void);

void AnimateTextures(void) {
    short i, k;

    for (i = 0; i < 2; i++) {
        D_800B07B1[i].a -= gTicks;
        if ((signed char)D_800B07B1[i].a <= 0) {
            D_800B07B1[i].a = (*gRandomBytes++ >> 4) + 7;
            D_800B07B0[i].a = (D_800B07B0[i].a + 1) & 1;
        }
    }
    switch (gCourse) {
    case 29:
        ScrollTexture(2, 0xE0, 0, 0x20, 0x40, 0, gFrameCount & 0x3F, 0, 0x40);
        break;
    case 31:
        ScrollTexture(5, 0xC0, 0, 0x40, 0x40, 0, gFrameCount & 0x3F, -0x40, 0);
        ScrollTexture(5, 0x40, 0xC0, 0x40, 0x40, 0, gFrameCount & 0x3F, 0, -0x40);
        break;
    case 14:
        ScrollTexture(5, 0, 0x40, 0x40, 0x40, 0, gFrameCount & 0x3F, 0, -0x40);
        break;
    case 5:
        ScrollTexture(5, 0x40, 0xC0, 0x40, 0x40, 0, 0x3F - (gFrameCount & 0xF) * 4, 0, -0x40);
        break;
    case 22:
        ScrollTexture(5, 0xC0, 0xC0, 0x40, 0x40, 0, gFrameCount & 0x3F, 0, -0x40);
        break;
    case 17:
        ScrollTexture(5, 0xC0, 0xC0, 0x40, 0x40, 0, gFrameCount & 0x3F, 0, -0x40);
        break;
    case 4:
        ScrollTexture(5, 0x40, 0x40, 8, 0x40, 0, gFrameCount & 0x3F, 0, -0x40);
        break;
    case 6:
        ScrollTexture(5, 0xC0, 0xC0, 0x40, 0x40, 0, 0x3F - (gFrameCount & 0x1F) * 2, 0, -0x40);
        break;
    case 19:
        ScrollTexture(5, 0xC0, 0xC0, 0x40, 0x40, 0, 0x3F - (gFrameCount & 0x1F) * 2, 0, -0x40);
        break;
    case 12:
        ScrollTexture(5, 0xC0, 0xC0, 0x40, 0x40, 0, 0x3F - (gFrameCount & 0x1F) * 2, 0, -0x40);
        ScrollTexture(5, 0x80, 0xC0, 0x40, 0x40, 0, 0x3F - (gFrameCount & 0x1F) * 2, 0, -0x40);
        break;
    case 25:
        ScrollTexture(5, 0xC0, 0xC0, 0x40, 0x40, 0, gFrameCount & 0x3F, 0, -0x40);
        ScrollTexture(5, 0x80, 0xC0, 0x40, 0x40, 0, gFrameCount & 0x3F, 0, -0x40);
        break;
    case 24:
        ScrollTexture(5, 0xC0, 0xC0, 0x40, 0x40, 0, gFrameCount & 0x3F, 0, -0x40);
        break;
    case 23:
        k = 0;
        for (i = 0; i < D_800B0E01; i++) {
            if (i >= 3 && i < 9)
                { ScrollTexture(5, k * 8 + 0xC0, 0xC0, 8, 0x40, 0, D_800DD71B[i].a & 0x3F, 0, -0x40); k++; }
        }
        ScrollTexture(5, 0x80, 0xC0, 4, 0x40, 0, (gFrameCount & 0x1FF) / 32 * 4, 0, -0x40);
        break;
    }
    UploadSpriteFrame(0xA, 0, (gFrameCount & 0x3F) / 4);
    UploadSpriteFrame(0xB, 0, gFrameCount % 54 / 2);
    if (gCourse == 3)
        UploadSpriteFrame(0xC, 0, (gFrameCount & 0x3F) / 8);
    else
        UploadSpriteFrame(0xC, 0, (gFrameCount & 0x3F) / 16);
    UploadSpriteFrame(0xD, 0, (gFrameCount & 0x3F) / 4);
    if (gCourse != 0x18) {
        if (gCourse == 0x1E) {
        if (gMode == 0xD) {
            if (D_800C305A == 0) {
                D_800B07AC = (D_800B07AC + 1) & 0xF;
                for (i = 0; i < 8; i++) {
                    k = (short)D_800B07AC / 2;
                    if (i == k || i == ((k + 4) & 7))
                        UploadSpriteFrame(i + 0x11, 0, 0);
                    else
                        UploadSpriteFrame(i + 0x11, 0, 1);
                }
            }
        } else if (gMode == 0xE) {
            if (D_800C305A == 0) {
                D_800B07AC = (D_800B07AC + 1) & 0x1F;
                for (i = 0; i < 8; i++) {
                    if (i == D_800AC158[(short)D_800B07AC / 2])
                        UploadSpriteFrame(i + 0x11, 0, 0);
                    else
                        UploadSpriteFrame(i + 0x11, 0, 1);
                }
            }
        }
        }
    } else {
        UploadSpriteFrame(0x28, 0, (gFrameCount & 0x1F) >> 1);
    }
    UploadSpriteFrame(0x19, 0, (gFrameCount & 0x1F) >> 1);
    UploadSpriteFrame(0x27, 0, (gFrameCount & 0x1F) >> 1);
    UpdateLevelObjects();
}
