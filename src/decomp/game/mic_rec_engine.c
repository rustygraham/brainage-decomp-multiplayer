#include "game/recognition.h"
#include "game/engine.h"
#include "sdk/nitro.h"
typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad00[0x20];
    u32 top;
    u32 bottom;
    u8 pad28[0x1c];
} FSFile;

extern const s32 data_020c693c[];
extern const u32 data_020c694c[];
extern const s32 data_020c6964[];
extern const s32 data_020c6990[];
extern const char *data_020cc73c[];
extern const char *data_020cc750[];
extern const char *data_020cc768[];
extern const char *data_020cc798[];
extern const char data_020cc80c[];
extern const char data_020cc814[];
extern const char data_020cc818[];
extern const char data_020cc820[];
extern const char data_020cc824[];
extern const char data_020cc82c[];
extern const char data_020cc830[];
extern MicRec *g_MicRecInstance;

extern s32 sprintf(char *dst, const char *fmt, ...);
extern void *AppHeap_AllocEx(u32 sz, s32 align);
extern void MicRec_AsrCallback(void);
extern int MicRec_Stop(MicRec *s);
extern int MicRec_Start(MicRec *s, s32 target);
extern s32 Asr_GetRequiredWorkSize(void);
extern int Asr_FinalizeEngine(void *p);
extern int Asr_InitEngine(s32 a0, MicModelEntry *models, s32 n, void *work, void *buf);
extern int Asr_CloseMic(void);
extern int Asr_OpenMic(void (*cb)(void), u16 *out);

MicRec *MicRec_Create(MicRec *s, s32 disabled) {
    g_MicRecInstance = s;
    s->disabled = disabled;
    if (s->disabled == 0) {
        u16 tmp;
        char path[0x40];
        FSFile f;
        s32 i;

        s->grammar = (char *)AppHeap_AllocArray(0x800);
        s->param = (MicParam *)AppHeap_AllocObj(8);
        s->res = (MicRecResult *)AppHeap_AllocObj(0x2a);
        s->models = (MicModelEntry *)AppHeap_AllocArray(0x48);
        s->work = AppHeap_AllocEx(0x6400, 0x20);
        s->engineCtx = AppHeap_AllocArray(0x64);
        s->cbDone = 0;
        Asr_OpenMic(MicRec_AsrCallback, &tmp);
        while (s->cbDone == 0) {
        }
        for (i = 0; i < 6; i++) {
            MicModelEntry *e = &s->models[i];
            FS_InitFile(&f);
            sprintf(path, data_020cc830, data_020cc750[i]);
            FS_OpenFile(&f, path);
            e->id = data_020c694c[i];
            e->size = f.bottom - f.top;
            if (e->size != 0) {
                e->data = AppHeap_AllocArray(e->size);
                FS_ReadFile(&f, e->data, e->size);
            } else {
                e->data = 0;
            }
            FS_CloseFile(&f);
        }
        s->asrBuf = AppHeap_AllocArray((u32)(((Asr_GetRequiredWorkSize() >> 1) + 1) << 1));
        Asr_InitEngine(3, s->models, 6, s->work, s->asrBuf);
    }
    return s;
}

MicRec *MicRec_Destroy(MicRec *s) {
    MicRec_Stop(s);
    Asr_FinalizeEngine(s->engineCtx);
    Asr_CloseMic();
    if (s->disabled == 0) {
        s32 i;
        AppHeap_FreeArray(s->asrBuf);
        for (i = 0; i < 6; i++) {
            if (s->models[i].data != 0) {
                AppHeap_FreeArray(s->models[i].data);
            }
        }
        AppHeap_FreeArray(s->engineCtx);
        AppHeap_FreeArray(s->work);
        AppHeap_FreeArray(s->models);
        AppHeap_FreeObj(s->res);
        AppHeap_FreeObj(s->param);
        AppHeap_FreeArray(s->grammar);
    }
    g_MicRecInstance = 0;
    return s;
}

void MicRec_SetMode(MicRec *s, s32 mode) {
    s->mode = mode;
    s->target = -1;
    s->running = 0;
    s->lastStr = 0;
    if (s->disabled != 0) {
        return;
    }
    s->param->f00 = 3;
    s->param->f02 = 1000;
    s->param->f04 = 1000;
    s->f2e = 0;
    switch (s->mode) {
    case 0: {
        char *p = s->grammar;
        s32 i = 0;
        s->strTbl = 0;
        s->idTbl = 0;
        s->strTbl = data_020cc798;
        s->idTbl = data_020c6990;
        while (s->strTbl[i] != 0) {
            p += sprintf(p, data_020cc80c, i + 1, s->strTbl[i]) + 1;
            s->f2e++;
            i++;
        }
#ifdef AVOID_UB
        sprintf(p, "%s", data_020cc814);
#else
        sprintf(p, data_020cc814);
#endif
        s->param->f06 = 100;
        break;
    }
    case 1: {
        char *p = s->grammar;
        s32 i = 0;
        s->strTbl = 0;
        s->idTbl = 0;
        s->strTbl = data_020cc768;
        s->idTbl = data_020c6964;
        while (s->strTbl[i] != 0) {
            p += sprintf(p, data_020cc818, i + 1, s->strTbl[i]) + 1;
            s->f2e++;
            i++;
        }
#ifdef AVOID_UB
        sprintf(p, "%s", data_020cc820);
#else
        sprintf(p, data_020cc820);
#endif
        s->param->f06 = 200;
        break;
    }
    case 2: {
        char *p = s->grammar;
        s32 i = 0;
        s->strTbl = 0;
        s->strTbl = data_020cc73c;
        s->idTbl = data_020c693c;
        while (s->strTbl[i] != 0) {
            p += sprintf(p, data_020cc824, i + 1, s->strTbl[i]) + 1;
            s->f2e++;
            i++;
        }
#ifdef AVOID_UB
        sprintf(p, "%s", data_020cc82c);
#else
        sprintf(p, data_020cc82c);
#endif
        s->param->f06 = 200;
        break;
    }
    }
}

s32 MicRec_PollResult(MicRec *s) {
    s32 ret = -1;
    if (s->disabled == 0 && s->cbEvent != 0) {
        if (s->cbEvent == 2) {
            if (s->res->indices[0] >= 1 && s->res->count > 0) {
                switch (s->mode) {
                case 0:
                    ret = s->idTbl[s->res->indices[0] - 1];
                    s->lastStr = s->strTbl[s->res->indices[0] - 1];
                    break;
                case 1: {
                    s32 i;
                    for (i = 0; i < s->res->count && i < 2; i++) {
                        if (s->target == s->idTbl[s->res->indices[i] - 1]) {
                            ret = s->target;
                            s->lastStr = s->strTbl[s->res->indices[i] - 1];
                            break;
                        }
                    }
                    if (ret == -1) {
                        ret = s->idTbl[s->res->indices[0] - 1];
                        s->lastStr = s->strTbl[s->res->indices[0] - 1];
                    }
                    break;
                }
                case 2:
                    if (s->res->score >= 0xf) {
                        ret = s->idTbl[s->res->indices[0] - 1];
                        s->lastStr = s->strTbl[s->res->indices[0] - 1];
                    }
                    break;
                }
            } else {
                ret = 0;
            }
        }
        if (s->running != 0) {
            s->running = 0;
            MicRec_Start(s, s->target);
        }
    }
    return ret;
}
