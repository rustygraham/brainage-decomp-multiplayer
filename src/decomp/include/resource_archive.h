#include "archive.h"
#include "portable_types.h"
typedef unsigned short ResourceHalf;
typedef unsigned char ResourceByte;
typedef struct ResourceHeader { ArchiveWord magic; ResourceHalf order,version; ArchiveWord size; ResourceHalf header_size,blocks; } ResourceHeader;
typedef struct ResourceBlock { ArchiveWord magic,size; } ResourceBlock;
typedef struct ResourceArchive { ResourceByte opaque[0x50]; ResourceHeader *file; ResourceBlock *fat; ResourceByte *image; } ResourceArchive;
#ifndef NON_MATCHING
typedef char ResourceHeaderSize[sizeof(ResourceHeader)==16?1:-1];
#endif
extern int NNSi_FndIsValidArchive(const ResourceHeader *);
extern int FS_UnloadArchive(ResourceArchive *);
extern void FS_ReleaseArchiveName(ResourceArchive *),FS_InitArchive(ResourceArchive *);
extern csize strlen(const char *);
extern int FS_RegisterArchiveName(ResourceArchive *,const char *,ArchiveWord);
extern int FS_LoadArchive(ResourceArchive *,void *,ArchiveWord,ArchiveWord,ArchiveWord,ArchiveWord,void *,void *);
