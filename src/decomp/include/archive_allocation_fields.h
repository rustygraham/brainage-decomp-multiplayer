typedef struct ArchiveAllocationFields {
    unsigned int kind, size, firstToken;
    unsigned short firstUnits;
    unsigned char opaque0e[10];
    unsigned int secondToken;
    unsigned short secondUnits;
    unsigned char opaque1e[14];
    unsigned int bufferToken;
    unsigned short bufferUnits;
} ArchiveAllocationFields;
