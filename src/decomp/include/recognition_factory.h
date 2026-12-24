#ifndef RECOGNITION_FACTORY_H
#define RECOGNITION_FACTORY_H

#include "recognition_runtime.h"

typedef struct {
    int tag;
    unsigned int *data;
    int size;
} RecognitionBlob;

int Asri_InitCore(int, RecognitionBlob *, int, unsigned char *);
void Asri_EngineInit(unsigned char *, RecognitionConfig *, int, int, int);

#endif
