#ifndef BRAINAGE_WEB_HLE_MIC_H
#define BRAINAGE_WEB_HLE_MIC_H

/* Non-blocking DS MIC_* circular buffer & incremental asr_hmm recognition stepper. */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void     hle_mic_reset(void);
void     hle_mic_set_enabled(int enabled);
int      hle_mic_is_enabled(void);
int      hle_mic_is_sampling(void);
uint32_t hle_mic_get_sample_rate(void);
int      hle_mic_push_samples(const int16_t *pcm, int count);
uint32_t hle_mic_get_pushed_count(void);
uint32_t hle_mic_get_chunks_processed(void);
int      hle_mic_is_asr_active(void);

/* Called from hle_os.c when OS_WakeupThreadDirect wakes Asri_RecognitionThread */
void     hle_mic_asr_start(const void *worker_args);

/* Called once per video frame from web_step_frame() (non-blocking) */
void     hle_mic_asr_step(void);

/* Called from Asr_StopRecognition() so MicRec_Stop()'s cbDone loop never hangs */
void     hle_mic_asr_flush_stop(void);

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_WEB_HLE_MIC_H */
