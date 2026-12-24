typedef unsigned char ImageByte;
typedef unsigned int ImageWord;
extern void *AppHeap_AllocArray(ImageWord);
extern void AppHeap_FreeArray(void *),DC_FlushRange(void *,int);
extern void Yaz0_Decompress(const ImageByte *,ImageByte *);
extern int Yaz0_Compress(ImageByte *,const ImageByte *,int);
