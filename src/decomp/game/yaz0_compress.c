typedef unsigned char CompressionByte;
extern int Yaz0_CompressBody(CompressionByte *,const CompressionByte *,int);
int Yaz0_Compress(CompressionByte *output,const CompressionByte *input,int size) { int i,result; for(i=15;i>=8;i--) output[i]=0;result=Yaz0_CompressBody(output+16,input,size);output[0]='Y';output[1]='a';output[2]='z';output[3]='0';output[4]=(CompressionByte)(size>>24);output[5]=(CompressionByte)(size>>16);output[6]=(CompressionByte)(size>>8);output[7]=(CompressionByte)size;return result+16; }
