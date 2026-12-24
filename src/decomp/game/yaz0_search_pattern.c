#include "yaz_compressor.h"
int Yaz0_SearchPattern(const CompressionByte *pattern,int length,const CompressionByte *text,int available) {
 int i,j; CompressionByte value,last;
 if(length>available) return available;
 Yaz0_BuildSkipTable(pattern,length); i=length-1; last=pattern[i];
again: value=text[i]; if(last!=value) {i+=g_Yaz0SkipTable[value];goto again;}
 j=length-2; i--; goto check;
different: {int skip=length-j;if(skip<=g_Yaz0SkipTable[value])skip=g_Yaz0SkipTable[value];i+=skip;goto again;}
body: value=text[i];if(value!=pattern[j])goto different;i--;j--;
check: if(j>=0)goto body;return i+1;
}
