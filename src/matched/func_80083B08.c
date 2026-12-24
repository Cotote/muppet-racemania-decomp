/* verify-rodata: 0x80023318 */
#include "common.h"
/* LoadSceneModels - builds the list of (model, count, first) texture/model groups needed by the current scene
 * (gCourse) and loads each: model header via ShowTrackPart, then every texture page via ScaleObject. */
typedef struct { short first; u8 count; u8 model; } Group;
extern int gCourse;
extern short D_800B0F24;
extern Group D_800D7FB0[];
extern void ShowTrackPart(int);
extern void ScaleObject(int, int, int, int);
extern void HideTrackPart(int);

#define ADD(m, c, f) { D_800D7FB0[D_800B0F24].model = m; D_800D7FB0[D_800B0F24].first = f; D_800D7FB0[D_800B0F24].count = c; D_800B0F24++; }

void LoadSceneModels(void) {
    short i, j;

    D_800B0F24 = 0;
    switch (gCourse) {
    case 6:
        ADD(2, 3, 5);
        ADD(3, 1, 8);
        ADD(4, 1, 9);
        ADD(5, 1, 10);
        ADD(6, 1, 11);
        ADD(7, 1, 12);
        ADD(8, 1, 13);
        break;
    case 1:
        for (i = 0; i < 13; i++)
            { D_800D7FB0[i].model = i; D_800D7FB0[i].first = i + 1; D_800D7FB0[i].count = 1; D_800B0F24++; }
        break;
    case 7:
        for (i = 0; i < 2; i++)
            { D_800D7FB0[i].model = i; D_800D7FB0[i].first = i + 1; D_800D7FB0[i].count = 1; D_800B0F24++; }
        break;
    case 23:
        for (i = 0; i < 1; i++)
            { D_800D7FB0[i].model = i + 9; D_800D7FB0[i].count = 1; D_800D7FB0[i].first = i + 0x72; D_800B0F24++; }
        break;
    case 20:
        for (i = 0; i < 1; i++)
            { D_800D7FB0[i].model = i; D_800D7FB0[i].count = 1; D_800D7FB0[i].first = i + 1; D_800B0F24++; }
        break;
    case 17:
        for (i = 0; i < 2; i++)
            { D_800D7FB0[i].model = i; D_800D7FB0[i].first = i + 1; D_800D7FB0[i].count = 1; D_800B0F24++; }
        break;
    case 15:
        for (i = 0; i < 4; i++)
            { D_800D7FB0[i].model = i; D_800D7FB0[i].count = 1; D_800D7FB0[i].first = i + 7; D_800B0F24++; }
        break;
    case 13:
        for (i = 0; i < 2; i++)
            { D_800D7FB0[i].model = i; D_800D7FB0[i].count = 2; D_800D7FB0[i].first = i * 2 + 1; D_800B0F24++; }
        break;
    case 2:
        for (i = 0; i < 10; i++)
            { D_800D7FB0[i].model = i; D_800D7FB0[i].first = i + 1; D_800D7FB0[i].count = 1; D_800B0F24++; }
        break;
    case 9:
        ADD(1, 3, 1);
        ADD(2, 3, 4);
        ADD(3, 2, 7);
        ADD(4, 2, 9);
        break;
    case 4:
        ADD(0, 2, 1);
        D_800D7FB0[D_800B0F24].model = 1;
        D_800D7FB0[D_800B0F24].first = -1;
        D_800B0F24++;
        for (i = 0; i < 15; i++)
            { D_800D7FB0[D_800B0F24].model = i + 2; D_800D7FB0[D_800B0F24].first = i + 4; D_800D7FB0[D_800B0F24].count = 1; D_800B0F24++; }
        break;
    }
    for (i = 0; i < D_800B0F24; i++) {
        ShowTrackPart(D_800D7FB0[i].model);
        for (j = D_800D7FB0[i].first; j < D_800D7FB0[i].first + D_800D7FB0[i].count; j++)
            ScaleObject(j, 0x1000, 0x1000, 0x1000);
    }
    if (gCourse == 7)
        HideTrackPart(2);
}
