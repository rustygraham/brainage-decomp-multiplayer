extern void MI_CpuFill8(void *, int, unsigned int);

void *Asri_MemSet(void *output, int value, unsigned int bytes)
{
    MI_CpuFill8(output, value, bytes);
    return output;
}
