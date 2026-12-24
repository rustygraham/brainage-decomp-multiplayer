extern void MI_CpuCopy8(const void *, void *, unsigned int);

void *Asri_MemMove(void *output, const void *input, unsigned int bytes)
{
    MI_CpuCopy8(input, output, bytes);
    return output;
}
