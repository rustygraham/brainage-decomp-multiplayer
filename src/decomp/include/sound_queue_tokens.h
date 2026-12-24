#include "sound_command_bridges.h"
extern SoundCommand *data_020d2fb4,*data_020d2fc4;
extern AudioWord data_020d2fb8,data_020d2fd4;
extern int PXI_SendWordByFifo(int,AudioWord,int),SND_CountReservedCommand(void),SND_CountFreeCommand(void);
