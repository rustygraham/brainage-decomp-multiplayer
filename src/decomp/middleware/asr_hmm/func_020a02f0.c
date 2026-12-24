#include "recognition_runtime.h"

extern void *Asri_MemSet(void *, int, unsigned int);
struct CandidateState;
extern void Asri_HmmResetLattice(struct CandidateState *);

int Asri_EngineResetUtterance(unsigned char *work)
{
    work[0x6938] = 0;
    Asri_VadResetDefaults((RecognitionRuntime *)(work + 0x54));
    Asri_MemSet(work + 0xfb04, 0, *(int *)(work + 0x51e8) * 4);
    *(int *)(work + 0xfb38) = 0;
    Asri_HmmResetLattice((struct CandidateState *)(work + 0x48a4));
    *(int *)(work + 0x693c) = 0;
    *(int *)(work + 0x414) = 0;
    return 0;
}

