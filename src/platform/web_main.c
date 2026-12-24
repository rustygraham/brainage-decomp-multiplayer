/* Emscripten WASM entry & exported JavaScript control/status API for brainage-multiplayer. */

#include "nds_mmio.h"
#include "audio_sdat.h"
#include "gpu3d.h"
#include "ppu2d.h"
#include "web_data.h"
#include "web_net.h"
#include "web_lobby.h"
#include "game_queue_ui.h"
#include "hle/hle_internal.h"
#include "hle/hle_mic.h"
#include <stdint.h>
#include <stdlib.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define WEB_EXPORT EMSCRIPTEN_KEEPALIVE
#else
#define WEB_EXPORT
#endif

/* Game entrypoints & scene globals from src/decomp/ */
extern void App_Init(void);
extern void App_UpdateFrame(void);
extern int32_t g_CurSceneId;
extern int32_t g_NextSceneId;
extern uint8_t g_IsLeftHanded;

static uint32_t g_frame_count = 0;
static int      g_booted = 0;
static int      g_relocs_applied = 0;

/* ---- Memory allocation helpers for JS ROM transfer ---- */

WEB_EXPORT void *web_alloc(uint32_t size) {
    return malloc(size);
}

WEB_EXPORT void web_free(void *ptr) {
    free(ptr);
}

/* ---- ROM Mounting, Boot, & Per-Frame Stepping ---- */

WEB_EXPORT int web_mount_rom(const uint8_t *rom_data, uint32_t rom_size) {
    return hle_fs_mount_rom(rom_data, rom_size);
}

WEB_EXPORT int web_boot(void) {
    nds_mmio_reset();
    audio_sdat_reset();
    gpu3d_init();
    hle_os_reset();
    hle_fnd_reset();
    hle_gx_reset();
    hle_g2d_reset();
    hle_input_reset();
    hle_mic_reset();
    WebNet_Reset();
    WebLobby_ResetAll();
    GameQueueUi_Reset();

    if (!g_relocs_applied) {
        web_apply_relocs();
        g_relocs_applied = 1;
    }

    g_frame_count = 0;
    App_Init();
    gpu3d_commit_frame();
    ppu2d_render_frame();
    g_booted = 1;
    return 0;
}

WEB_EXPORT uint32_t web_step_frame(void) {
    if (!g_booted) {
        return 0;
    }
    hle_os_on_frame_start();
    hle_mic_asr_step();
    App_UpdateFrame();
    gpu3d_commit_frame();
    ppu2d_render_frame();
    GameQueueUi_CompositeFrame(g_fb_main, g_fb_sub);
    g_frame_count++;
    return g_frame_count;
}

/* ---- Software DS SDAT Audio & Non-Blocking Microphone Exports ---- */

WEB_EXPORT void web_audio_init(uint32_t sample_rate) {
    audio_sdat_set_sample_rate(sample_rate);
}

WEB_EXPORT void web_audio_render(float *out_interleaved, int num_frames) {
    audio_sdat_render(out_interleaved, num_frames);
}

WEB_EXPORT uint32_t web_audio_get_stat(int stat_id) {
    AudioSdatStats st;
    audio_sdat_get_stats(&st);
    switch (stat_id) {
        case 0: return (uint32_t)st.loaded;
        case 1: return st.sdat_size;
        case 2: return st.seq_count;
        case 3: return st.seqarc_count;
        case 4: return st.seqarc_sub_count;
        case 5: return st.bank_count;
        case 6: return st.war_count;
        case 7: return st.swav_count;
        case 8: return st.strm_count;
        case 9: return st.active_players;
        case 10: return st.active_voices;
        case 11: return st.total_ticks;
        default: return 0u;
    }
}

WEB_EXPORT int web_audio_count_playing_seq(int seq_no) {
    return audio_sdat_count_playing_seq(seq_no);
}

WEB_EXPORT int web_audio_count_playing_seqarc(int arc_no, int idx) {
    return audio_sdat_count_playing_seqarc(arc_no, idx);
}

WEB_EXPORT void web_set_mic_enabled(int enabled) {
    hle_mic_set_enabled(enabled);
}

