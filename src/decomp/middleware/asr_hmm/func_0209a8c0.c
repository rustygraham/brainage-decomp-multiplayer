#include "recognition_factory.h"

extern unsigned char *data_020e553c;
extern const char SDK_VersionStr_Asr[];
extern void OSi_ReferSymbol(const void *);
extern int Asri_VerifyBlobChecksum(const unsigned int *, int);
extern void *Asri_MemSet(void *, int, unsigned int);
extern int Asri_LoadModelChunks(unsigned char *, int, RecognitionBlob *, int);
extern int Asri_SetMaxSilenceParam(short);
extern int Asri_SetMaxSpeechParam(short);
extern int Asri_SetMaxResultsParam(short);
extern int Asri_ShutdownCore(unsigned int *);

int Asri_InitCore(int mode, RecognitionBlob *blobs, int count, unsigned char *work)
{
    int i, result;
    RecognitionBlob *item;
    OSi_ReferSymbol(SDK_VersionStr_Asr);
    if (!work || !blobs || count != 6)
        return -1;
    data_020e553c = work;
    i = count - 1;
    if (count) {
        item = &blobs[i];
        do {
            if (Asri_VerifyBlobChecksum(item->data, item->size))
                goto failed;
            --item;
        } while (i--);
    }
    Asri_MemSet(data_020e553c + 0x31f78, 0, 32);
    *(int *)(data_020e553c + 0x31f88) = 0x2b11;
    *(int *)(data_020e553c + 0x31f94) = 0;
    Asri_EngineInit(data_020e553c + 0x25c, (RecognitionConfig *)(data_020e553c + 0x31f78), 0, 0, 0);
    i = count - 1;
    if (count) {
        item = &blobs[i];
        do {
            if (item->size) {
                ++item->data;
                item->size -= 4;
            }
            --item;
        } while (i--);
    }
    *(int *)(data_020e553c + 0x32004) = mode;
    result = Asri_LoadModelChunks(data_020e553c + 0x25c, mode, blobs, count);
    i = count - 1;
    if (count) {
        item = &blobs[i];
        do {
            if (item->size) {
                --item->data;
                item->size += 4;
            }
            --item;
        } while (i--);
    }
    if (!result) {
        *(int *)(data_020e553c + 0x32030) = 0;
        *(int *)(data_020e553c + 0x31f9c) = 0;
        *(int *)(data_020e553c + 0x258) = 0;
        Asri_SetMaxSilenceParam(1000);
        Asri_SetMaxSpeechParam(1000);
        Asri_SetMaxResultsParam(10);
        *(int *)(data_020e553c + 0x3203c) = 30;
        *(short *)(data_020e553c + 0x32040) = 350;
        return 0;
    }
failed:
    Asri_ShutdownCore(0);
    return -2;
}

