#include "names.h"
int IsLeftOfLine(int x0, int y0, int x1, int y1, int x2, int y2) {
    return (x0 - x1) * (y2 - y1) + (y0 - y1) * (x1 - x2) >= 0;
}
