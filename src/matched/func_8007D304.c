#include "common.h"
/* UpdateRumble - controller rumble for both players: works out which port to drive (multitap case),
 * the motor value from the racer's rumble strength/time, counts the rumble timers down, then advances
 * the random-byte stream pointer (wraps after 0x5DC bytes). */
typedef struct {
    u8 pad000[0x496];
    u16 flags;              /* 0x496 */
    u8 pad498[0x4B7 - 0x498];
    u8 str;                 /* 0x4B7 */
    u8 pad4B8[0x4EA - 0x4B8];
    s8 time;                /* 0x4EA */
    s8 len;                 /* 0x4EB */
    s8 small;               /* 0x4EC */
    u8 pad4ED[0x504 - 0x4ED];
} Racer;
extern Racer gRacers[];
extern u8 D_800C1DEF[];
extern short D_800B07E4, gNumCameras;
extern s8 D_800B07CC;
extern s8 D_800E0394[];
extern s8 D_800B0C5A[];
extern int gTicks;
extern u8 *gRandomBytes;
extern u8 D_8001FF28[];
extern void SetPadMotor(short, int);
extern void UpdateFade(void);

void UpdateRumble(void) {
    Racer *r;
    short i, port;
    short val;
    r = gRacers;
    for (i = 0; i < 2; i++, r++) {
        port = i;
        if (i == 0 && D_800B07E4 != 0 && D_800C1DEF[0] == 2 && D_800C1DEF[0x5A] != 0 && D_800C1DEF[0x5B] == 1 &&
            D_800C1DEF[0x4A] == D_800C1DEF[0x5B])
            port = 1;
        if (D_800E0394[port] != 0 || (D_800B07CC != 0 && D_800B0C5A[port] != 0)) {
            if (r->time != 0 && (i < gNumCameras || D_800B07CC != 0) && (!(r->flags & 1) || D_800B07CC != 0)) {
                val = (r->str * r->time / r->len) & 0xFE;
                if (r->small != 0)
                    val |= 1;
            } else {
                val = 0;
            }
        } else {
            val = 0;
        }
        SetPadMotor(port, val);
        if (r->time != 0) {
            r->time -= gTicks;
            if (r->time < 0)
                r->time = 0;
        }
        if (r->small != 0) {
            r->small -= gTicks;
            if (r->small < 0)
                r->small = 0;
        }
    }
    gRandomBytes++;
    if (gRandomBytes > D_8001FF28)
        gRandomBytes -= 0x5DC;
    UpdateFade();
}
