#include "game/text_engine.h"
#include "game/ui_framework.h"
#include "sdk/nnsys.h"
#include "game/engine.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x290];
    u8 sub290[0x420];
    int f6b0;
    int f6b4;
    int f6b8;
    int f6bc;
    int f6c0;
    int f6c4;
    int f6c8;
    int f6cc;
    int f6d0;
    int f6d4;
    int f6d8;
    int f6dc;
    int f6e0;
    int f6e4;
} SceneObj;

typedef struct {
    int v[4];
} Int4;

extern const Int4 data_020c7c9c;
extern const Int4 data_020c7c8c;

extern void DC_FlushRange(void *buf, u32 size);
extern void MI_DmaFill32(void *src, void *dst, u32 pad, u32 size);
extern void Gfx_CopyBgScrDma(int bg, void *src, void *dst, int off, u32 size);
extern void FileLoader_ReadToBuffer(const char *path, void *dst, u32 size, int arg);
extern void SpeedRankAnim_ResetPositions(SceneObj *s);
extern void SpeedRankAnim_UpdateHitbox(SceneObj *s);
extern void SpeedRankAnim_UpdateRocket(SceneObj *s);
extern void SpeedRankAnim_UpdatePlane(SceneObj *s);
extern void SpeedRankAnim_UpdateTrain(SceneObj *s);
extern void SpeedRankAnim_UpdateCar(SceneObj *s);
extern void SpeedRankAnim_UpdateBicycle(SceneObj *s);
extern void SpeedRankAnim_UpdateWalking(SceneObj *s);
extern int TextBox_ReadU16BE(TextBox *tb, int pos);
extern void NNS_G2dCharCanvasInitForOBJ1D(void *canvas, void *charBase, int w, int h, int bpp);
SceneObj *DebugFillSave_Destroy(SceneObj *s) {
    TouchBtnMgr_Destroy(s->sub290);
    SpriteGroup_Destroy(s);
    return s;
}
