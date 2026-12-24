#include "common.h"
/* InitWeather - per-course weather/particle setup (rain 0x20 / snow 0x40 course flags): fills a
 * template and copies it into the 16 particle emitters. */
typedef struct {
    int pad00[5];
    short f14;          /* 0x14 */
    short pad16;
    short f18;          /* 0x18 */
    short pad1A;
    u8 f1C;             /* 0x1C */
    u8 pad1D;
    u8 f1E, f1F, f20, f21, f22;
    u8 pad23[6];
    u8 f29;             /* 0x29 */
    u8 pad2A[2];
} Part;
typedef struct { u8 pad[0xA]; u16 flags; } Course;
extern Course gCourseInfo[];
extern int gCourse;
extern u8 D_800B0ACA, D_800B0ECC;
extern Part gWeatherDrops[];

void InitWeather(void) {
    Part p;
    short i;
    u16 fl;
    fl = gCourseInfo[gCourse].flags;
    D_800B0ACA = 1;
    if (fl & 0x20) {
        p.f22 = 0x15;
        p.f18 = 0x20;
        p.f1E = 0x80;
        p.f1F = 0xC0;
        p.f20 = 0xF;
        p.f21 = 0xF;
        p.f1C = 0;
        p.f29 = 0xE;
    } else if (fl & 0x40) {
        p.f1F = 0x60;
        p.f20 = 0xF;
        p.f21 = 0xF;
        p.f22 = 0x15;
        p.f29 = 4;
        p.f1E = 0;
        p.f18 = 0x20;
        p.f1C = 1;
    } else {
        D_800B0ACA = 0;
    }
    if (D_800B0ACA != 0) {
        for (i = 0; i < 16; i++) {
            gWeatherDrops[i] = p;
            gWeatherDrops[i].f14 = -1;
        }
        D_800B0ECC = 0;
    }
}
