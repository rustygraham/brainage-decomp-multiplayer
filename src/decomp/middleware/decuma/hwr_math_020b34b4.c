typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s8 v[64];
} Tbl64;

extern const s8 data_020c84fc[];
extern const s16 data_020c8520[];
extern const Tbl64 data_020d2b14;

extern int DecumaWord_HypotInitGuess(int a, int b);
extern int DecumaWord_BitLengthU32(u32 x);

u32 DecumaWord_ISqrtU32(u32 x) {
    u32 i, res = 0, rem = 0;
    for (i = 0; i < 16; i++) {
        u32 trial;
        res <<= 1;
        rem = (rem << 2) + (x >> 30);
        trial = (res << 1) | 1;
        if (rem >= trial) {
            rem -= trial;
            res++;
        }
        x <<= 2;
    }
    return res;
}

int DecumaWord_BitLengthU32(u32 x) {
    int n = 0;
    u32 s = 16;
    while (x != 0) {
        u32 t = x >> s;
        if (t != 0) {
            n += s;
            x = t;
        }
        s >>= 1;
        x >>= 1;
        n++;
    }
    return n;
}

int DecumaWord_HypotInitGuess(int x, int y) {
    Tbl64 tbl = data_020d2b14;
    if (x < 0) x = -x;
    if (y < 0) y = -y;
    if (x == 0) return y;
    if (y == 0) return x;
    if (x == y) return (x * 91) >> 6;
    if (x > y) {
        int q = (y << 3) / x;
        q = tbl.v[q * q];
        return (x * x + y * y) / ((x * q) >> 6);
    } else {
        int q = (x << 3) / y;
        q = tbl.v[q * q];
        return (x * x + y * y) / ((y * q) >> 6);
    }
}
