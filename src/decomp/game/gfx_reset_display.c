#include "sdk/hw_regs.h"
typedef unsigned short u16;
typedef unsigned int u32;
typedef volatile u16 vu16;
typedef volatile u32 vu32;

#ifdef __cplusplus
extern "C" {
#endif

extern void GX_ResetBankForBG(void);
extern void GX_ResetBankForOBJ(void);
extern void GX_DisableBankForBGExtPltt(void);
extern void GX_DisableBankForOBJExtPltt(void);
extern void GX_ResetBankForTex(void);
extern void GX_ResetBankForTexPltt(void);

extern void G2x_SetBlendAlpha_(vu16 *reg, int plane1, int plane2, int ev1, int ev2);
extern void G2x_SetBlendBrightness_(vu16 *reg, int plane, int brightness);

extern void GX_SetBankForBG(u32 vram);
extern void GX_SetBankForOBJ(u32 vram);
extern void GX_SetBankForBGExtPltt(u32 vram);
extern void GX_SetBankForOBJExtPltt(u32 vram);
extern void GX_SetGraphicsMode(u32 dispMode, u32 bgMode, u32 bg0_2d3d);

extern void Gfx_SetMainBg0Offset(int x, int y);
extern void G3X_SetHOffset(int offset);
extern void Gfx_SetMainBg1Offset(int x, int y);
extern void Gfx_SetMainBg2Offset(int x, int y);
extern void Gfx_SetMainBg3Offset(int x, int y);

extern void GX_ResetBankForSubBG(void);
extern void GX_ResetBankForSubOBJ(void);
extern void GX_DisableBankForSubBGExtPltt(void);
extern void GX_DisableBankForSubOBJExtPltt(void);

extern void GX_SetBankForSubBG(u32 vram);
extern void GX_SetBankForSubOBJ(u32 vram);
extern void GX_SetBankForSubBGExtPltt(u32 vram);
extern void GX_SetBankForSubOBJExtPltt(u32 vram);

extern void Gfx_SetSubBg0Offset(int x, int y);
extern void Gfx_SetSubBg1Offset(int x, int y);
extern void Gfx_SetSubBg2Offset(int x, int y);
extern void Gfx_SetSubBg3Offset(int x, int y);

#define reg_GX_DISPCNT  (REG_DISPCNT)
#define reg_G2_BG0CNT   (REG_BG0CNT)
#define reg_G2_BG1CNT   (REG_BG1CNT)
#define reg_G2_BG2CNT   (REG_BG2CNT)
#define reg_G2_BG3CNT   (REG_BG3CNT)
#define reg_G2_BLDCNT   (REG_BLDCNT)
#define reg_GX_POWCNT   (REG_POWCNT1)

#define reg_GXS_DB_DISPCNT (REG_DISPCNT_SUB)
#define reg_G2S_DB_BG0CNT  (REG_BG0CNT_SUB)
#define reg_G2S_DB_BG1CNT  (REG_BG1CNT_SUB)
#define reg_G2S_DB_BG2CNT  (REG_BG2CNT_SUB)
#define reg_G2S_DB_BG3CNT  (REG_BG3CNT_SUB)
#define reg_G2S_DB_BLDCNT  (REG_BLDCNT_SUB)

static inline void GX_SetVisiblePlane(int plane) { reg_GX_DISPCNT = (u32)((reg_GX_DISPCNT & ~0x1f00) | (plane << 8)); }
static inline void GXS_SetVisiblePlane(int plane) { reg_GXS_DB_DISPCNT = (u32)((reg_GXS_DB_DISPCNT & ~0x1f00) | (plane << 8)); }
static inline void GX_SetVisibleWnd(int wnd) { reg_GX_DISPCNT = (u32)((reg_GX_DISPCNT & ~0xe000) | (wnd << 13)); }
static inline void GXS_SetVisibleWnd(int wnd) { reg_GXS_DB_DISPCNT = (u32)((reg_GXS_DB_DISPCNT & ~0xe000) | (wnd << 13)); }
static inline void GX_SetBGScrOffset(int offset) { reg_GX_DISPCNT = (u32)((reg_GX_DISPCNT & ~0x38000000) | (offset << 27)); }
static inline void GX_SetBGCharOffset(int offset) { reg_GX_DISPCNT = (u32)((reg_GX_DISPCNT & ~0x07000000) | (offset << 24)); }
static inline void GX_SetOBJVRamModeChar(u32 mode) { reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | mode; }
static inline void GXS_SetOBJVRamModeChar(u32 mode) { reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & 0xffcfffef) | mode; }
static inline void G2_SetBG0Priority(int p) { reg_G2_BG0CNT = (u16)((reg_G2_BG0CNT & ~3) | p); }
static inline void G2_SetBG1Priority(int p) { reg_G2_BG1CNT = (u16)((reg_G2_BG1CNT & ~3) | p); }
static inline void G2_SetBG2Priority(int p) { reg_G2_BG2CNT = (u16)((reg_G2_BG2CNT & ~3) | p); }
static inline void G2_SetBG3Priority(int p) { reg_G2_BG3CNT = (u16)((reg_G2_BG3CNT & ~3) | p); }
static inline void G2S_SetBG0Priority(int p) { reg_G2S_DB_BG0CNT = (u16)((reg_G2S_DB_BG0CNT & ~3) | p); }
static inline void G2S_SetBG1Priority(int p) { reg_G2S_DB_BG1CNT = (u16)((reg_G2S_DB_BG1CNT & ~3) | p); }
static inline void G2S_SetBG2Priority(int p) { reg_G2S_DB_BG2CNT = (u16)((reg_G2S_DB_BG2CNT & ~3) | p); }
static inline void G2S_SetBG3Priority(int p) { reg_G2S_DB_BG3CNT = (u16)((reg_G2S_DB_BG3CNT & ~3) | p); }
static inline void G2_SetBG0Control(int ss, int cm, int sb, int cb, int ep) { reg_G2_BG0CNT = (u16)((reg_G2_BG0CNT & 0x43) | (ss << 14) | (cm << 7) | (sb << 8) | (cb << 2) | (ep << 13)); }
static inline void G2_SetBG1Control(int ss, int cm, int sb, int cb, int ep) { reg_G2_BG1CNT = (u16)((reg_G2_BG1CNT & 0x43) | (ss << 14) | (cm << 7) | (sb << 8) | (cb << 2) | (ep << 13)); }
static inline void G2_SetBG2Control(int ss, int cm, int sb, int cb, int ep) { reg_G2_BG2CNT = (u16)((reg_G2_BG2CNT & 0x43) | (ss << 14) | (cm << 7) | (sb << 8) | (cb << 2) | (ep << 13)); }
static inline void G2_SetBG3Control(int ss, int cm, int sb, int cb, int ep) { reg_G2_BG3CNT = (u16)((reg_G2_BG3CNT & 0x43) | (ss << 14) | (cm << 7) | (sb << 8) | (cb << 2) | (ep << 13)); }
static inline void G2S_SetBG0Control(int ss, int cm, int sb, int cb, int ep) { reg_G2S_DB_BG0CNT = (u16)((reg_G2S_DB_BG0CNT & 0x43) | (ss << 14) | (cm << 7) | (sb << 8) | (cb << 2) | (ep << 13)); }
static inline void G2S_SetBG1Control(int ss, int cm, int sb, int cb, int ep) { reg_G2S_DB_BG1CNT = (u16)((reg_G2S_DB_BG1CNT & 0x43) | (ss << 14) | (cm << 7) | (sb << 8) | (cb << 2) | (ep << 13)); }
static inline void G2S_SetBG2Control(int ss, int cm, int sb, int cb, int ep) { reg_G2S_DB_BG2CNT = (u16)((reg_G2S_DB_BG2CNT & 0x43) | (ss << 14) | (cm << 7) | (sb << 8) | (cb << 2) | (ep << 13)); }
static inline void G2S_SetBG3Control(int ss, int cm, int sb, int cb, int ep) { reg_G2S_DB_BG3CNT = (u16)((reg_G2S_DB_BG3CNT & 0x43) | (ss << 14) | (cm << 7) | (sb << 8) | (cb << 2) | (ep << 13)); }
static inline void G2_SetBlendAlpha(int p1, int p2, int e1, int e2) { G2x_SetBlendAlpha_(&reg_G2_BLDCNT, p1, p2, e1, e2); }
static inline void G2_SetBlendBrightness(int p, int b) { G2x_SetBlendBrightness_(&reg_G2_BLDCNT, p, b); }
static inline void G2S_SetBlendAlpha(int p1, int p2, int e1, int e2) { G2x_SetBlendAlpha_(&reg_G2S_DB_BLDCNT, p1, p2, e1, e2); }
static inline void G2S_SetBlendBrightness(int p, int b) { G2x_SetBlendBrightness_(&reg_G2S_DB_BLDCNT, p, b); }
static inline void GX_SetDispSelect(int sel) { reg_GX_POWCNT = (u16)((reg_GX_POWCNT & ~0x8000) | (sel << 15)); }

