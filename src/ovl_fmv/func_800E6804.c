#include "fmv.h"
int strlen(char *);

/* 1 if a file's name is the one we want (the disc adds ";1" to names) */
int iso_same_file(char *want, char *name, u8 len) {
    int n, i;
    char *a = want, *b = name;

    if (b[len - 2] == ';')
        len -= 2;
    n = strlen(a);
    if (n != len)
        return 0;
    for (i = 0; i < len; i++) {
        if (*a++ != *b++)
            return 0;
    }
    return 1;
}
