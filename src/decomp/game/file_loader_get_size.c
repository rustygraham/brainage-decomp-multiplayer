/* C89 adaptation of utility_hypotheses/FileLoader_GetUncompressedSize.c.
 * Address alias and opaque calls preserve only observed operations. */
typedef unsigned int ba_u32;
extern void FS_InitFile(void *context);
extern ba_u32 FS_OpenFile(void *context, const signed char *input);
extern ba_u32 FileLoader_IsCmpExtension(const signed char *input);
extern ba_u32 FS_ReadFile(void *context, void *destination, ba_u32 count);
extern ba_u32 FS_CloseFile(void *context);
extern unsigned char g_FileLoaderCtx[];
ba_u32 FileLoader_GetUncompressedSize(const void *input)
{
    ba_u32 header[8];
    ba_u32 result;
    FS_InitFile(g_FileLoaderCtx);
    (void)FS_OpenFile(g_FileLoaderCtx, input);
    result = *(ba_u32 *)(g_FileLoaderCtx + 0x24) - *(ba_u32 *)(g_FileLoaderCtx + 0x20);
    if (FileLoader_IsCmpExtension(input) != 0) {
        (void)FS_ReadFile(g_FileLoaderCtx, header, 0x20);
        result = header[0] >> 8;
    }
    FS_CloseFile(g_FileLoaderCtx);
    return result;
}