WEB_EXPORT int web_get_mic_enabled(void) {
    return hle_mic_is_enabled();
}

WEB_EXPORT uint32_t web_get_mic_sample_rate(void) {
    return hle_mic_get_sample_rate();
}

WEB_EXPORT int web_is_mic_sampling(void) {
    return hle_mic_is_sampling();
}

WEB_EXPORT int web_is_asr_active(void) {
    return hle_mic_is_asr_active();
}

WEB_EXPORT int web_push_mic_samples(const int16_t *pcm, int count) {
    return hle_mic_push_samples(pcm, count);
}

WEB_EXPORT uint32_t web_get_mic_chunks_processed(void) {
    return hle_mic_get_chunks_processed();
}

/* ---- Input & Save SRAM Hooks ---- */

WEB_EXPORT void web_set_touch(int down, int x, int y) {
    hle_input_set_touch(down, x, y);
}

WEB_EXPORT void web_set_keys(uint16_t keyinput, uint16_t extkeyin) {
    hle_input_set_keys(keyinput, extkeyin);
}

WEB_EXPORT uint8_t *web_get_save_ptr(void) {
    return hle_card_get_save_ptr();
}

WEB_EXPORT uint32_t web_get_save_size(void) {
    return hle_card_get_save_size();
}

WEB_EXPORT int web_is_save_dirty(void) {
    return hle_card_is_save_dirty();
}

WEB_EXPORT void web_clear_save_dirty(void) {
    hle_card_clear_dirty();
}

/* ---- Status & Hardware Buffer Getters ---- */

WEB_EXPORT uint32_t web_get_frame_count(void) {
    return g_frame_count;
}

WEB_EXPORT int32_t web_get_current_scene(void) {
    return g_CurSceneId;
}

WEB_EXPORT int32_t web_get_next_scene(void) {
    return g_NextSceneId;
}

WEB_EXPORT uint32_t web_get_dispcnt_main(void) {
    return NDS_REG32(0x04000000U);
}

WEB_EXPORT uint32_t web_get_dispcnt_sub(void) {
    return NDS_REG32(0x04001000U);
}

WEB_EXPORT uint32_t web_get_powcnt1(void) {
    return (uint32_t)NDS_REG16(0x04000304U);
}

WEB_EXPORT int web_get_is_left_handed(void) {
    return g_IsLeftHanded ? 1 : 0;
}

WEB_EXPORT uint8_t *web_get_fb_main_ptr(void) { return g_fb_main; }
WEB_EXPORT uint8_t *web_get_fb_sub_ptr(void)  { return g_fb_sub; }
WEB_EXPORT uint32_t web_get_fb_size(void)     { return NDS_FB_BYTES; }

WEB_EXPORT uint32_t web_get_fs_file_count(void) {
    return hle_fs_get_file_count();
}

WEB_EXPORT uint32_t web_get_fs_open_count(void) {
    return hle_fs_get_open_count();
}

WEB_EXPORT const char *web_get_last_fs_path(void) {
    return hle_fs_get_last_path();
}

WEB_EXPORT uint32_t web_get_recent_fs_count(void) {
    return hle_fs_get_recent_count();
}

WEB_EXPORT const char *web_get_recent_fs_path(uint32_t idx) {
    return hle_fs_get_recent_path(idx);
}

WEB_EXPORT int web_was_terminated(void) {
    return hle_os_was_terminated();
}

WEB_EXPORT uint8_t *web_get_vram_ptr(void) { return g_nds_vram; }
WEB_EXPORT uint32_t web_get_vram_size(void) { return NDS_VRAM_SIZE; }
WEB_EXPORT uint8_t *web_get_pal_ptr(void)  { return g_nds_pal; }
WEB_EXPORT uint32_t web_get_pal_size(void)  { return NDS_PAL_SIZE; }
WEB_EXPORT uint8_t *web_get_oam_ptr(void)  { return g_nds_oam; }
WEB_EXPORT uint32_t web_get_oam_size(void)  { return NDS_OAM_SIZE; }
WEB_EXPORT uint8_t *web_get_io_ptr(void)   { return g_nds_io; }
WEB_EXPORT uint32_t web_get_io_size(void)   { return NDS_IO_SIZE; }

