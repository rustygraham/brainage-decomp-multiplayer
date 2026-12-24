#include "image_codec.h"
void Image_Decompress1bppTo4bpp(const ImageByte *compressed,ImageWord *output,int size) {
 ImageWord *buffer,*input,*cursor;int count;
 unsigned i;int bits,j,value,k,shift;
 count=size/16;buffer=AppHeap_AllocArray(count*4);input=buffer;cursor=output;
 Yaz0_Decompress(compressed,(ImageByte *)buffer);
 for(i=0;i<(unsigned)count;i++,input++) {
  bits=*input;
  for(j=0;j<4;j++,cursor++) {
   value=0;
   for(k=0,shift=0;k<8;k++,bits=(ImageWord)bits>>1){if(bits&1)value|=1u<<shift;shift+=4;}
   *cursor=value;
  }
 }
 AppHeap_FreeArray(buffer);DC_FlushRange(output,size);
}
