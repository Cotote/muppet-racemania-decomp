#include "names.h"
/* UpdateVisibleItems - updates the set of visible items for view gViewIndex: merges the sorted new list
 * (cur, n entries) with the old one (old, *pn entries); items that left free their slot buffer
 * (func_80019F6C per used entry), new items get a buffer (HeapAlloc); old = items with a buffer.
 * Notes: the slot address is int maths (D * 4 + (int)q, then += 6); two empty functions follow. */
/* header in front of every heap block; size counts shorts and includes the header */
typedef struct { short used, size, pad[2]; } HeapBlock;
typedef struct {
    char pad0[0x18];
    unsigned short *slot[2];
    short f20;
    char pad22[4];
    char flag[2];
} Q;
typedef struct {
    char pad0[0x10];
    Q *q;
} Item;
extern signed char gViewIndex;
extern int D_800B0D3C;
extern int D_800B0D54;
extern short *D_800B0E2C;
void func_80019F6C(int, int, int, short **);
void HeapAlloc(int, unsigned short **);

void UpdateVisibleItems(int n, int *pn, Item **cur, Item **old) {
    Item *lst[2][256];
    int i, j, k, na, nr, cnt; short v;
    unsigned short *s;
    unsigned short **sp;
    Q *q;
    HeapBlock *h;

    nr = 0;
    j = 0;
    i = 0;
    na = 0;
    while (j < *pn || i < n) {
        if (j == *pn) {
            for (k = i; k < n; k++)
                lst[0][na++] = cur[k];
            i = n;
        } else if (i == n) {
            for (k = j; k < *pn; k++)
                lst[1][nr++] = old[k];
            j = *pn;
        } else if ((unsigned)old[j] < (unsigned)cur[i]) {
            lst[1][nr] = old[j];
            j++;
            nr++;
        } else if ((unsigned)cur[i] < (unsigned)old[j]) {
            lst[0][na] = cur[i];
            i++;
            na++;
        } else {
            j++;
            i++;
        }
    }
    for (k = 0; k < nr; k++) {
        q = lst[1][k]->q;
        sp = (unsigned short **)(gViewIndex * 4 + (int)q);
        sp += 6;
        if (*sp != 0) {
            h = (HeapBlock *)*sp - 1;
            h->used = 0;
            s = (unsigned short *)(h + 1);
            for (cnt = (h->size - 4) >> 1; cnt > 0; cnt--, s += 2) {
                if (*(int *)s & 0x7FFF7FFF) {
                    v = s[0] & 0x7FFF;
                    if (v != 0) {
                        func_80019F6C(v, D_800B0D3C, D_800B0D54, &D_800B0E2C);
                        *D_800B0E2C++ = v;
                    }
                    v = s[1] & 0x7FFF;
                    if (v != 0) {
                        func_80019F6C(v, D_800B0D3C, D_800B0D54, &D_800B0E2C);
                        *D_800B0E2C++ = v;
                    }
                }
            }
            *sp = 0;
        }
    }
    for (k = 0; k < na; k++) {
        q = lst[0][k]->q;
        q->flag[gViewIndex] = 0;
        HeapAlloc(q->f20, &q->slot[gViewIndex]);
    }
    na = 0;
    for (k = 0; k < n; k++) {
        q = cur[k]->q;
        if (q->slot[gViewIndex] != 0)
            old[na++] = cur[k];
    }
    *pn = na;
}

void func_8002975C(void) {
}

void func_80029764(void) {
}
