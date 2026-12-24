#include "utility_cluster.h"
int Math_WrapInt(int value, int low, int high) {
    int span;
    if (low > high) Math_SwapInt(&low, &high);
    span = high + 1 - low;
    if (value < low) {
        value = -(value - high);
        value %= span;
        value = -value;
        value += high;
    } else if (value > high) {
        value -= low;
        value %= span;
        value += low;
    }
    return value;
}
