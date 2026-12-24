typedef unsigned int u32;
typedef int BOOL;

BOOL DecumaIso_IsValidUserDict(const u32 *p) {
    if (p != 0 && p[0] == 1 && p[2] == 2) {
        return 1;
    }
    return 0;
}
