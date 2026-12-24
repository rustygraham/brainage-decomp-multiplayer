#include "yaz_compressor.h"
void Yaz0_Decompress(const CompressionByte *input,CompressionByte *output) {
 int i,source,read,position,length,size,value;
 CompressionByte mask,control;
 size=(input[4]<<24)|(input[5]<<16)|(input[6]<<8)|input[7];mask=0;position=0;read=16;
 while(position<size) {
  if(mask==0){control=input[read++];mask=0x80;}
  if(control&mask){output[position++]=input[read++];}
  else {
   value=(input[read]<<8)|input[read+1];
   source=position-(value&0xfff);length=value>>12;
   read+=2;
   if(length==0)length=input[read++]+18;else length+=2;
   for(i=0;i<length;){CompressionByte byte=output[source-1];i++;output[position++]=byte;source++;}
  }
  mask>>=1;
 }
}
