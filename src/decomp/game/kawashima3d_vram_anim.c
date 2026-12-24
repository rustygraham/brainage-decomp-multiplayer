#include "sdk/nnsys.h"
#include "game/kawashima_3d.h"
#include "sdk/nitro.h"
#include "game/engine.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;
typedef long long s64;


typedef struct FsFile {
    u8 pad0[0x20];
    u32 top;
    u32 bottom;
    u8 pad1[0x1c];
} FsFile;

extern s16 FX_SinCosTable_[];
extern u8 data_020c6760[];
extern u32 data_020c68b8[];
extern s32 data_020c67ec[];
extern const void *data_020c6838;
extern void *g_AppHeapHandle;

extern void GX_ResetBankForSubOBJ(void);
extern void GX_ResetBankForSubBG(void);
extern void GX_ResetBankForTexPltt(void);
extern void GX_ResetBankForTex(void);
extern void GX_ResetBankForOBJ(void);
extern void GX_ResetBankForBG(void);
extern void Kawashima3D_SetAnim(Kawashima3D *c, s32 idx);

void Kawashima3D_SetupVramAndG3(void) {
    Gfx_ResetDisplayMode(3);
    GX_ResetBankForBG();
    GX_ResetBankForOBJ();
    GX_DisableBankForBGExtPltt();
    GX_DisableBankForOBJExtPltt();
    GX_ResetBankForSubBG();
    GX_ResetBankForSubOBJ();
    GX_DisableBankForSubBGExtPltt();
    GX_DisableBankForSubOBJExtPltt();
    GX_ResetBankForTex();
    GX_ResetBankForTexPltt();
    GX_SetBankForBG(2);
    GX_SetBankForOBJ(0x10);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(8);
    GX_SetBankForOBJExtPltt(0x40);
    GX_SetBankForSubBGExtPltt(0x80);
    GX_SetBankForSubOBJExtPltt(0x100);
    GX_SetBankForTex(1);
    GX_SetBankForTexPltt(0x20);
    G3X_SetHOffset(0);
    GX_SetGraphicsMode(1, 0, 1);
    REG_DISP3DCNT = (u16)((REG_DISP3DCNT & ~0x3002) | 2);
    REG_DISP3DCNT = (u16)((REG_DISP3DCNT & ~0x3000) | 0x10);
    REG_SWAP_BUFFERS = 2;
    REG_DISP3DCNT = (u16)(REG_DISP3DCNT & 0xcffbu);
    REG_DISP3DCNT = (u16)((REG_DISP3DCNT & ~0x3000) | 8);
    G3_Shininess(&data_020c6838);
}

void Kawashima3D_SetAnimGroup(Kawashima3D *c, s32 grp) {
    if (grp == c->curGroup) {
        return;
    }
    c->curGroup = grp;
    c->nextAnim = -1;
    Kawashima3D_SetAnim(c, data_020c67ec[grp]);
}

void Kawashima3D_SetAnim(Kawashima3D *c, s32 idx) {
    if (c->curAnim != idx) {
        c->idleTimer = 0;
    }
    if (c->curAnim >= 0) {
        c->blendStep = data_020c68b8[c->curAnim];
    }
    c->curAnim = idx;
    if (c->animSlots[idx].loaded) {
        c->animSlots[idx].anmObj->frame = 0;
    }
}
