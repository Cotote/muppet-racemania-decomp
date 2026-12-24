#include "common.h"
typedef struct {
    int px, py, pz;
    u8 pad00C[0x330 - 0xC];
    int x;                    /* 0x330 */
    int pad334;
    int y;                    /* 0x338 */
    int pad33C;
    int z;                    /* 0x340 */
    u8 pad344[0x444 - 0x344];
    short unk444;             /* 0x444 */
    u8 pad446[0x496 - 0x446];
    u16 unk496;               /* 0x496 */
    u8 pad498[0x4AC - 0x498];
    u8 hits;                  /* 0x4AC */
    u8 pad4AD[3];
    u8 unk4B0;                /* 0x4B0 */
    u8 pad4B1;
    u8 unk4B2;                /* 0x4B2 */
    u8 pad4B3[0x4C7 - 0x4B3];
    u8 out;                   /* 0x4C7 */
    u8 pad4C8[0x4D7 - 0x4C8];
    s8 team;                  /* 0x4D7 */
    u8 pad4D8[0x4DD - 0x4D8];
    u8 unk4DD;                /* 0x4DD */
    u8 pad4DE[0x4F9 - 0x4DE];
    s8 unk4F9;                /* 0x4F9 */
    u8 pad4FA[2];
    s8 unk4FC;                /* 0x4FC */
    u8 pad4FD[0x504 - 0x4FD];
} Player;
typedef struct {
    int x, y, z;
    int vy;
    int floor;
    int ceil;
    int active;
    int stick;
    short ang;
} Bomb;
extern Bomb gChicken;
extern u16 gTicks;
extern u8 *gRandomBytes;
extern int gCountdown;
extern short gNumRacers;
extern s8 D_800B0EBD;
extern Player gRacers[];
extern void PlaySoundAt(int, int, int, int, int, int, int);
extern void AddShadowQuad(int, int, int, int, int, int, int, int);
extern int ratan2(int, int);
extern void QueueVoiceJingle(int, int);
extern void SetRacerRumble(Player *, int);
extern void CatchChickenEffect(void);
extern void PlaceChicken(void);

void UpdateChicken(void) {
    short n, i, best;
    int d, bestd, dx, dy, dz, a;
    Player *p;

    if (gChicken.active) {
        n = gTicks;
        do {
            gChicken.vy += 0x60;
            gChicken.y += gChicken.vy;
        } while (--n > 0);
        if (gChicken.stick && gChicken.floor >= gChicken.y - 0x2000) {
            gChicken.y = gChicken.floor + 0x2000;
            gChicken.vy = 0;
        }
        if (gChicken.y + 0x2000 >= gChicken.ceil) {
            gChicken.y = gChicken.ceil - 0x2000;
            if (*gRandomBytes++ < 0x20) {
                gChicken.vy = -((*gRandomBytes++ >> 3) + 0x20) * 32;
                PlaySoundAt(0xB, 0x1600, 0xA0, gChicken.x, gChicken.y, gChicken.z, -1);
            } else {
                gChicken.vy = 0;
            }
        }
        AddShadowQuad(gChicken.x, gChicken.ceil, gChicken.z, gChicken.active, 8, 0x80, 0x80, 0);
    }
    best = -1;
    p = gRacers;
    for (i = 0; i < gNumRacers; i++, p++) {
        dx = (p->x - gChicken.x) >> 10;
        dy = (p->y - gChicken.y) >> 10;
        dz = (p->z - gChicken.z) >> 10;
        d = dx * dx + dy * dy + dz * dz;
        if (best == -1 || d < bestd) {
            bestd = d;
            best = i;
        }
    }
    if (best != -1) {
        p = &gRacers[best];
        a = ratan2((p->px - gChicken.x) >> 10, (p->pz - gChicken.z) >> 10) & 0xFFF;
        n = gTicks;
        do {
            int t = a - gChicken.ang;
            if (t > 0x800) t -= 0x1000;
            else if (t < -0x800) t += 0x1000;
            gChicken.ang = (gChicken.ang + (t /= 8)) & 0xFFF;
        } while (--n > 0);
        if (bestd < 0x100) {
            if (!p->out && !gCountdown && p->hits < D_800B0EBD) {
                p->hits++;
                p->unk4FC = 0xD;
                p->unk4B0 = 0;
                p->unk444 = 1;
                if (p->hits == D_800B0EBD) {
                    p->out = 1;
                    p->unk4F9 = -0x80;
                    p->unk496 |= 1;
                    gRacers[(p->team + 1) & 1].out = 1;
                    gRacers[(p->team + 1) & 1].unk496 |= 1;
                    gRacers[(p->team + 1) & 1].unk4F9 = -0x80;
                    QueueVoiceJingle(gRacers[(p->team + 1) & 1].unk4B2, 2);
                    QueueVoiceJingle(p->unk4B2, 3);
                } else {
                    int r = *gRandomBytes++;
                    if (r < 0x55) p->unk4DD |= 8;
                    else if (r < 0xAA) p->unk4DD |= 4;
                    else p->unk4DD |= 2;
                }
            }
            SetRacerRumble(p, 0xC8);
            PlaySoundAt(0x14, 0x1600, 0x80, gChicken.x, gChicken.y, gChicken.z, -1);
            PlaySoundAt(0xB, 0x1600, 0xA0, gChicken.x, gChicken.y, gChicken.z, -1);
            CatchChickenEffect();
            PlaceChicken();
            CatchChickenEffect();
        }
    }
}
