extern void *Asri_MemSet(void *, int, unsigned int);
extern void Asri_EnableAdaptedCodebook(unsigned char *);

void Asri_InitDecoderWork(unsigned char *work)
{
    Asri_MemSet(work + 0x48a4, 0, 0x93c);
    *(int *)(work + 0x48a4) = *(const int *)(work + 0x51e0);
    *(unsigned char **)(work + 0x48b4) = work + 0x418;
    Asri_EnableAdaptedCodebook(work);
}
