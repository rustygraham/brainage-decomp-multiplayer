extern void Asri_FilterbankPushSample(int);
extern void Asri_FilterbankExtractEnergies(void *);

void Asri_FilterbankProcess128(const int *samples, void *result)
{
    int i;
    for (i = 0; i < 128; ++i)
        Asri_FilterbankPushSample(samples[i]);
    Asri_FilterbankExtractEnergies(result);
}
