#include "names.h"
void DrawSceneryModel(int, int, int, int);

void CountPacketPolys(int a) {
    DrawSceneryModel(a, -1, -1, -1);
}

void func_8003BE94(void) {
}

void func_8003BE9C(void) {
}

/* counts the polygons in a 0-terminated packet list */
int CountListPolys(unsigned char *p) {
    int n = 0;

    while (p[3] != 0) {
        switch (p[3] & 0x7C) {
        case 0x34:
            p += 0x24;
            n++;
            break;
        case 0x3C:
            p += 0x30;
            n++;
            break;
        }
    }
    return n;
}

/* returns the address just past the end of a packet list */
unsigned char *SkipPacketList(unsigned char *p) {
    while (p[3] != 0) {
        switch (p[3] & 0x7C) {
        case 0x34:
            p += 0x24;
            break;
        case 0x3C:
            p += 0x30;
            break;
        }
    }
    return p + 4;
}
