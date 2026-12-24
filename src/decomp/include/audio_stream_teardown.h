#include "audio_stream_handles.h"
extern AudioByte data_020e2038[],data_020e204c[];
extern AudioByte *data_020e17f4;
extern void NNSi_SndArcStrmCloseStream(StreamPlayer *),NNSi_SndArcStrmReleaseChannel(StreamPlayer *),NNSi_SndArcStrmResetStream(StreamPlayer *);
extern void NNSi_SndArcStrmRemoveCommandByStream(void *,StreamPlayer *),NNS_SndStrmStop(void *),FS_CancelFile(void *);
extern AudioWord FS_CloseFile(void *);
