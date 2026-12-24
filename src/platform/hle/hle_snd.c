/* HLE NitroSystem Sound (`NNS_Snd*`) backed by software DS SDAT synthesizer (`audio_sdat.c`). */

#include "audio_sdat.h"
#include <stdint.h>
#include <string.h>

static uint32_t g_dummy_snd_heap[4];

static inline uint32_t read_handle(const void *handle) {
    return handle ? *(const uint32_t *)handle : 0u;
}

static inline void write_handle(void *handle, uint32_t val) {
    if (handle) {
        *(uint32_t *)handle = val;
    }
}

void NNS_SndInit(void) {
    audio_sdat_init(audio_sdat_get_sample_rate());
}

void NNS_SndMain(void) {
    audio_sdat_on_frame();
}

void NNS_SndStopSoundAll(void) {
    audio_sdat_stop_all();
}

void *NNS_SndHeapCreate(void *startAddress, uint32_t size) {
    (void)size;
    return startAddress ? startAddress : (void *)g_dummy_snd_heap;
}

void NNS_SndArcInit(void *arc, const char *filePath, uint32_t heap, int symbolLoadFlag) {
    (void)heap;
    (void)symbolLoadFlag;
    if (arc) {
        memset(arc, 0, 0x20);
    }
    if (filePath && filePath[0]) {
        audio_sdat_load_archive(filePath);
    }
}

void NNS_SndArcPlayerSetup(uint32_t heap) {
    (void)heap;
}

int NNS_SndArcLoadGroup(int id, void *heap) {
    (void)id;
    (void)heap;
    return 1;
}

int NNS_SndArcPlayerStartSeq(void *handle, int id) {
    uint32_t h = audio_sdat_start_seq(id);
    write_handle(handle, h);
    return (h != 0u) ? 1 : 0;
}

int NNS_SndArcPlayerStartSeqArc(void *handle, int arcNo, int idx) {
    uint32_t h = audio_sdat_start_seqarc(arcNo, idx);
    write_handle(handle, h);
    return (h != 0u) ? 1 : 0;
}

void NNS_SndArcStrmInit(int threadPrio, uint32_t heap) {
    (void)threadPrio;
    (void)heap;
}

void NNS_SndArcStrmSetupPlayer(uint32_t heap) {
    (void)heap;
}

void NNS_SndArcStrmStop(void *handle, int fadeFrame) {
    (void)fadeFrame;
    write_handle(handle, 0u);
}

void NNS_SndHandleInit(void *handle) {
    write_handle(handle, 0u);
}

int NNS_SndHandleIsValid(void *handle) {
    return audio_sdat_handle_is_valid(read_handle(handle));
}

int NNS_SndPlayerCountPlayingSeqBySeqNo(int seqNo) {
    return audio_sdat_count_playing_seq(seqNo);
}

int NNS_SndPlayerCountPlayingSeqByPlayerNo(int playerNo) {
    return audio_sdat_count_playing_player(playerNo);
}

int NNS_SndPlayerCountPlayingSeqBySeqArcNo(int arcNo) {
    /* Count any playing sub-sequence in arcNo */
    int idx, total = 0;
    for (idx = 0; idx < 128; idx++) {
        total += audio_sdat_count_playing_seqarc(arcNo, idx);
    }
    return total;
}

void NNS_SndPlayerMoveVolume(void *handle, int targetVolume, int frames) {
    audio_sdat_move_volume(read_handle(handle), targetVolume, frames);
}

void NNS_SndPlayerPauseByPlayerNo(int playerNo, int flag) {
    audio_sdat_pause_by_player(playerNo, flag);
}

void NNS_SndPlayerSetTrackPitch(void *handle, uint32_t trackBitMask, int pitch) {
    audio_sdat_set_track_pitch(read_handle(handle), trackBitMask, pitch);
}

void NNS_SndPlayerSetVolume(void *handle, int volume) {
    audio_sdat_set_volume(read_handle(handle), volume);
}

void NNS_SndPlayerStopSeqByPlayerNo(int playerNo, int fadeFrame) {
    audio_sdat_stop_by_player(playerNo, fadeFrame);
}

void NNS_SndPlayerStopSeqBySeqArcIdx(int arcNo, int idx, int fadeFrame) {
    audio_sdat_stop_by_seqarc_idx(arcNo, idx, fadeFrame);
}
