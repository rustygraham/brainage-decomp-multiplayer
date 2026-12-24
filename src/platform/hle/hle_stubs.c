/* HLE Safe Single-Player Stubs: WM/WBT/MB (57 symbols).
 * (SND/NNS_Snd moved to hle_snd.c + audio_sdat.c; MIC moved to hle_mic.c.)
 * Returns idle / disconnected statuses so wireless polling loops never hang
 * in single-player browser execution.
 */

#include <stdint.h>
#include <string.h>

static uint8_t g_dummy_wm_shared[64];
static uint8_t g_dummy_mb_user[32];

/* ---- MB (MultiBoot / Download Play, 12 symbols) ---- */

const void *MB_CommGetChildUser(uint16_t aid) { (void)aid; return (const void *)g_dummy_mb_user; }
int  MB_CommIsBootable(uint16_t aid) { (void)aid; return 0; }
int  MB_CommResponseRequest(uint16_t aid, int type) { (void)aid; (void)type; return 0; }
void MB_CommSetChildStateCallback(void *cb) { (void)cb; }
void MB_DisconnectChild(uint16_t aid) { (void)aid; }
void MB_EndToIdle(void) {}
int32_t MB_Init(void *buf, const void *user, uint32_t ggid, uint32_t tgid, int32_t dma) {
    (void)buf; (void)user; (void)ggid; (void)tgid; (void)dma;
    return -1;
}
void MB_ReadMultiBootParentBssDesc(void *dst, uint16_t a, uint16_t b, int32_t c, int32_t d) {
    (void)dst; (void)a; (void)b; (void)c; (void)d;
}
int32_t MB_ReadSegment(void *file, void *buf, uint32_t size) { (void)file; (void)buf; (void)size; return 0; }
int32_t MB_RegisterFile(const void *reg, void *buf) { (void)reg; (void)buf; return 0; }
void MB_SetParentCommParam(uint32_t a, uint32_t b) { (void)a; (void)b; }
int  MB_StartParentFromIdle(int ch) { (void)ch; return -1; }

/* ---- WBT (Wireless Block Transfer, 11 symbols) ---- */

int32_t  WBT_AidbitmapToAid(int32_t bitmap) { (void)bitmap; return 0; }
int32_t  WBT_CalcPacketbitmapSize(int32_t size) { (void)size; return 0; }
void     WBT_CancelCurrentCommand(uint16_t mask) { (void)mask; }
int32_t  WBT_GetBlock(uint16_t aidBitmap, uint32_t id, const void *s1, uint32_t s1sz, const void *s2, void *cb) {
    (void)aidBitmap; (void)id; (void)s1; (void)s1sz; (void)s2; (void)cb;
    return 0;
}
int32_t  WBT_GetBlockInfo(uint16_t aidBitmap, uint32_t id, const void *s1, void *cb) {
    (void)aidBitmap; (void)id; (void)s1; (void)cb;
    return 0;
}
int32_t  WBT_InitChild(void *cb) { (void)cb; return 0; }
void     WBT_MpChildRecvHook(void *buf, uint16_t len) { (void)buf; (void)len; }
uint32_t WBT_MpChildSendHook(void *buf, uint32_t size) { (void)buf; (void)size; return 0; }
void     WBT_PutUserData(uint16_t port, const void *buf, uint32_t sz, void *cb) { (void)port; (void)buf; (void)sz; (void)cb; }
void     WBT_RequestSync(uint16_t port, void *cb) { (void)port; (void)cb; }
void     WBT_SetOwnAid(uint16_t aid) { (void)aid; }

/* ---- WM (Wireless Manager, 34 symbols) ---- */

