#include "player_update.h"
typedef struct SoundCommand {struct SoundCommand *next;AudioWord command,args[4];} SoundCommand;
extern SoundCommand *data_020d2fbc,*data_020d2fc0;
extern SoundCommand *SND_AllocCommand(AudioWord),*SNDi_AllocFreeCommand(void);
extern int SNDi_IsArm7SoundAvailable(void),SND_CountWaitingCommand(void),SND_RecvCommandReply(AudioWord);
extern int SND_FlushCommand(int);extern void SNDi_RequestCommandProc(void),SND_PushCommand(SoundCommand *);
extern AudioWord OS_DisableInterrupts(void);extern void OS_RestoreInterrupts(AudioWord);
extern void SNDi_PushCommand(AudioWord,AudioWord,AudioWord,AudioWord,AudioWord),SNDi_SetPlayerParam(AudioWord,AudioWord,AudioWord,AudioWord);
