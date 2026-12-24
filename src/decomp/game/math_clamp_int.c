#include "utility_cluster.h"
int Math_ClampInt(int value, int low, int high) {
    if (low > high) Math_SwapInt(&low, &high);
    if (value < low) return low;
    if (value > high) return high;
    return value;
}
