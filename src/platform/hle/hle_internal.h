#ifndef BRAINAGE_WEB_HLE_INTERNAL_H
#define BRAINAGE_WEB_HLE_INTERNAL_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* OS / IRQ / Clock hooks */
void hle_os_reset(void);
void hle_os_on_frame_start(void);
void hle_os_fire_vblank(void);
void hle_os_fire_hblank(void);
int  hle_os_was_terminated(void);

/* NitroFS BYOR ROM mounting & diagnostics */
int          hle_fs_mount_rom(const uint8_t *rom_data, uint32_t rom_size);
uint32_t     hle_fs_get_file_count(void);
uint32_t     hle_fs_get_open_count(void);
const char  *hle_fs_get_last_path(void);
uint32_t     hle_fs_get_recent_count(void);
const char  *hle_fs_get_recent_path(uint32_t idx);

/* CARD 256 KiB SRAM save hooks */
void     hle_card_reset(void);
uint8_t *hle_card_get_save_ptr(void);
uint32_t hle_card_get_save_size(void);
int      hle_card_is_save_dirty(void);
void     hle_card_clear_dirty(void);

/* Touch & Keypad input hooks */
void hle_input_reset(void);
void hle_input_set_touch(int down, int x, int y);
void hle_input_set_keys(uint16_t keyinput, uint16_t extkeyin);

/* Heap reset */
void hle_fnd_reset(void);

/* GX state reset */
void hle_gx_reset(void);
void hle_g2d_reset(void);

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_WEB_HLE_INTERNAL_H */
