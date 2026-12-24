#include "names.h"
void memcpy(char *, char *, int);
int LoadTrack(int);
void InitDisplay(void);
int func_800E63C8(void);
int D_800B0FA0;
extern int gCourse;
extern char gHeapArea[];

static inline void save_heap_top(int n) {
    int lim = 0xCB000;

    if (gCourse == 10) {
        lim = 0x8B000;
    }
    memcpy(lim - n + gHeapArea, gHeapArea, n);
}

static inline void restore_heap_top(int n) {
    int lim = 0xCB000;

    if (gCourse == 10) {
        lim = 0x8B000;
    }
    memcpy(gHeapArea, lim - n + gHeapArea, n);
}

int RunMemoryCardScreen(void) {
    short ok;
    int r;

    save_heap_top(D_800B0FA0);
    ok = LoadTrack(gCourse);
    InitDisplay();
    if (ok) {
        r = func_800E63C8();
        restore_heap_top(D_800B0FA0);
    } else {
        r = 0;
    }
    return r;
}
