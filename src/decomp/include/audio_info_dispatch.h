#include "audio_file_loaders.h"
typedef struct WaveInfo {unsigned file:24;unsigned flags:8;} WaveInfo;
typedef struct BankInfo {AudioWord file;AudioHalf waves[4];} BankInfo;
extern WaveInfo *NNS_SndArcGetWaveArcInfo(int);
extern BankInfo *NNS_SndArcGetBankInfo(int);
extern void *NNSi_SndArcLoadWaveArcTable(AudioWord,void *,int),*NNSi_SndArcLoadWaveArcFile(AudioWord,void *,int),*NNSi_SndArcLoadBankFile(AudioWord,void *,int);
extern int NNSi_SndArcLoadWaveArc(int,AudioWord,void *,int,void **);
extern void SND_AssignWaveArc(void *,AudioWord,void *);
extern int NNSi_SndArcLoadSingleWaves(void *,void *,AudioWord,AudioWord,void *);
