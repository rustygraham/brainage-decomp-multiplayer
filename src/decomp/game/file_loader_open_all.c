#include "loader_callback.h"
#include "portable_types.h"
extern void FS_InitFile(void *);
extern LoaderWord FS_OpenFile(void *, const signed char *);
extern LoaderWord FS_ReadFile(void *, void *, LoaderWord);
void FileLoader_OpenAndReadAll(void *context, const signed char *input)
{
    LoaderWord *words = context;
    FS_InitFile(context);
    (void)FS_OpenFile(context, input);
    words[18] = words[9] - words[8];
    words[17] = (LoaderWord)(uptr)AppHeap_Alloc(words[18], 0);
    DC_FlushRange((void *)(uptr)words[17], words[18]);
    (void)FS_ReadFile(context, (void *)(uptr)words[17], words[18]);
}
