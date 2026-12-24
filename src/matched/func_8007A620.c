#include "common.h"
/* PlaySoundAt - plays a positional sound: volume from the distance to the nearest active camera
 * (each racer's camera object), on a fixed channel (PlayLoopSound) or a free one (PlaySound). */
typedef struct { int x, y, z; u8 pad[0x70 - 0xC]; } Obj70;
typedef struct { u8 pad[0x4F2]; s8 cam; u8 pad2[0x504 - 0x4F3]; } Racer;
extern Racer gRacers[];
extern Obj70 D_800C4F68[];
extern short gNumCameras;
extern int SquareRoot0(int);
extern void PlayLoopSound(int, int, int, int, int);
extern void PlaySound(int, int, int, int);

void PlaySoundAt(short snd, short pitch, short vol, int x, int y, int z, short chan) {
    short i;
    int best, d, dx, dy, dz;
    best = 0x7FFFFFFF;
    for (i = 0; i < gNumCameras; i++) {
        dx = (x - D_800C4F68[gRacers[i].cam].x) >> 10;
        dy = (y - D_800C4F68[gRacers[i].cam].y) >> 10;
        dz = (z - D_800C4F68[gRacers[i].cam].z) >> 10;
        d = dx * dx + dy * dy + dz * dz;
        if (d <= 0xFFFF && d < best)
            best = d;
    }
    if (best == 0x7FFFFFFF)
        return;
    best = SquareRoot0(best) << 5;
    d = 0x2000 - best;
    if (d <= 0)
        return;
    d = d * vol / 0x2000;
    if (d <= 0)
        return;
    if (chan != -1)
        PlayLoopSound(chan, snd, pitch, d, 0);
    else
        PlaySound(snd, pitch, d, d);
}