int WM_Disable(void *cb) { (void)cb; return 0; }
int WM_Disconnect(void *cb, uint16_t aid) { (void)cb; (void)aid; return 0; }
int WM_Enable(void *cb) { (void)cb; return 0; }
int WM_End(void *cb) { (void)cb; return 0; }
int WM_EndKeySharing(void *cb) { (void)cb; return 0; }
int WM_EndMP(void *cb) { (void)cb; return 0; }
int WM_EndParent(void *cb) { (void)cb; return 0; }
int WM_EndScan(void *cb) { (void)cb; return 0; }
int WM_Finish(void) { return 0; }
int WM_GetAID(void) { return 0; }
uint16_t WM_GetAllowedChannel(void) { return 0x0842u; }
uint16_t WM_GetDispersionBeaconPeriod(void) { return 200u; }
uint16_t WM_GetDispersionScanPeriod(void) { return 50u; }
void *WM_GetSharedDataAddress(void *dsInfo, void *dsDataSet, uint16_t aid) {
    (void)dsInfo; (void)dsDataSet; (void)aid;
    return (void *)g_dummy_wm_shared;
}
int32_t WM_Init(void *wmSysBuf, uint16_t dmaNo) { (void)wmSysBuf; (void)dmaNo; return 0; }
int WM_Initialize(void *wmSysBuf, void *cb, uint16_t dmaNo) { (void)wmSysBuf; (void)cb; (void)dmaNo; return 0; }
int WM_IsBssDescDownloadStation(void *bssDesc) { (void)bssDesc; return 0; }
int WM_MeasureChannel(void *cb, uint16_t ccaMode, uint16_t edThreshold, uint16_t channel, uint16_t measureTime) {
    (void)cb; (void)ccaMode; (void)edThreshold; (void)channel; (void)measureTime;
    return 0;
}
int WM_PowerOff(void *cb) { (void)cb; return 0; }
int WM_PowerOn(void *cb) { (void)cb; return 0; }
int32_t WM_ReadStatus(void *statusBuf) {
    if (statusBuf) {
        memset(statusBuf, 0, 0x40);
    }
    return 0;
}
int WM_Reset(void *cb) { (void)cb; return 0; }
int WM_SetIndCallback(void *cb) { (void)cb; return 0; }
int WM_SetMPDataToPortEx(void *cb, void *arg, const void *sendData, uint16_t sendDataSize, uint16_t destBitmap, uint16_t port, uint16_t prio) {
    (void)cb; (void)arg; (void)sendData; (void)sendDataSize; (void)destBitmap; (void)port; (void)prio;
    return 0;
}
int WM_SetParentParameter(void *cb, void *pparaBuf) { (void)cb; (void)pparaBuf; return 0; }
int WM_SetPortCallback(uint16_t port, void *cb, uint16_t flag) { (void)port; (void)cb; (void)flag; return 0; }
int WM_SetWEPKey(void *cb, uint16_t wepmode, void *wepkey) { (void)cb; (void)wepmode; (void)wepkey; return 0; }
int WM_StartConnectEx(void *cb, void *bssDesc, void *ssid, int powerSave, uint16_t authMode) {
    (void)cb; (void)bssDesc; (void)ssid; (void)powerSave; (void)authMode;
    return 0;
}
int WM_StartDataSharing(void *dsInfo, uint16_t port, uint16_t aidBitmap, uint16_t dataLength, int doubleMode) {
    (void)dsInfo; (void)port; (void)aidBitmap; (void)dataLength; (void)doubleMode;
    return 0;
}
int WM_StartKeySharing(void *cb, void *buf) { (void)cb; (void)buf; return 0; }
int WM_StartMPEx(void *cb, void *recvBuf, uint16_t recvBufSize, void *sendBuf, uint16_t sendBufSize,
                 uint16_t mpFreq, uint16_t defaultRetryCount, int minPollBmpMode,
                 int singlePacketMode, int fixFreqMode, int ignoreFatalError) {
    (void)cb; (void)recvBuf; (void)recvBufSize; (void)sendBuf; (void)sendBufSize;
    (void)mpFreq; (void)defaultRetryCount; (void)minPollBmpMode;
    (void)singlePacketMode; (void)fixFreqMode; (void)ignoreFatalError;
    return 0;
}
int WM_StartParent(void *cb) { (void)cb; return 0; }
int WM_StartScan(void *cb, void *param) { (void)cb; (void)param; return 0; }
int WM_StepDataSharing(void *dsInfo, void *sendData, void *recvData) {
    (void)dsInfo; (void)sendData; (void)recvData;
    return 0;
}
