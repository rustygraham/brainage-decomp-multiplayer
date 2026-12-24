typedef unsigned int u32;
typedef int s32;

extern int DecumaWord_BitLengthU32(u32 x);
extern int DecumaWord_HypotInitGuess(int x, int y);

int DecumaWord_HypotInt(int x, int y) {
    u32 sq;
    int shift;
    u32 r;
    if (x < 0) x = -x;
    if (y < 0) y = -y;
    if (x == 0) return y;
    if (y == 0) return x;
    shift = DecumaWord_BitLengthU32((x > y) ? x : y) - DecumaWord_BitLengthU32(0xb504) + 1;
    if (shift > 0) {
        x >>= shift;
        y >>= shift;
    }
    sq = x * x + y * y;
    r = DecumaWord_HypotInitGuess(x, y);
    r = (r + sq / r) / 2;
    if (shift > 0) {
        return (r + sq / r) << (shift - 1);
    } else {
        return (r + sq / r) / 2;
    }
}
