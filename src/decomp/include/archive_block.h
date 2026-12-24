typedef struct ArchiveBlockHeader {
    unsigned int tag;
    unsigned char opaque[8];
    unsigned short headerSize, blockCount;
} ArchiveBlockHeader;

extern void *NNS_G3dGetTex(ArchiveBlockHeader *);
extern void *NNS_G3dGetMdlSet(ArchiveBlockHeader *);
