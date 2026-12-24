#include "loader_callback.h"
#include "game/engine.h"
extern void FS_InitFile(void *);
extern LoaderWord FS_OpenFile(void *, const signed char *);
extern LoaderWord FS_ReadFile(void *, void *, LoaderWord);
extern LoaderWord FS_SeekFile(void *, int, int);
extern void MI_DmaCopy32(LoaderWord, const void *, void *, LoaderWord);
void FileLoader_ReadSlice(const signed char *input, int offset, void *destination, LoaderWord count)
{
    LoaderWord amount;
    void *temporary;
    void *raw;
    LoaderWord raw_size;
    FS_InitFile(g_FileLoaderCtx);
    (void)FS_OpenFile(g_FileLoaderCtx, input);
    if (FileLoader_IsCmpExtension(input) != 0) {
        raw_size = *(LoaderWord *)(g_FileLoaderCtx + 0x24) - *(LoaderWord *)(g_FileLoaderCtx + 0x20);
        raw = AppHeap_Alloc(raw_size, 0);
        DC_FlushRange(raw, raw_size);
        (void)FS_ReadFile(g_FileLoaderCtx, raw, raw_size);
        amount = *(LoaderWord *)raw >> 8;
        temporary = AppHeap_Alloc(amount, 0);
        DC_FlushRange(temporary, amount);
        MI_UncompressLZ8(raw, temporary);
        DC_FlushRange(temporary, amount);
        DC_FlushRange(destination, count);
        MI_DmaCopy32(GXi_DmaId, (unsigned char *)temporary + offset, destination, count);
        DC_FlushRange(destination, count);
        AppHeap_Free(raw);
        AppHeap_Free(temporary);
    } else {
        (void)FS_SeekFile(g_FileLoaderCtx, offset, 0);
        DC_FlushRange(destination, count);
        (void)FS_ReadFile(g_FileLoaderCtx, destination, count);
    }
    (void)FS_CloseFile(g_FileLoaderCtx);
}
