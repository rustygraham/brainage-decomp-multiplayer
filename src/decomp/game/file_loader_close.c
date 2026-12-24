#include "loader_callback.h"
void FileLoader_CloseAndFree(void *context)
{
    AppHeap_Free(*(void **)((unsigned char *)context + 0x44));
    (void)FS_CloseFile(context);
}
