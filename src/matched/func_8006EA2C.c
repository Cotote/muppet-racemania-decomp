#include "common.h"
/* CatchChickenEffect - explosion effect at gChicken: one big flash plus 5 debris particles whose offsets,
 * velocities, spin and size come from the random byte stream gRandomBytes. */
typedef struct { int x, y, z; } P3;
extern P3 gChicken;
extern u8 *gRandomBytes;
extern void SpawnParticle(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);

void CatchChickenEffect(void) {
    short i;
    u32 size;
    SpawnParticle(gChicken.x, gChicken.y, gChicken.z, 0, 0, 0, 0, *gRandomBytes++ << 4,
                  *gRandomBytes++ < 0x80 ? 0x40 : -0x40, 0x11, 0x80, 0x80, 0x80, 0x180, 0x180, 0x20);
    for (i = 0; i < 5; i++) {
        size = *gRandomBytes++;
        size >>= 2;
        SpawnParticle(gChicken.x + ((s8)*gRandomBytes++ << 5), gChicken.y + ((s8)*gRandomBytes++ << 5),
                      gChicken.z + ((s8)*gRandomBytes++ << 5), (s8)*gRandomBytes++ * 4, (s8)*gRandomBytes++ * 4,
                      (s8)*gRandomBytes++ * 4, 0, *gRandomBytes++ << 4, (s8)*gRandomBytes++ / 2, 9, 0x80, 0x80, 0x80,
                      size | 0x40, size | 0x40, 0x20);
    }
}
