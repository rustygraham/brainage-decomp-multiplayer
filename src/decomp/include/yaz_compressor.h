typedef unsigned char CompressionByte;
typedef unsigned short CompressionHalf;
typedef unsigned int CompressionWord;
extern CompressionHalf g_Yaz0SkipTable[256];
extern void Yaz0_BuildSkipTable(const CompressionByte *,int);
extern int Yaz0_SearchPattern(const CompressionByte *,int,const CompressionByte *,int);
extern void Yaz0_FindBestMatch(const CompressionByte *,CompressionWord,CompressionWord,CompressionWord *,CompressionWord *);
