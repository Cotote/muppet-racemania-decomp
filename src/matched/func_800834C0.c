#include "common.h"
/* SortRacePositions - works out race positions: fills gRankKeys with (key, racer) pairs - progress
 * (mode 0, highest first) or finish time (mode 1, lowest first) - bubble-sorts them and writes each
 * racer's place (1..n) to its rank byte. */
typedef struct { int key; int idx; } Rank;
typedef struct {
    u8 pad0[0x388];
    int progress;       /* 0x388 */
    u8 pad38C[0xB4];
    short time;         /* 0x440 */
    u8 pad442[0x7C];
    u8 rank;            /* 0x4BE */
    u8 pad4BF[0x45];
} Racer;
extern Racer gRacers[];
extern Rank gRankKeys[];
extern short gNumRacers;
extern short gNumExtraRacers;

void SortRacePositions(short mode) {
    short i, j;

    for (i = 0; i < gNumRacers + gNumExtraRacers; i++) {
        gRankKeys[i].key = mode == 0 ? gRacers[i].progress : gRacers[i].time;
        gRankKeys[i].idx = i;
    }
    for (i = 0; i < gNumRacers + gNumExtraRacers - 1; i++) {
        for (j = 0; j < gNumRacers + gNumExtraRacers - 1; j++) {
            if ((mode == 0 && gRankKeys[j].key <= gRankKeys[j + 1].key) ||
                (mode == 1 && gRankKeys[j].key > gRankKeys[j + 1].key)) {
                int t;
                t = gRankKeys[j].key;
                gRankKeys[j].key = gRankKeys[j + 1].key;
                gRankKeys[j + 1].key = t;
                t = gRankKeys[j].idx;
                gRankKeys[j].idx = gRankKeys[j + 1].idx;
                gRankKeys[j + 1].idx = t;
            }
        }
    }
    for (i = 0; i < gNumRacers + gNumExtraRacers; i++)
        gRacers[gRankKeys[i].idx].rank = i + 1;
}
