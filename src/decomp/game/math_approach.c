#include "utility_cluster.h"
int Math_Approach(int current, int target, int step) {
    if (step < 0) {
        step = Math_MaxInt(Math_AbsInt(target - current) / -step, 1);
    }
    if (current != target) {
        if (current > target) current = Math_MaxInt(target, current - step);
        else current = Math_MinInt(target, current + step);
    }
    return current;
}
