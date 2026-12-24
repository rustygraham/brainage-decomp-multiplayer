#ifndef BRAINAGE_LOADER_CALLBACK_H
#define BRAINAGE_LOADER_CALLBACK_H
typedef unsigned int LoaderWord;
typedef void (*LoaderCallback)(void *, void *, LoaderWord);
extern unsigned char g_FileLoaderCtx[];
extern void FileLoader_OpenAndReadAll(void *, const signed char *);
extern LoaderWord FileLoader_IsCmpExtension(const signed char *);
extern void *AppHeap_Alloc(LoaderWord, int);
extern void DC_FlushRange(void *, LoaderWord);
extern void MI_UncompressLZ8(const void *, void *);
extern void AppHeap_Free(void *);
extern LoaderWord FS_CloseFile(void *);
void FileLoader_CloseAndFree(void *);
#endif
