extern void Asri_HmmFinishDecode(void *, int *, int *, void *);
extern void Asri_UpdateChannelMean(void *);

void Asri_EngineFinalizeResults(unsigned char *ctx, void *arg1, int *scores, int *count_ptr, int *confidence)
{
    Asri_HmmFinishDecode(arg1, scores, count_ptr, ctx + 0x48a4);
    if (confidence && scores) {
        int i = 0;
        int diff = 0;
        for (i = 0; i < *count_ptr; ++i) {
            int base, denom1, s0, denom2, term1, term2, term3;
            if (i == 0) {
                if (*count_ptr > 1) {
                    diff = (scores[i] - scores[i + 1]) * 100;
                } else {
                    int s = scores[i];
                    diff = (s > 0 ? s : -s) * 100;
                }
            }
            base = *(int *)(ctx + 0x414);
            denom1 = base ? (base > 0 ? base : -base) : 1;
            term1 = ((scores[i] - base) * 100) / denom1 + 200;
            s0 = scores[0];
            denom2 = s0 ? (s0 > 0 ? s0 : -s0) : 1;
            term2 = (*(int *)(ctx + 0x51dc) * -100) / *(int *)(ctx + 0x6934) + 350;
            term3 = (diff * 10) / denom2 - 275;
            confidence[i] = term2 + (*(int *)(ctx + 0xb8) * 10 + (term1 + term3)) - 525;
            if (confidence[i] > 32767)
                confidence[i] = 32767;
            else if (confidence[i] < -32768)
                confidence[i] = -32768;
        }
    }
    Asri_UpdateChannelMean(ctx);
}
