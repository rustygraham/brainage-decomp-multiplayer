typedef unsigned int u32;
typedef int s32;

extern int DecumaIso_BitLengthU32(u32 x);
extern int DecumaIso_HypotInitGuess(int x, int y);

int DecumaIso_HypotInt(int x, int y) {
    u32 sq;
    int shift;
    u32 r;
    if (x < 0) x = -x;
    if (y < 0) y = -y;
    if (x == 0) return y;
    if (y == 0) return x;
    shift = DecumaIso_BitLengthU32((x > y) ? x : y) - DecumaIso_BitLengthU32(0xb504) + 1;
    if (shift > 0) {
        x >>= shift;
        y >>= shift;
    }
    sq = x * x + y * y;
    r = DecumaIso_HypotInitGuess(x, y);
    r = (r + sq / r) / 2;
    if (shift > 0) {
        return (r + sq / r) << (shift - 1);
    } else {
        return (r + sq / r) / 2;
    }
}
