#include "yaz_compressor.h"
static inline void fill_skip(CompressionHalf *table,CompressionHalf value) {int i;for(i=0;i<256;i++)table[i]=value;}
void Yaz0_BuildSkipTable(const CompressionByte *pattern,int length) {int i;fill_skip(g_Yaz0SkipTable,(CompressionHalf)length);for(i=0;i<length;i++)g_Yaz0SkipTable[pattern[i]]=length-i-1;}