void Gfx_ResetDisplayMode(u32 flags) {
    if (flags & 1) {
        GX_SetVisiblePlane(0);
        GX_SetVisibleWnd(0);
        GX_SetBGScrOffset(0);
        GX_SetBGCharOffset(0);

        GX_ResetBankForBG();
        GX_ResetBankForOBJ();
        GX_DisableBankForBGExtPltt();
        GX_DisableBankForOBJExtPltt();
        GX_ResetBankForTex();
        GX_ResetBankForTexPltt();

        G2_SetBG0Priority(0);
        G2_SetBG1Priority(1);
        G2_SetBG2Priority(2);
        G2_SetBG3Priority(3);

        reg_G2_BLDCNT = 0;
        G2_SetBlendAlpha(0, 0, 16, 0);
        G2_SetBlendBrightness(0, 0);

        GX_SetVisiblePlane(0);
        GX_SetVisibleWnd(0);

        GX_SetBankForBG(1);
        GX_SetBankForOBJ(2);
        GX_SetBankForBGExtPltt(0x20);
        GX_SetBankForOBJExtPltt(0x40);
        GX_SetGraphicsMode(1, 0, 0);

        G2_SetBG0Control(0, 0, 0, 1, 0);
        G2_SetBG1Control(0, 0, 1, 3, 0);
        G2_SetBG2Control(0, 0, 2, 5, 0);
        G2_SetBG3Control(0, 0, 3, 7, 0);

        if ((reg_GX_DISPCNT & 8) == 0) {
            Gfx_SetMainBg0Offset(0, 0);
        } else {
            G3X_SetHOffset(0);
        }
        Gfx_SetMainBg1Offset(0, 0);
        Gfx_SetMainBg2Offset(0, 0);
        Gfx_SetMainBg3Offset(0, 0);

        GX_SetOBJVRamModeChar(0);
    }

    if (flags & 2) {
        GXS_SetVisiblePlane(0);
        GXS_SetVisibleWnd(0);

        GX_ResetBankForSubBG();
        GX_ResetBankForSubOBJ();
        GX_DisableBankForSubBGExtPltt();
        GX_DisableBankForSubOBJExtPltt();

        G2S_SetBG0Priority(0);
        G2S_SetBG1Priority(1);
        G2S_SetBG2Priority(2);
        G2S_SetBG3Priority(3);

        reg_G2S_DB_BLDCNT = 0;
        G2S_SetBlendAlpha(0, 0, 16, 0);
        G2S_SetBlendBrightness(0, 0);

        GXS_SetVisiblePlane(0);
        GXS_SetVisibleWnd(0);
        GXS_SetOBJVRamModeChar(0);

        GX_SetBankForSubBG(4);
        GX_SetBankForSubOBJ(8);
        GX_SetBankForSubBGExtPltt(0x80);
        GX_SetBankForSubOBJExtPltt(0x100);

        G2S_SetBG0Control(0, 0, 0, 1, 0);
        G2S_SetBG1Control(0, 0, 1, 3, 0);
        G2S_SetBG2Control(0, 0, 2, 5, 0);
        G2S_SetBG3Control(0, 0, 3, 7, 0);

        Gfx_SetSubBg0Offset(0, 0);
        Gfx_SetSubBg1Offset(0, 0);
        Gfx_SetSubBg2Offset(0, 0);
        Gfx_SetSubBg3Offset(0, 0);

        GXS_SetOBJVRamModeChar(0);
    }

    if (flags == 3) {
        GX_SetDispSelect(1);
    }
}

#ifdef __cplusplus
}
#endif
