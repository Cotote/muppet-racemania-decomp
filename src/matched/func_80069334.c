#include "common.h"
/* HitBase - a shot hits team `team`'s base/flag object: finds that team's entry, knocks the
 * shooter back, spawns explosion effects at the shot and at the base, hides the base's model parts and
 * tells the mode logic who scored. Returns 1 if an entry was hit. */
typedef struct { int x, y, z; } Vec3;
typedef struct { short first; u8 count; u8 team; } Base;
typedef struct { int x, y, z; u8 padC[0x20]; u8 owner; u8 pad2D; s8 live; u8 pad2F[0xD]; short ang; } Shot;
typedef struct { u8 pad[0x504]; } Car;
extern u8 *gRandomBytes;
extern short D_800B0F24;
extern int gCourse;
extern Car gRacers[];
extern Base D_800D7FB0[];
extern void HideTrackPart(int);
extern void ShowTrackPart(int);
extern void SetRacerRumble(Car *, int);
extern void SpawnParticle(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
extern void PlaySoundAt(int, int, int, int, int, int, int);
extern void GetObjectPos(short, Vec3 *);
extern void ScaleObject(int, int, int, int);

int HitBase(Shot *s, short team) {
    short i;
    short k;
    struct { Vec3 v; int pad; } pos;

    for (i = 0; i < D_800B0F24; i++) {
        if (gCourse == 4 && team == 1)
            continue;
        if (D_800D7FB0[i].team == team) {
            HideTrackPart(team);
            s->live = 0;
            SetRacerRumble(&gRacers[s->owner], 0x96);
            SpawnParticle(s->x, s->y, s->z, 0, 0, 0, 0, *gRandomBytes++ * 16, s->ang, 0x11, 0x80, 0x80, 0x80, 0x100,
                          0x100, 0x20);
            PlaySoundAt(0x14, 0x1600, 0x80, s->x, s->y, s->z, -1);
            if (D_800D7FB0[i].first != -1) {
                GetObjectPos(D_800D7FB0[i].first, &pos.v);
                SpawnParticle(pos.v.x << 5, pos.v.y << 5, pos.v.z << 5, 0, 0, 0, 0, *gRandomBytes++ * 16,
                              -s->ang & 0xFFF, 0x11, 0x80, 0x80, 0x80, 0x300, 0x300, 0x20);
                for (k = D_800D7FB0[i].first; k < D_800D7FB0[i].first + D_800D7FB0[i].count; k++)
                    ScaleObject(k, 0, 0, 0);
            }
            if (gCourse == 4 && team == 0) {
                HideTrackPart(1);
                return 1;
            }
            if (gCourse == 7 && team == 1) {
                ShowTrackPart(2);
                return 1;
            }
            return 1;
        }
    }
    return 0;
}
