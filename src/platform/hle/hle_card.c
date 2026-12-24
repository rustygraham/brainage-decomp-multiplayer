/* HLE NitroSDK CARD backup SRAM (256 KiB = 0x40000 bytes, 0xFF blank init). */

#include "hle_internal.h"
#include <stdint.h>
#include <string.h>

#define CARD_SAVE_SIZE 0x40000u

static uint8_t  g_card_sram[CARD_SAVE_SIZE];
static int      g_card_initialized = 0;
static int      g_card_dirty = 0;
static uint32_t g_card_backup_type = 0x1202u; /* FLASH 2Mbits (low byte 2) */
static void (*g_card_pulled_out_cb)(void) = 0;

void hle_card_reset(void) {
    memset(g_card_sram, 0xFF, sizeof(g_card_sram));
    g_card_initialized = 1;
    g_card_dirty = 0;
    g_card_backup_type = 0x1202u;
    g_card_pulled_out_cb = 0;
}

uint8_t *hle_card_get_save_ptr(void) {
    if (!g_card_initialized) {
        hle_card_reset();
    }
    return g_card_sram;
}

uint32_t hle_card_get_save_size(void) {
    return CARD_SAVE_SIZE;
}

int hle_card_is_save_dirty(void) {
    return g_card_dirty;
}

void hle_card_clear_dirty(void) {
    g_card_dirty = 0;
}

void CARD_Init(void) {
    if (!g_card_initialized) {
        hle_card_reset();
    }
}

void CARD_IdentifyBackup(uint32_t val) {
    g_card_backup_type = val;
}

uint32_t CARD_GetCurrentBackupType(void) {
    return g_card_backup_type;
}

void CARD_LockBackup(uint16_t lock_id) {
    (void)lock_id;
}

void CARD_UnlockBackup(uint16_t lock_id) {
    (void)lock_id;
}

void CARD_SetPulledOutCallback(void (*fn)(void)) {
    g_card_pulled_out_cb = fn;
}

int32_t CARD_IsPulledOut(void) {
    return 0;
}

void CARD_TerminateForPulledOut(void) {
}

int CARDi_ReadBackup(uint32_t src, void *dst, uint32_t len, void *cb, void *arg, int is_async) {
    (void)is_async;
    if (!g_card_initialized) {
        hle_card_reset();
    }
    if (!dst || src > CARD_SAVE_SIZE || len > CARD_SAVE_SIZE - src) {
        return 0;
    }
    memcpy(dst, g_card_sram + src, len);
    if (cb) {
        void (*fn)(void *) = (void (*)(void *))cb;
        fn(arg);
    }
    return 1;
}

int CARDi_WriteBackup(uint32_t dst, const void *src, uint32_t len, void *cb, void *arg, int is_async) {
    (void)is_async;
    if (!g_card_initialized) {
        hle_card_reset();
    }
    if (!src || dst > CARD_SAVE_SIZE || len > CARD_SAVE_SIZE - dst) {
        return 0;
    }
    memcpy(g_card_sram + dst, src, len);
    g_card_dirty = 1;
    if (cb) {
        void (*fn)(void *) = (void (*)(void *))cb;
        fn(arg);
    }
    return 1;
}
