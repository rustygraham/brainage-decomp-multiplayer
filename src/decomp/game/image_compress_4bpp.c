#include "image_codec.h"
int Image_Compress4bppTo1bpp(const ImageWord *input,ImageByte *output,int size,int maximum) {
 int original_size=size;const ImageWord *cursor=input;ImageWord *buffer=AppHeap_AllocArray((size/16)*4),*destination=buffer;
 int i,shift,value,j,bits,k;int result;
 size/=16;
 for(i=0;i<size;i++,destination++) {
  shift=0;value=0;
  for(j=0;j<4;j++,cursor++) {
   bits=*cursor;
   for(k=0;k<8;){k++;if(bits&15)value|=1u<<shift;bits=(ImageWord)bits>>4;shift++;}
  }
  *destination=value;
 }
 result=Yaz0_Compress(output,(const ImageByte *)buffer,original_size/4);
 if(maximum!=0 && result>maximum) {
  for(i=0;i<size;i++){buffer[i]&=0xaaaaaaaa;buffer[i]|=buffer[i]>>1;}
  result=Yaz0_Compress(output,(const ImageByte *)buffer,original_size/4);
  if(result>maximum) {
   for(i=0;i<size;i++){buffer[i]&=0xff00ff00;buffer[i]|=buffer[i]>>8;}
   result=Yaz0_Compress(output,(const ImageByte *)buffer,original_size/4);
  }
 }
 AppHeap_FreeArray(buffer);return result;
}
