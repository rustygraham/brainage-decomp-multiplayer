typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

extern s32 DecumaIso_ApproxSqrtOneMinusX(float a, s32 b);
extern s32 DecumaIso_HypotInt(s32 a, s32 b);

void DecumaIso_CalcFineDistance(u16 *out, s32 a1, s32 a2, s32 a3, float a4, u32 a5) {
    float num, den;
    a1 = DecumaIso_HypotInt(a1, a2);
    a1 += a3;
    num = (float)a1 * (float)a1;
    den = a4;
    den *= (float)a5;
    if (0.0f == den) {
        *out = 1000;
        return;
    }
    *out = (u16)DecumaIso_ApproxSqrtOneMinusX(num / den, 1000);
}
