/* verify-rodata: 0x800E3F84 */
#include "fmv.h"
extern HEAP *gHeap;
extern HEAP gMovieHeap;
extern char gTextBuf[];
extern char *gMovieNames[];
extern short gMovieLengths[];
void DInit(HEAP *, int);
int iso_init(HEAP *);
void iso_exit(void);
char *strcpy_(char *, char *);
char *strcat(char *, char *);
int ClearImage(RECT *, int, int, int);
void RunMovie(char *, short, short, short, short, short, int);

/* plays movie number N, then blanks a line round the edge of video memory */
void PlayMovie(int n) {
    RECT r;
    RECT unused;
    int y, noSkip;

    gHeap = &gMovieHeap;
    DInit(gHeap, 0x65000);
    noSkip = 0;
    iso_init(gHeap);
    strcpy_(gTextBuf, gMovieNames[n]);
    strcat(gTextBuf, ".str");
    y = n == 29 ? 24 : 0;
    if (n == 30 || n == 28 || n == 29)
        noSkip = 75;
    RunMovie(gTextBuf, gMovieLengths[n], 3, 0, y, 0, noSkip);
    r.x = 0;
    r.y = 0;
    r.w = 1023;
    r.h = 511;
    ClearImage(&r, 0, 0, 0);
    r.x = 0;
    r.y = 511;
    r.w = 1023;
    r.h = 1;
    ClearImage(&r, 0, 0, 0);
    r.x = 1023;
    r.y = 0;
    r.w = 1;
    r.h = 511;
    ClearImage(&r, 0, 0, 0);
    r.x = 1023;
    r.y = 511;
    r.w = 1;
    r.h = 1;
    ClearImage(&r, 0, 0, 0);
    iso_exit();
}
