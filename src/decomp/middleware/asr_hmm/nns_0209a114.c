typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed long s32;
typedef unsigned long u32;

typedef struct {
    u32 pad0;
    u32 pad1;
    s32 status;
} VoiceResult;

typedef struct {
    u8 pad0[0x25c];
    u8 engineCtx[0x5cc2 - 0x25c];
    s16 sampleBuf[(0x31f98 - 0x5cc2) / 2];
    VoiceResult *resultPtr;
    s32 resultCode;
    u8 pad1[0x32008 - 0x31fa0];
    s32 speechDetected;
    s32 silenceFrames;
    s32 overflowFrames;
    s32 speechFrames;
    u8 pad2[0x32020 - 0x32018];
    s32 maxSpeechFrames;
    s32 maxSilenceFrames;
    s32 maxOverflowFrames;
    s32 bufPos;
    s32 neededSamples;
    s32 isFirstFrame;
    u32 pad3;
    s32 endSilenceThreshold;
} VoiceCtx;

extern VoiceCtx *data_020e553c;

extern void *Asri_MemCpy(void *output, const void *input, unsigned int bytes);
extern int Asri_EngineStartUtterance(unsigned char *context);
extern s32 Asri_EngineProcessFrame(unsigned char *context, VoiceResult **resultPtr);
extern int Asri_ResetSessionCounters(void);
extern void Asri_FinalizeUtterance(void);

s32 Asri_InterpolateDropouts(s16 *buf, s32 len) {
    s16 *p = buf;
    s16 *start;
    s16 *end = &buf[len] - 1;

    while (p < end) {
        if (*p == -1) {
            s32 prev = (p == buf) ? 0 : *(p - 1);
            start = p;
            while (p <= end && *p == -1) {
                p++;
            }
            if (p > end) {
                if ((p - start) >= 10) {
                    return -1;
                }
            } else {
                s32 i;
                s32 gap = (p - start) + 1;
                if (gap > 10) {
                    return -1;
                }
                for (i = 1; i < gap; i++, start++) {
                    *start = (s16)((prev * (gap - i) + (*p) * i) / gap);
                }
                p++;
            }
        } else {
            p++;
        }
    }
    return 0;
}

s32 Asri_FeedAudioBuffer(const s16 *samples, s32 count) {
    if (data_020e553c->neededSamples == 0) {
        return -2;
    }

    if (count != 0) {
        s32 total = count;
        do {
            s32 copyLen = (count < data_020e553c->neededSamples) ? count : data_020e553c->neededSamples;
            Asri_MemCpy(&data_020e553c->sampleBuf[data_020e553c->bufPos],
                          &samples[total - count],
                          (u32)(copyLen * 2));
            count -= copyLen;
            data_020e553c->neededSamples -= copyLen;
            data_020e553c->bufPos += copyLen;
            if (data_020e553c->neededSamples == 0) {
                if (data_020e553c->isFirstFrame != 0) {
                    s32 err = Asri_InterpolateDropouts(data_020e553c->sampleBuf, 0x27c);
                    if (err != 0) {
                        return (s16)err;
                    }
                    if (Asri_EngineStartUtterance(data_020e553c->engineCtx) != 0) {
                        return -2;
                    }
                    Asri_MemCpy(data_020e553c->sampleBuf, &data_020e553c->sampleBuf[626], 20);
                    data_020e553c->bufPos = 10;
                    data_020e553c->isFirstFrame = 0;
                } else {
                    s32 err = Asri_InterpolateDropouts(data_020e553c->sampleBuf, 0x8a);
                    s32 res;
                    if (err != 0) {
                        return (s16)err;
                    }
                    res = Asri_EngineProcessFrame(data_020e553c->engineCtx, &data_020e553c->resultPtr);
                    Asri_MemCpy(data_020e553c->sampleBuf, &data_020e553c->sampleBuf[128], 20);
                    data_020e553c->bufPos = 10;
                    if (res != 0) {
                        if (res == -4) {
                            Asri_ResetSessionCounters();
                            data_020e553c->overflowFrames++;
                            if (data_020e553c->maxOverflowFrames != 0 &&
                                data_020e553c->overflowFrames > data_020e553c->maxOverflowFrames) {
                                return -8;
                            }
                            continue;
                        }
                        return -2;
                    } else {
                        switch (data_020e553c->resultPtr->status) {
                        case 2:
                            data_020e553c->speechFrames++;
                            if (data_020e553c->maxSpeechFrames != 0 &&
                                data_020e553c->speechFrames > data_020e553c->maxSpeechFrames) {
                                return -8;
                            }
                            if (data_020e553c->speechDetected == 0) {
                                data_020e553c->speechDetected = 1;
                            }
                            data_020e553c->silenceFrames = 0;
                            break;
                        case 1:
                            data_020e553c->silenceFrames++;
                            if (data_020e553c->maxSilenceFrames != 0 &&
                                data_020e553c->silenceFrames > data_020e553c->maxSilenceFrames) {
                                return -7;
                            }
                            if (data_020e553c->speechDetected != 0) {
                                data_020e553c->speechFrames++;
                                if (data_020e553c->silenceFrames >= data_020e553c->endSilenceThreshold) {
                                    Asri_FinalizeUtterance();
                                    return (s16)(data_020e553c->resultCode != 0 ? data_020e553c->resultCode : 0);
                                }
                            }
                            break;
                        }
                    }
                }
                data_020e553c->neededSamples = 0x80;
            }
        } while (count != 0);
    }

    return data_020e553c->speechDetected != 0 ? 0x80 : 0;
}
