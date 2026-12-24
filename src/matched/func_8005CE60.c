#include "names.h"
void memcpy(char *, char *, int);
void LoadFile(void *, void *);
void SetVolumes(short, short);
void func_800E4618(int);
void InitGraphics(void);
extern char D_800226F8[];
extern short gMusicLevels[];
extern short gSoundLevels[];
unsigned char D_800B0638;
int D_800B0FA0;
extern int gCourse;
extern signed char gMusicSetting;
extern signed char D_800E0391[];
extern char D_800E3DD8[];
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

void PlayMovie(int arg) {
    if (D_800B0638 != 0) {
        save_heap_top(D_800B0FA0);
    }
    LoadFile(D_800226F8, D_800E3DD8);
    SetVolumes(gMusicLevels[12], gSoundLevels[D_800E0391[0]]);
    func_800E4618(arg);
    SetVolumes(gMusicLevels[gMusicSetting], gSoundLevels[D_800E0391[0]]);
    InitGraphics();
    if (D_800B0638 != 0) {
        restore_heap_top(D_800B0FA0);
    }
}
