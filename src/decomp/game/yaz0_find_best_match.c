#include "yaz_compressor.h"
void Yaz0_FindBestMatch(const CompressionByte *data,CompressionWord position,CompressionWord size,CompressionWord *match,CompressionWord *length) {
 CompressionWord limit=size-position;
 CompressionWord start,selected,best=3,found;
 const CompressionByte *pattern;
 if(position>0x1000)start=position-0x1000;else start=0;
 if(limit>0x111)limit=0x111;
 if(limit<3){*length=0;*match=0;return;}
 pattern=data+position;goto search;
found_match:
 if(best<limit) {do {if(data[start+found+best]!=data[position+best])break;best++;}while(best<limit);}
 if(best==limit){*match=start+found;*length=limit;return;}
 selected=start+found;best++;start+=found+1;
search:
 if(start<position){found=Yaz0_SearchPattern(pattern,best,data+start,position+best-start);if(found<position-start)goto found_match;}
 *match=selected;*length=best>3?best-1:0;
}
