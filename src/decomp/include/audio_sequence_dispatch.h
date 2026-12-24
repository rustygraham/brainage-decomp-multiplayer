#include "audio_info_dispatch.h"
typedef struct SequenceInfo {AudioWord file;AudioHalf bank;AudioByte other[6];} SequenceInfo;
typedef struct GroupEntry {AudioByte type,flags;AudioHalf padding;AudioWord id;} GroupEntry;
typedef struct GroupInfo {AudioWord count;GroupEntry entries[1];} GroupInfo;
extern AudioWord *NNS_SndArcGetSeqArcInfo(int);
extern SequenceInfo *NNS_SndArcGetSeqInfo(int);
extern GroupInfo *NNS_SndArcGetGroupInfo(int);
extern void *NNSi_SndArcLoadSeqArcFile(AudioWord,void *,int),*NNSi_SndArcLoadSeqFile(AudioWord,void *,int);
extern int NNSi_SndArcLoadBank(int,AudioWord,void *,int,void **),NNSi_SndArcLoadSeqArc(int,AudioWord,void *,int,void **),NNSi_SndArcLoadSeq(int,AudioWord,void *,int,void **);
