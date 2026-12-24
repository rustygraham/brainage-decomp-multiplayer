#include "utility_cluster.h"
int Math_Remap(int value, int low, int high, int output_low, int output_high) {
    if (low != high) output_low += FX_DivS32((value - low) * (output_high - output_low), high - low);
    return output_low;
}
