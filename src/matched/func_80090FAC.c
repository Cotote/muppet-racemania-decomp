#include "common.h"
/* AiDrive - AI driving for kart `k`: counts down its mode timer and switches between following
 * the track path (mode bit 8, random 5-11 s; AiFollowPath forwards/backwards) and chasing its target
 * racer (bit 0x10 -> 9); otherwise steers at racer f4DC (AiSteer) and now and then adds a random
 * extra button.
 * GetDemoPad - random extra buttons for a kart with f4C7 set: 0x8000 1 in 16, flips its path
 * direction 255 in 256 frames, then 0x80 (forward) or 0x20. */
typedef struct {
    u8 pad0[0x330];
    int x;                   /* 0x330 */
    int pad334;
    int y;                   /* 0x338 */
    int pad33C;
    int z;                   /* 0x340 */
    u8 pad344[0xA4];
    int tx, ty, tz;          /* 0x3E8 */
    u8 pad3F4[0xA2];
    u16 mode;                /* 0x496 */
    short seg, pos;          /* 0x498 */
    u8 pad49C[6];
    u16 timer;               /* 0x4A2 */
    u8 pad4A4[0x23];
    u8 f4C7;
    u8 pad4C8[0xE];
    s8 f4D6;
    u8 pad4D7[5];
    s8 target;               /* 0x4DC */
    u8 pad4DD[2];
    s8 back;                 /* 0x4DF */
    u8 pad4E0[0x21];
    s8 f501;
    u8 pad502[2];
} Kart;                      /* 0x504 */
extern int gCountdown;
extern int gTicks;
extern u8 *gRandomBytes;
extern Kart gRacers[];
extern int rand(void);
extern int AiSteer(void *, int, int, int, int);
extern short AiFollowPath(Kart *, short);

short AiDrive(Kart *k) {
    short ret;
    short r;
    u16 m;

    if (gCountdown == 0) {
        k->timer -= gTicks;
        if ((short)k->timer <= 0) {
            m = k->mode;
            k->timer = 0;
            if (m & 8) {
                if (k->f501 != 0) {
                    k->mode = (m & 6) | 0x11;
                    k->timer = (rand() / 5462 + 5) * 60;
                } else if (rand() < 0x20) {
                    k->back = (k->back + 1) & 1;
                }
            } else {
                goto chase;
            }
        } else if (((m = k->mode) & 0x10) && k->f501 == 0) {
        chase:
            k->mode = (m & 6) | 9;
            k->timer = (rand() / 5462 + 5) * 60;
            k->back = *gRandomBytes++ >> 7;
        }
    }
    if ((k->mode & 8) && k->seg != -1)
        return AiFollowPath(k, k->back);
    ret = 0;
    if (k->f4D6 != 0)
        return 0;
    if (k->target != -1) {
        k->tx = gRacers[k->target].x >> 5;
        k->ty = gRacers[k->target].y >> 5;
        k->tz = gRacers[k->target].z >> 5;
        ret = AiSteer(k, k->tx, k->ty, k->tz, -1);
    }
    r = 0;
    if ((short)(rand() / 128) < 8) {
        if (rand() < 0x4000)
            r |= 0x400;
        else
            r |= 0x100;
    }
    return r | ret;
}

short GetDemoPad(Kart *k) {
    short r = 0;

    if (k->f4C7 != 0) {
        r = (*gRandomBytes++ < 16) ? 0x8000 : 0;
        if (*gRandomBytes++ == 0)
            k->back = (k->back + 1) & 1;
        if (k->back < 2)
            r |= 0x80;
        else
            r |= 0x20;
    }
    return r;
}