/* ---- Online Multiplayer (Virtual WhComm & 16-Player Roster) Exports ---- */

WEB_EXPORT void web_net_set_online_mode(int enabled) {
    WebNet_SetOnlineMode(enabled);
}

WEB_EXPORT void web_net_set_owner_info(const char *nameUtf8, int favColor) {
    WebNet_SetOwnerInfo(nameUtf8, favColor);
}

WEB_EXPORT void web_net_set_vs_question_count(int count) {
    WebNet_SetVsQuestionCount(count);
}

WEB_EXPORT void web_net_enter_vs_match(int myAid, int activeMask, unsigned int matchSeed,
                                       int questionCount, int isLeftHanded) {
    WebNet_EnterVsMatch(myAid, activeMask, (uint32_t)matchSeed, questionCount, isLeftHanded);
}

WEB_EXPORT void web_net_set_peer_packet(int aid, int cmd, int flags, unsigned int payload) {
    WebNet_SetPeerPacket(aid, cmd, flags, (uint32_t)payload);
}

WEB_EXPORT uint32_t web_net_get_local_packet_seq(void) {
    return WebNet_GetLocalPacketSeq();
}

WEB_EXPORT int web_net_get_local_packet_cmd(void) {
    return WebNet_GetLocalPacketCmd();
}

WEB_EXPORT uint32_t web_net_get_local_packet_payload(void) {
    return WebNet_GetLocalPacketPayload();
}

WEB_EXPORT void web_net_set_link_level(int level) {
    WebNet_SetLinkLevel(level);
}

WEB_EXPORT void web_net_set_roster_entry(int aid, const char *nameUtf8, int favColor,
                                         int present, int ready, int solved,
                                         int finishFrames, int status) {
    WebNet_SetRosterEntry(aid, nameUtf8, favColor, present, ready, solved, finishFrames, status);
}

WEB_EXPORT void web_net_clear_roster(void) {
    WebNet_ClearRoster();
}

WEB_EXPORT void web_net_set_dnf_grace(int secondsRemaining) {
    WebNet_SetDnfGrace(secondsRemaining);
}

WEB_EXPORT void web_net_set_queue_counts(int onlineOk, int wait30, int wait50, int wait100) {
    WebNet_SetQueueCounts(onlineOk, wait30, wait50, wait100);
}

WEB_EXPORT void web_net_leave_match(void) {
    WebNet_LeaveMatch();
}

WEB_EXPORT int web_net_get_calc_question_count(void) {
    return WebNet_GetCalcQuestionCount();
}

WEB_EXPORT int web_net_get_calc_problem_encoded(int idx) {
    return WebNet_GetCalcProblemEncoded(idx);
}

WEB_EXPORT int web_net_get_vs_result_rank(void) {
    return WebNet_GetVsResultRank();
}

WEB_EXPORT int web_net_get_vs_result_player_count(void) {
    return WebNet_GetVsResultPlayerCount();
}

WEB_EXPORT int web_net_get_scoreboard_page(void) {
    return WebNetScoreboard_GetPage();
}

WEB_EXPORT int web_net_get_scoreboard_total_pages(void) {
    return WebNetScoreboard_GetTotalPages();
}

/* ---- Native DS Online Lobby (SCENE_WIRELESS_VS_HOST) Exports ---- */

WEB_EXPORT int web_lobby_poll_action(void) {
    return WebLobby_PollAction();
}

WEB_EXPORT const char *web_lobby_get_action_arg(void) {
    return WebLobby_GetActionArg();
}

WEB_EXPORT void web_lobby_sync_state(int netPhase, const char *roomCode, int isPrivate,
                                     int isHost, int myAid, int playerCount,
                                     int countdownSec, int rttMs, const char *statusMsg) {
    WebLobby_SyncState(netPhase, roomCode, isPrivate, isHost, myAid, playerCount,
                       countdownSec, rttMs, statusMsg);
}

WEB_EXPORT void web_lobby_notify_copied(void) {
    WebLobby_NotifyCopied();
}

