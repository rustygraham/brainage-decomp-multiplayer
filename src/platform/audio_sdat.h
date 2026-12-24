#ifndef BRAINAGE_WEB_AUDIO_SDAT_H
#define BRAINAGE_WEB_AUDIO_SDAT_H

/* Software Nintendo DS SDAT Synthesizer & 16-Channel Stereo Mixer.
 *
 * Parses retail SDAT archives directly from mounted NitroFS (SYMB/INFO/FAT/FILE):
 *   - SSEQ (standalone music/jingle sequences)
 *   - SSAR (sequence archives for UI/button/checkmark/pencil SFX)
 *   - SBNK (PCM/ADPCM, PSG Pulse, PSG Noise, Drumset 0x10, Key-Split 0x11)
 *   - SWAR / SWAV (PCM8, PCM16, and DS IMA-ADPCM with loop points)
 *   - 192 Hz NitroSound sequence tick + dB ADSR envelope + 16-channel stereo mixer.
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int loaded;
    uint32_t sdat_size;
    uint32_t seq_count;
    uint32_t seqarc_count;
    uint32_t seqarc_sub_count;
    uint32_t bank_count;
    uint32_t war_count;
    uint32_t swav_count;
    uint32_t strm_count;
    uint32_t active_players;
    uint32_t active_voices;
    uint32_t total_ticks;
} AudioSdatStats;

void audio_sdat_init(uint32_t sample_rate);
void audio_sdat_reset(void);
void audio_sdat_set_sample_rate(uint32_t sample_rate);
uint32_t audio_sdat_get_sample_rate(void);

/* Load SDAT archive from mounted NitroFS path (called by NNS_SndArcInit) */
int audio_sdat_load_archive(const char *path);

/* Playback & control API (backing NNS_Snd* HLE) */
uint32_t audio_sdat_start_seq(int seq_no);
uint32_t audio_sdat_start_seqarc(int arc_no, int idx);
void audio_sdat_stop_all(void);
void audio_sdat_stop_by_player(int player_no, int fade_frames);
void audio_sdat_stop_by_seqarc_idx(int arc_no, int idx, int fade_frames);
void audio_sdat_pause_by_player(int player_no, int paused);
void audio_sdat_set_volume(uint32_t handle, int volume);
void audio_sdat_move_volume(uint32_t handle, int target_volume, int frames);
void audio_sdat_set_track_pitch(uint32_t handle, uint32_t track_mask, int pitch);
int  audio_sdat_count_playing_seq(int seq_no);
int  audio_sdat_count_playing_player(int player_no);
int  audio_sdat_count_playing_seqarc(int arc_no, int idx);
int  audio_sdat_handle_is_valid(uint32_t handle);

/* Called from NNS_SndMain() (60 Hz game frame): advances sequencer only if
 * web_audio_render() has not been called since the last frame (headless mode). */
void audio_sdat_on_frame(void);

/* Render interleaved stereo float32 samples [-1.0, 1.0] */
void audio_sdat_render(float *out_interleaved, int num_frames);

/* Diagnostics for headless verification */
void audio_sdat_get_stats(AudioSdatStats *out);

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_WEB_AUDIO_SDAT_H */
