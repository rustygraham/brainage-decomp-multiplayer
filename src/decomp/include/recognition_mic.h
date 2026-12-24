#ifndef RECOGNITION_MIC_H
#define RECOGNITION_MIC_H

typedef void (*MicCallback)(int, void *);
typedef struct {
    int mode;
    void *buffer;
    unsigned int size;
    unsigned int period;
    int repeat;
    MicCallback full_callback;
    void *full_argument;
} MicSettings;

extern struct {
    int active;
    MicCallback callback;
    void *argument;
    int result;
    MicCallback full_callback;
    void *full_argument;
    unsigned short *sample;
} data_020d4c24;

#endif
