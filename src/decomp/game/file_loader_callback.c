#include "loader_callback.h"
void FileLoader_LoadWithCallback(const signed char *input, LoaderCallback callback,
                   LoaderWord offset, void *argument, LoaderWord count)
{
    LoaderWord amount;
    void *temporary;
    FileLoader_OpenAndReadAll(g_FileLoaderCtx, input);
    if (FileLoader_IsCmpExtension(input) != 0) {
        amount = **(LoaderWord **)(g_FileLoaderCtx + 0x44) >> 8;
        temporary = AppHeap_Alloc(amount, 0);
        DC_FlushRange(temporary, amount);
        MI_UncompressLZ8(*(void **)(g_FileLoaderCtx + 0x44), temporary);
        DC_FlushRange(temporary, amount);
        if (count != 0) amount = count;
        callback((unsigned char *)temporary + offset, argument, amount);
        AppHeap_Free(temporary);
    } else {
        if (count == 0) count = *(LoaderWord *)(g_FileLoaderCtx + 0x48);
        callback(*(unsigned char **)(g_FileLoaderCtx + 0x44) + offset, argument, count);
    }
    FileLoader_CloseAndFree(g_FileLoaderCtx);
}
