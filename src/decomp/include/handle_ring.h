typedef unsigned int HandleWord;
extern int g_AudioHandleRingIdx;
extern HandleWord g_AudioHandleRing[16],g_AudioBgmHandle;
extern void NNS_SndHandleInit(HandleWord *);
extern int NNS_SndArcPlayerStartSeqArc(HandleWord *,int,int),NNS_SndArcPlayerStartSeq(HandleWord *,int);