WEB_EXPORT void web_lobby_set_player_name(const char *nameUtf8) {
    WebLobby_SetPlayerName(nameUtf8);
}

WEB_EXPORT void web_lobby_open_invite(const char *roomCode) {
    WebLobby_OpenInvite(roomCode);
}

WEB_EXPORT void web_lobby_enter_waiting_room(int isLeftHanded) {
    WebLobby_EnterWaitingRoom(isLeftHanded);
}

WEB_EXPORT void web_lobby_open_private_action(int action, int questionCount, int isLeftHanded) {
    WebLobby_OpenPrivateAction(action, questionCount, isLeftHanded);
}

WEB_EXPORT void web_lobby_minimize_to_title(void) {
    WebLobby_MinimizeToTitle();
}

WEB_EXPORT void web_lobby_play_alert_sfx(int sfxId) {
    WebLobby_PlayAlertSfx(sfxId);
}

WEB_EXPORT int web_lobby_wants_keyboard(void) {
    return WebLobby_WantsKeyboard();
}

WEB_EXPORT void web_lobby_key_input(int keyCode) {
    WebLobby_KeyInput(keyCode);
}

WEB_EXPORT int web_lobby_get_substate(void) {
    return WebLobby_GetSubState();
}

WEB_EXPORT const char *web_lobby_get_room_code(void) {
    return WebLobby_GetRoomCode();
}

/* ---- Native DS In-Game Anywhere Queue Overlay Exports ---- */

WEB_EXPORT void web_queue_sync_state(int phase, int questionCount, int playerCount,
                                     int elapsedSec, int autoDeclineSec, int autoDeclineTotalSec,
                                     int matchFoundSeq, int rttMs,
                                     const char *playerName, const char *statusMsg) {
    GameQueueUi_SyncState(phase, questionCount, playerCount, elapsedSec,
                          autoDeclineSec, autoDeclineTotalSec, matchFoundSeq,
                          rttMs, playerName, statusMsg);
}

WEB_EXPORT int web_queue_poll_action(void) {
    return GameQueueUi_PollAction();
}

WEB_EXPORT const char *web_queue_get_action_arg(void) {
    return GameQueueUi_GetActionArg();
}

WEB_EXPORT int web_queue_is_open(void) {
    return GameQueueUi_IsOpen();
}

WEB_EXPORT void web_queue_set_open(int open) {
    GameQueueUi_SetOpen(open);
}

WEB_EXPORT int web_queue_get_anchor(void) {
    return GameQueueUi_GetAnchorKind();
}

WEB_EXPORT int web_queue_get_slide_phase(void) {
    return GameQueueUi_GetSlidePhase();
}

WEB_EXPORT void web_queue_set_tab_in_game(int enabled) {
    GameQueueUi_SetTabInGame(enabled);
}

WEB_EXPORT int web_queue_get_tab_in_game(void) {
    return GameQueueUi_GetTabInGame();
}

WEB_EXPORT void web_queue_set_tab_y(int y) {
    GameQueueUi_SetTabY(y);
}

WEB_EXPORT int web_queue_get_tab_y(void) {
    return GameQueueUi_GetTabY();
}

WEB_EXPORT int web_queue_get_toggle_x(void) {
    int x = 0; GameQueueUi_GetToggleRect(&x, 0, 0, 0); return x;
}

WEB_EXPORT int web_queue_get_toggle_y(void) {
    int y = 0; GameQueueUi_GetToggleRect(0, &y, 0, 0); return y;
}

WEB_EXPORT int web_queue_get_toggle_w(void) {
    int w = 0; GameQueueUi_GetToggleRect(0, 0, &w, 0); return w;
}

WEB_EXPORT int web_queue_get_toggle_h(void) {
    int h = 0; GameQueueUi_GetToggleRect(0, 0, 0, &h); return h;
}

WEB_EXPORT int web_queue_wants_keyboard(void) {
    return GameQueueUi_WantsKeyboard();
}

WEB_EXPORT void web_queue_key_input(int keyCode) {
    GameQueueUi_KeyInput(keyCode);
}
