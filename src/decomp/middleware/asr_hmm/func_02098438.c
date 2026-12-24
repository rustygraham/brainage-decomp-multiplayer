typedef unsigned int Word;

extern int Asri_HuffEncodeInit(const void *, Word, void *, void *);
extern int Asri_HuffDecodeInit(const void *, Word, const void *, Word, void *);

int Asri_G2pInitCodec(void *writer, const void *records, Word size, void *decoder,
                  const void *tree, Word treeSize, void *context, const void *stream, Word streamSize)
{
    int success = 1;
    if (records)
        success = Asri_HuffEncodeInit(records, size, context, writer) >= 0;
    if (success && tree)
        success = Asri_HuffDecodeInit(tree, treeSize, stream, streamSize << 3, decoder) >= 0;
    return success;
}
