#include "fmv.h"
int strlen(char *);

/* 1 if a folder's name is the one we want */
int iso_same_folder(char *want, char *name, u8 len) {
    int n;
    int i;
    char *a = want, *b = name;

    n = strlen((char *)want);
    if (n != len)
        return 0;
    for (i = 0; i < n; i++) {
        if (*a++ != *b++)
            return 0;
    }
    return 1;
}
