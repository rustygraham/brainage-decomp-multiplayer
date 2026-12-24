/* Reconstructed observed loader; external API names/types remain hypotheses. */
typedef unsigned int ba_u32;
extern unsigned char g_FileLoaderCtx[];
extern void FS_InitFile(void *);
extern ba_u32 FS_OpenFile(void *, const signed char *);
extern void *AppHeap_Alloc(ba_u32, int);
extern ba_u32 FS_ReadFile(void *, void *, ba_u32);
extern void AppHeap_Free(void *);
extern void DC_FlushRange(void *, ba_u32);
extern ba_u32 FS_CloseFile(void *);
void *FileLoader_LoadFileAlloc(const signed char *input, int alignment)
{
    void *result = 0;
    ba_u32 size;
    FS_InitFile(g_FileLoaderCtx);
    if (FS_OpenFile(g_FileLoaderCtx, input)) {
        size = *(ba_u32 *)(g_FileLoaderCtx + 0x24) - *(ba_u32 *)(g_FileLoaderCtx + 0x20);
        result = AppHeap_Alloc(size, alignment);
        if (result) {
            if (FS_ReadFile(g_FileLoaderCtx, result, size) != size) {
                AppHeap_Free(result);
                result = 0;
            }
            DC_FlushRange(result, size);
        }
        FS_CloseFile(g_FileLoaderCtx);
    }
    return result;
}
