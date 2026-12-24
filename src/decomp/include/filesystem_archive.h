#include "resource_archive.h"
typedef struct FsPending { struct FsPending *previous,*next; ArchiveWord unknown8,flags,unknown10,result,notification; } FsPending;
typedef struct FsArchive { ArchiveWord name; struct FsArchive *next,*previous; ResourceHalf half_c,half_e; ArchiveWord flags,unknown14; FsPending *pending; void *image; ArchiveWord fat,fat_size,names,names_size,fat_saved,names_saved,state; void *read,*write,*read_copy; void *filter; ArchiveWord mode; } FsArchive;
typedef struct FsCurrent { FsArchive *archive; ResourceHalf first,second; ArchiveWord extra; } FsCurrent;
#ifndef NON_MATCHING
typedef char FsArchiveSize[sizeof(FsArchive)==0x50?1:-1];
#endif
extern FsArchive *data_020d4b68;
extern FsCurrent data_020d4b6c;
extern void FSi_ReadArchiveMemory(void),FSi_WriteArchiveMemory(void);
extern void MI_CpuFill8(void *,int,ArchiveWord);
extern ArchiveWord OS_DisableInterrupts(void);
extern void OS_RestoreInterrupts(ArchiveWord);
extern FsArchive *FS_FindArchive(const char *,int);
extern ArchiveWord FSi_GetPackedName(const char *,int);
extern int FS_SuspendArchive(ResourceArchive *,ArchiveWord);
extern void FSi_ReleaseCommand(FsPending *,int),FS_ResumeArchive(ResourceArchive *);

extern void FSi_RemoveFromList(FsPending *),OS_WakeupThread(void *);
