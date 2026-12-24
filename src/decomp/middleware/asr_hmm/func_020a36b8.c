#include "recognition_factory.h"

extern short data_020e60e4;
extern int data_020e6100;
extern int data_020e60f8;

int Asr_InitEngine(int mode, RecognitionBlob *blobs, int count, int size, unsigned char *workspace)
{
    if (mode < 1 || mode >= 9 || !blobs || count < 1 || count > 6 || !size || !workspace)
        return -1;
    if (size % 32)
        return -1;
    if (data_020e60e4)
        return -2;
    data_020e6100 = size;
    data_020e60e4 = 1;
    data_020e60f8 = 8;
    if (Asri_InitCore(mode, blobs, count, workspace)) {
        data_020e60e4 = 0;
        return -2;
    }
    return 0;
}

