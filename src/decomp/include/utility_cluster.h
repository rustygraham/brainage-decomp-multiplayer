/* Inferred signatures for observed ARM9 utility operations. */
#ifndef BRAINAGE_UTILITY_CLUSTER_H
#define BRAINAGE_UTILITY_CLUSTER_H
extern void SpritePanel_Destroy(void *);
extern void SpritePanel_Construct(void *);
extern int FX_DivS32(int, int);
void *SpriteGroup_Destroy(void *);
void *SpriteGroup_Construct(void *);
unsigned int Str_Length(const signed char *);
int Math_Approach(int, int, int);
unsigned short Util_SwapU16(int);
int Math_Remap(int, int, int, int, int);
void Math_SwapInt(int *, int *);
int Math_WrapInt(int, int, int);
int Math_InRange(int, int, int);
int Math_ClampInt(int, int, int);
int Math_MinInt(int, int);
int Math_MaxInt(int, int);
int Math_SignInt(int);
int Math_AbsInt(int);
#endif
