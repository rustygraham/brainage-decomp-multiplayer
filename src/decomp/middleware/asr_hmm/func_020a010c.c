extern int Asri_MemSet(void *, int, unsigned int);
extern int Asri_MemCpy(void *, const void *, unsigned int);
extern void Asri_VadReset(void *);
extern void Asri_VadSetCalibrationFrames(int, void *);
extern void Asri_ApplyPreEmphasis(void *, int);
extern void Asri_FilterbankWarmup626(void *, void *);
extern void Asri_VadUpdate(void *, void *, void *);
extern void Asri_ComputeCepstra(void *, void *, void *);
extern void Asri_HmmResetLattice(void *);

int Asri_EngineStartUtterance(unsigned char *context)
{
    int i;
    unsigned char *row;
    *(short *)(context + 0x5a64) = 0;
    context[0x6938] = 0;
    *(int *)(context + 0x6930) = 0;
    *(int *)(context + 0x6940) = 30;
    if (!(*(int **)(context + 0x51e0))[1])
        context[0x693a] = 0;
    *(int *)(context + 0x6928) = 0;
    row = context + 0x523c;
    for (i = 0; i < 29; ++i) {
        Asri_MemSet(row, 0, 72);
        row += 72;
    }
    *(int *)(context + 0xfae4) = 0;
    Asri_MemCpy(*(void **)(context + 0x43c), *(void **)(context + 0x6944), (*(int *)(context + 0x448) * 36) << 1);
    Asri_MemSet(context + 0xfab0, 0, 48);
    *(int *)(context + 0xfae0) = 0;
    Asri_VadReset(context + 0x54);
    Asri_VadSetCalibrationFrames(16, context + 0x54);
    Asri_MemSet(context + 0xfb04, 0, *(int *)(context + 0x51e8) * 4);
    *(int *)(context + 0xfb38) = 0;
    *(short *)(context + 0x5a64) = *(short *)(context + 0x5a66);
    Asri_ApplyPreEmphasis(context, 626);
    Asri_FilterbankWarmup626(context + 0x5f60, context + 0x51fc);
    *(int *)(context + 0x51f0) = 626;
    Asri_VadUpdate(context + 0x51e8, context + 0x5230, context + 0x54);
    *(int *)(context + 0x51f0) = 128;
    Asri_ComputeCepstra(context, context + 0x51e8, context + 0x523c + *(int *)(context + 0x6928) * 72);
    *(int *)(context + 0x6928) = 1;
    *(int *)(context + 0x692c) = -21;
    *(int *)(context + 0x414) = 0;
    Asri_HmmResetLattice(context + 0x48a4);
    *(int *)(context + 0x693c) = 0;
    return 0;
}
