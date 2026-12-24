typedef unsigned char Byte;
typedef unsigned short Half;
typedef unsigned int Word;

typedef struct {
    Half key;
    Byte bitCount;
    Byte bits[5];
} BitRecord;

typedef struct {
    const BitRecord *records;
    Word recordCount;
    Byte buffer[128];
    Word bitCount, byteIndex, reserved90;
    void *context;
    Byte mask;
} BitBuffer;
