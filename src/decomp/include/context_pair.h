#ifndef BRAINAGE_CONTEXT_PAIR_H
#define BRAINAGE_CONTEXT_PAIR_H
/* Two opaque words; the tag/layout agrees with the qualified open wrapper. */
typedef unsigned int ContextWord;
typedef struct ContextPair { ContextWord first, second; } ContextPair;
extern void FS_InitFile(void *);
extern ContextWord FSi_SendCommand(void *, ContextWord);
extern ContextWord FSi_FindPath(void *, const signed char *, ContextPair *, ContextWord);
ContextWord FS_ConvertPathToFileID(ContextPair *, const signed char *);
ContextWord FS_OpenFileFast(void *, ContextPair);
#endif
