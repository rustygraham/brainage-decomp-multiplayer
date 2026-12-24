#include "game/engine.h"
#include "sdk/hw_regs.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s32 m[4];
} MtxFx22;

extern void *g_SudokuPuzzleList;

extern void MTX_Rot22_(MtxFx22 *m, s32 sin_v, s32 cos_v);
extern void MTX_Concat22(const MtxFx22 *a, const MtxFx22 *b, MtxFx22 *out);
extern void G2x_SetBGyAffine_(void *reg, const MtxFx22 *m, s32 cx, s32 cy, s32 dx, s32 dy);
extern void SudokuPuzzleList_Destroy(void *p);
extern void *SudokuPuzzleList_Construct(void *p);
extern void Gfx_SetSubBg3Offset(s32 a0, s32 y);
extern void Gfx_SetSubBg0Offset(s32 a0, s32 y);
extern void *AppHeap_AllocEx2(u32 sz, s32 align);

static inline void del_434d8(void *p) {
    if (p != 0) {
        SudokuPuzzleList_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

void SudokuScene_SetBgAffine(void *unused, s32 bg, const MtxFx22 *mtx, s32 x, s32 y) {
    if (g_IsLeftHanded != 0) {
        MtxFx22 rot;
        MTX_Rot22_(&rot, 0, -0x1000);
        MTX_Concat22(&rot, mtx, &rot);
        switch (bg) {
        case 2:
            G2x_SetBGyAffine_((void *)&REG_BG2PA, &rot, 0x80, 0x60, -x, -y);
            break;
        case 3:
            G2x_SetBGyAffine_((void *)&REG_BG3PA, &rot, 0x80, 0x60, -x, -y);
            break;
        }
    } else {
        switch (bg) {
        case 2:
            G2x_SetBGyAffine_((void *)&REG_BG2PA, mtx, 0x80, 0x60, x, y);
            break;
        case 3:
            G2x_SetBGyAffine_((void *)&REG_BG3PA, mtx, 0x80, 0x60, x, y);
            break;
        }
    }
}

void SudokuScene_SetSubBgScrollY(void *unused, s32 y) {
    if (g_IsLeftHanded != 0) {
        Gfx_SetSubBg0Offset(0, -y);
        Gfx_SetSubBg3Offset(0, 0x100 - y);
    } else {
        Gfx_SetSubBg0Offset(0, y);
        Gfx_SetSubBg3Offset(0, y);
    }
}

void *SudokuPuzzleList_Construct(void *p) {
    return p;
}

void SudokuPuzzleList_Destroy(void *p) {
}

void SudokuPuzzleList_AllocGlobal(void) {
    if (g_SudokuPuzzleList == 0) {
        void *p = AppHeap_AllocEx2(0x254, -4);
        if (p != 0) {
            p = SudokuPuzzleList_Construct(p);
        }
        g_SudokuPuzzleList = p;
    }
}

void SudokuPuzzleList_FreeGlobal(void) {
    if (g_SudokuPuzzleList != 0) {
        del_434d8(g_SudokuPuzzleList);
        g_SudokuPuzzleList = 0;
    }
}
