#include "utility_cluster.h"
int Math_SignInt(int value) {
    if (value == 0) return 0;
    return value > 0 ? 1 : -1;
}
