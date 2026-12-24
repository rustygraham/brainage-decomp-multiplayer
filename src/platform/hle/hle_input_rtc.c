/* HLE NitroSDK TP (Touch Panel) and RTC (Real-Time Clock via Emscripten JS). */

#include "hle_internal.h"
#include "nds_mmio.h"
#include <stdint.h>
#include <string.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

typedef struct {
    uint16_t x;
    uint16_t y;
    uint16_t touch;
    uint16_t validity;
} TpData;

typedef struct {
    uint32_t year;   /* 0..99 (2000 + year) */
    uint32_t month;  /* 1..12 */
    uint32_t day;    /* 1..31 */
    uint32_t week;   /* 0=Sun..6=Sat */
} RtcDate;

typedef struct {
    uint32_t hour;   /* 0..23 */
    uint32_t minute; /* 0..59 */
    uint32_t second; /* 0..59 */
} RtcTime;

static TpData g_tp_current;

void hle_input_reset(void) {
    memset(&g_tp_current, 0, sizeof(g_tp_current));
    /* All buttons released (active-low bits = 1), hinge open (bit 15 = 0) */
    NDS_REG16(0x04000130U) = 0x03FFU;
    NDS_REG16(0x027FFFA8U) = 0x007FU;
}

void hle_input_set_touch(int down, int x, int y) {
    if (x < 0) x = 0;
    if (x > 255) x = 255;
    if (y < 0) y = 0;
    if (y > 191) y = 191;
    g_tp_current.x = (uint16_t)x;
    g_tp_current.y = (uint16_t)y;
    g_tp_current.touch = down ? 1u : 0u;
    g_tp_current.validity = 0u;
}

void hle_input_get_touch(int *down, int *x, int *y) {
    if (down) *down = g_tp_current.touch ? 1 : 0;
    if (x)    *x    = (int)g_tp_current.x;
    if (y)    *y    = (int)g_tp_current.y;
}

void hle_input_set_keys(uint16_t keyinput, uint16_t extkeyin) {
    NDS_REG16(0x04000130U) = (uint16_t)(keyinput & 0x03FFu);
    /* Keep bit 15 clear (hinge open) unless explicitly set */
    NDS_REG16(0x027FFFA8U) = extkeyin;
}

/* ---- TP_* ---- */

void TP_Init(void) {
    memset(&g_tp_current, 0, sizeof(g_tp_current));
}

void TP_GetUserInfo(void *cal) {
    if (cal) {
        memset(cal, 0, 8);
    }
}

void TP_SetCalibrateParam(void *cal) {
    (void)cal;
}

void TP_RequestSetStabilityAsync(int32_t retry, int32_t range) {
    (void)retry;
    (void)range;
}

void TP_WaitBusy(int32_t cmd) {
    (void)cmd;
}

void TP_CheckError(int32_t cmd) {
    (void)cmd;
}

void TP_RequestSamplingAsync(void) {
}

int32_t TP_WaitCalibratedResult(TpData *tp) {
    if (tp) {
        *tp = g_tp_current;
    }
    return 0; /* TP_RESULT_SUCCESS */
}

/* ---- RTC_* ---- */

#ifdef __EMSCRIPTEN__
EM_JS(void, js_get_local_datetime, (uint32_t *out7), {
    var d = new Date();
    var y = d.getFullYear() - 2000;
    if (y < 0) y = 0;
    if (y > 99) y = 99;
    HEAPU32[(out7 >> 2) + 0] = y >>> 0;
    HEAPU32[(out7 >> 2) + 1] = (d.getMonth() + 1) >>> 0;
    HEAPU32[(out7 >> 2) + 2] = d.getDate() >>> 0;
    HEAPU32[(out7 >> 2) + 3] = d.getDay() >>> 0;
    HEAPU32[(out7 >> 2) + 4] = d.getHours() >>> 0;
    HEAPU32[(out7 >> 2) + 5] = d.getMinutes() >>> 0;
    HEAPU32[(out7 >> 2) + 6] = d.getSeconds() >>> 0;
});
#else
static void js_get_local_datetime(uint32_t *out7) {
    out7[0] = 26; out7[1] = 1; out7[2] = 1; out7[3] = 4;
    out7[4] = 12; out7[5] = 0; out7[6] = 0;
}
#endif

void RTC_Init(void) {
}

uint32_t RTC_GetDate(void *dst) {
    uint32_t tmp[7];
    RtcDate *d = (RtcDate *)dst;
    js_get_local_datetime(tmp);
    if (d) {
        d->year = tmp[0];
        d->month = tmp[1];
        d->day = tmp[2];
        d->week = tmp[3];
    }
    return 0; /* RTC_RESULT_SUCCESS */
}

uint32_t RTC_GetTime(void *dst) {
    uint32_t tmp[7];
    RtcTime *t = (RtcTime *)dst;
    js_get_local_datetime(tmp);
    if (t) {
        t->hour = tmp[4];
        t->minute = tmp[5];
        t->second = tmp[6];
    }
    return 0; /* RTC_RESULT_SUCCESS */
}
