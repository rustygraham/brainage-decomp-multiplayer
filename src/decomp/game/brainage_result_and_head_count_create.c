#include "game/ui_framework.h"
#include "game/engine.h"
#include "game/text_engine.h"
#include "game/recognition.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int BOOL;

typedef struct {
    void *f0;
    void *f4;
    void *f8;
    void *fc;
} ResultScene58;

extern const char data_020cce60[];
extern const char data_020cce80[];
extern const char data_020cce94[];
extern const char data_020ccea8[];
extern const char data_020ccecc[];
extern const char data_020ccef0[];
extern const char data_020ccf0c[];
extern const char data_020ccf28[];
extern const char data_020cd260[];
extern const char data_020cd288[];
extern const int g_BrainAgeThresholds_Calc20[];
extern const int g_BrainAgeThresholds_WordMemory[];
extern const int g_BrainAgeThresholds_Stroop[];
extern const int g_BrainAgeThresholds_SpeedCount[];
extern const int g_BrainAgeThresholds_ConnectMaze[];
extern const int g_BrainAgeThresholds_NumberCrunch[];
extern void *g_ActiveSaveSlot;
extern int g_BrainAgeResultStatB;
extern int g_BrainAgeResultStatA;

extern int G2_GetBG0CharPtr(void);
extern int G2_GetBG0ScrPtr(void);
extern void GXS_LoadOBJ(void);
extern void MI_DmaFill32(void *dma, void *dst, int val, u32 size);
extern void OS_SPrintf(const char *buf, const char *fmt, int *a, int *b);
extern int SaveSystem_GetPlayerAge(void *p);
extern void FileLoader_ReadToBuffer(const char *path, void *dst, u32 size, int arg);
extern void *TextMgr_Create(void *p, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, const char *s);

int BrainAgeResult_GetAgeDiffMsgId(void *self, int brainAge) {
    int realAge;
#ifdef AVOID_UB
    int res = 0;
#else
    int res;
#endif
    (void)self;
    realAge = SaveSystem_GetPlayerAge(g_ActiveSaveSlot);
    if (realAge < 20) {
        res = 0x10;
    } else {
        int diff = brainAge - Math_MaxInt(realAge, 20);
        if (diff >= 21) {
            res = 0x58;
        } else if (diff >= 16 && diff <= 20) {
            res = 0x57;
        } else if (diff >= 11 && diff <= 15) {
            res = 0x56;
        } else if (diff >= 6 && diff <= 10) {
            res = 0x55;
        } else if (diff >= 1 && diff <= 5) {
            res = 0x54;
        } else if (diff >= -4 && diff <= 0) {
            res = 0x53;
        } else if (diff >= -9 && diff <= -5) {
            res = 0x52;
        } else if (diff >= -14 && diff <= -10) {
            res = 0x51;
        } else if (diff >= -19 && diff <= -15) {
            res = 0x50;
        } else if (diff <= -20) {
            res = 0x4f;
        }
    }
    return res;
}

void Version_LoadBuildInfo(void) {
    char buf[16];
    u32 sz = Math_MinInt(FileLoader_GetUncompressedSize(data_020ccef0), 15);
    FileLoader_ReadToBuffer(data_020ccf0c, buf, sz, 0);
    buf[15] = 0;
    OS_SPrintf(buf, data_020ccf28, &g_BrainAgeResultStatA, &g_BrainAgeResultStatB);
}

ResultScene58 *HeadCount_Create(ResultScene58 *s) {
    void *p;
    p = AppHeap_AllocObj(0xf8);
    if (p != 0) {
        int a1 = G2_GetBG0CharPtr();
        int a2 = G2_GetBG0ScrPtr();
        p = TextMgr_Create(p, a1, a2, 0xf, 0, 0, 0, 2, 1, data_020cce60);
    }
    s->f0 = p;
    p = AppHeap_AllocObj(0x238);
    if (p != 0) {
        p = HwrMgr_Create(p, 1);
    }
    s->f4 = p;
    p = AppHeap_AllocObj(0x101b4);
    if (p != 0) {
        p = Canvas_Create(p);
    }
    s->f8 = p;
    p = AppHeap_AllocObj(0x290);
    if (p != 0) {
        p = SpriteGroup_Construct(p);
    }
    s->fc = p;
    SpriteGroup_Init(s->fc);
    SpriteGroup_LoadSlot(s->fc, 0, 0, data_020cce80, data_020cce94);
    SpriteGroup_LoadSlot(s->fc, 1, 1, data_020ccea8, data_020ccecc);
    return s;
}

ResultScene58 *BrainAgeResult_Destroy(ResultScene58 *s) {
    void *p;
    SpriteGroup_UnloadSlot(s->fc, 0, 0);
    SpriteGroup_UnloadSlot(s->fc, 1, 1);
    p = s->fc;
    if (p != 0) {
        SpriteGroup_Destroy(p);
        AppHeap_FreeObj(p);
    }
    p = s->f8;
    if (p != 0) {
        Canvas_Destroy(p);
        AppHeap_FreeObj(p);
    }
    p = s->f4;
    if (p != 0) {
        HwrMgr_Destroy(p);
        AppHeap_FreeObj(p);
    }
    p = s->f0;
    if (p != 0) {
        TextMgr_Destroy(p);
        AppHeap_FreeObj(p);
    }
    return s;
}
