extern short data_020e60f0;
#ifdef __EMSCRIPTEN__
extern void hle_mic_asr_flush_stop(void);
#endif

void Asr_StopRecognition(void)
{
    data_020e60f0 = 0;
#ifdef __EMSCRIPTEN__
    hle_mic_asr_flush_stop();
#endif
}
