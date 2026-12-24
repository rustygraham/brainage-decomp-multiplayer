typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

extern u32 DecumaWord_ISqrtU32(u32 x);
extern s32 _fge(float a, float b);

s16 DecumaWord_CalcCoarseDistance(s32 a, s32 b, u32 c, float d, u32 e) {
    s32 shift = 0;
    u32 maxV;
    u32 ub;
    u32 ua;
    s32 shift2;
    s32 i;
    u32 num;
    u32 eu = e;
    u32 du;

    while (_fge(d, 4294967296.0f) != 0) {
        d /= 4.0f;
        shift++;
    }
    du = (u32)d;
    if (a < 0) {
        a = -a;
    }
    if (b < 0) {
        b = -b;
    }
    ua = (u32)(a >> shift);
    ub = (u32)(b >> shift);
    c >>= shift;

    maxV = (ua > ub) ? ua : ub;
    shift2 = 0;
    while (maxV > 0xb504) {
        maxV >>= 2;
        shift2 += 2;
    }
    for (i = 0; i < shift2; i++) {
        if (du < eu) {
            eu >>= 2;
        } else {
            du >>= 2;
        }
    }
    while (((du > eu) ? du : eu) > 0xb504) {
        if (du > eu) {
            du >>= 2;
        } else {
            eu >>= 2;
        }
        shift2++;
    }

    ua >>= shift2;
    ub >>= shift2;
    num = ua * ua + ub * ub;
    du *= eu;
    c >>= shift2;
    if (c != 0) {
        num = DecumaWord_ISqrtU32(num);
        while (c > c + num) {
            c >>= 1;
            num >>= 1;
            du >>= 2;
        }
        num += c;
        while (num > 0xffff) {
            num >>= 1;
            du >>= 2;
        }
        num = num * num;
    }
    while (num > 0x3fffff) {
        num >>= 3;
        du >>= 3;
    }
    if (du != 0) {
        if (num >= du) {
            return 0;
        }
        return (s16)(1000 - (num * 1000) / du);
    }
    return 1000;
}
