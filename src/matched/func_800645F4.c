#include "names.h"
/* PlayWheelSound - wheel k surface sound: when the car is fast enough and wheel k hit a new surface (kind 0x40),
 * plays the sound for that surface type (0..3) and clears it; otherwise flags the first touch in D_800B0EC4.
 * Notes: snd = -1 set before the switch (no default) gives the target's case layout; the surface bytes are
 * 2-byte records (w[k].surf) so the address is c + k*2. */
typedef struct {
    char pad0[0x442];
    short speed;
    char pad444[0x496 - 0x444];
    unsigned short flags;
    char pad498[0x4CC - 0x498];
    signed char touched[4];
    struct { signed char surf, pad; } w[2];
    signed char kind[4];
} Car;
void FireProjectile(Car *, int);
signed char D_800B0EC4;

void PlayWheelSound(Car *c, short k) {
    short snd;

    if (c->speed >= 32) {
        if (c->kind[k] == 0x40) {
            snd = -1;
            switch (c->w[k].surf) {
            case 0:
                snd = 0x1D;
                break;
            case 1:
                snd = 0x280;
                break;
            case 2:
                snd = 0x588;
                break;
            case 3:
                snd = 0x78;
                break;
            }
            if (snd != -1) {
                FireProjectile(c, snd);
            }
            c->w[k].surf = -1;
            c->kind[k] = -1;
        } else if (c->touched[k] == 0 && !(c->flags & 1)) {
            D_800B0EC4 = k + 1;
        }
        c->touched[k] = 1;
    }
}
