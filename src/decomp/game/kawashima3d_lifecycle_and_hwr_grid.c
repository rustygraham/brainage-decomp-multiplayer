#include "sdk/nnsys.h"
#include "sdk/msl.h"
#include "game/recognition.h"
#include "game/kawashima_3d.h"
#include "game/engine.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;


extern const s32 g_Kawashima3DAnimCount;
extern const char *data_020cc4bc[];
extern const char data_020cc540[];
extern const char data_020cc558[];
extern const char data_020cc55c[];
extern const char data_020cc578[];
extern const char data_020cc588[];

extern void *AppHeap_GetHandle(void);
extern void Kawashima3D_SetupVramAndG3(void);
extern void Kawashima3D_UpdateCamera(Kawashima3D *h);
extern void *Kawashima3D_LoadFile(Kawashima3D *h, const char *name);
extern void *FileLoader_LoadFileAlloc(const char *path, s32 align);
extern void NNS_FndMountArchive(void *ctx, const char *name, void *arc);
extern void NNS_G3dRenderObjInit(void *rdr, void *mdl);
extern void NNS_G3dAnmObjInit(void *obj, void *anm, void *mdl, void *a3);
extern void NNS_G3dResDefaultSetup(void *res);
extern void NNS_G3dFreeAnmObj(void *alloc, void *obj);
extern void *NNS_G3dGetAnmByIdx(void *res, s32 idx);

s32 Hwr_ClassifyStrokeGridCell(HwrGridBox *box, s32 count, HwrPoint16 *pts) {
    s32 min_x = 0xff;
    s32 min_y = 0xff;
    s32 max_x = 0;
    s32 max_y = 0;
    s32 i;
    s32 cx, cy, w, h;
    s32 col, row;
    for (i = 0; i < count; i++, pts++) {
        if (min_x > pts->x) {
            min_x = pts->x;
        }
        if (max_x < pts->x) {
            max_x = pts->x;
        }
        if (min_y > pts->y) {
            min_y = pts->y;
        }
        if (max_y < pts->y) {
            max_y = pts->y;
        }
    }
    cx = (min_x + max_x) / 2;
    cy = (min_y + max_y) / 2;
    w = max_x - min_x;
    h = max_y - min_y;
    if (cx >= box->minX + 0x1b && cx <= box->maxX - 0x1b &&
        cy >= 0x11a - box->maxY && cy <= 0xe4 - box->minY &&
        (w > 0x35 || h > 0x35)) {
        return 9;
    }
    if (cx < box->minX + 0x25) {
        col = 0;
    } else if (cx < box->minX + 0x4a) {
        col = 1;
    } else {
        col = 2;
    }
    if (cy < 0x124 - box->maxY) {
        row = 0;
    } else if (cy < 0x149 - box->maxY) {
        row = 1;
    } else {
        row = 2;
    }
    return row * 3 + col;
}

Kawashima3D *Kawashima3D_Create(Kawashima3D *h, s32 mode) {
    char path[64];
    s32 i;
    u8 *set;
    Kawashima3D_SetupVramAndG3();
    NNS_FndInitAllocatorForFrmHeap(h->allocator, AppHeap_GetHandle(), 4);
    NNS_GfdInitFrmTexVramManager(1, 1);
    NNS_GfdInitFrmPlttVramManager(0x4000, 1);
    h->archiveData = FileLoader_LoadFileAlloc(data_020cc540, 0x10);
    NNS_FndMountArchive(h->archiveCtx, data_020cc558, h->archiveData);
    h->mdlRes = Kawashima3D_LoadFile(h, data_020cc55c);
    NNS_G3dResDefaultSetup(h->mdlRes);
    set = NNS_G3dGetMdlSet(h->mdlRes);
    h->mdl = set + *(u32 *)(set + *(u16 *)(set + 0xe) + 0xc);
    NNS_G3dRenderObjInit(h->renderObj, h->mdl);
    h->animSlots = (Kawashima3DAnimSlot *)AppHeap_AllocArray((u32)(g_Kawashima3DAnimCount * sizeof(Kawashima3DAnimSlot)));
    for (i = 0; i < g_Kawashima3DAnimCount; i++) {
        Kawashima3DAnimSlot *slot = &h->animSlots[i];
        switch (mode) {
        case 0:
            sprintf(path, data_020cc578, data_020cc4bc[i]);
            break;
        case 1:
            sprintf(path, data_020cc588, data_020cc4bc[i]);
            break;
        }
        slot->res = Kawashima3D_LoadFile(h, path);
        slot->loaded = (slot->res != 0) ? 1 : 0;
        if (slot->loaded != 0) {
            slot->anmRes = NNS_G3dGetAnmByIdx(slot->res, 0);
            slot->anmObj = NNS_G3dAllocAnmObj(h->allocator, slot->anmRes, h->mdl);
            NNS_G3dAnmObjInit(slot->anmObj, slot->anmRes, h->mdl, 0);
        }
    }
    NNS_FndUnmountArchive(h->archiveCtx);
    AppHeap_Free(h->archiveData);
    return h;
}

Kawashima3D *Kawashima3D_Destroy(Kawashima3D *h) {
    s32 i;
    for (i = 0; i < g_Kawashima3DAnimCount; i++) {
        Kawashima3DAnimSlot *slot = &h->animSlots[i];
        if (slot->loaded != 0) {
            NNS_G3dFreeAnmObj(h->allocator, slot->anmObj);
            AppHeap_FreeObj(slot->res);
        }
    }
    AppHeap_FreeArray(h->animSlots);
    AppHeap_FreeObj(h->mdlRes);
    return h;
}

void Kawashima3D_ResetState(Kawashima3D *h) {
    s32 i;
    h->fovySin = 0x640;
    h->fovyCos = 0xeba;
    h->aspect = 0x1555;
    h->nearPlane = 0x100;
    h->farPlane = 0xa000;
    h->camTarget.x = 0;
    h->camTarget.y = 0;
    h->camTarget.z = 0;
    h->camPitch = 0;
    h->camYaw = 0;
    h->camRoll = 0xc000;
    h->camDist = 0x4000;
    h->vpX1 = 0;
    h->vpY1 = 0;
    h->vpX2 = 0xff;
    h->vpY2 = 0xbf;
    h->frustumOffX = 0;
    h->frustumOffY = 0;
    h->modelTrans.x = 0;
    h->modelTrans.y = 0;
    h->modelTrans.z = 0;
    h->modelRotX = 0;
    h->modelRotY = 0;
    h->modelRotZ = 0;
    h->modelScale.x = 0x1000;
    h->modelScale.y = 0x1000;
    h->modelScale.z = 0x1000;
    Kawashima3D_UpdateCamera(h);
    for (i = 0; i < g_Kawashima3DAnimCount; i++) {
        Kawashima3DAnimSlot *slot = &h->animSlots[i];
        slot->weight = 0;
        if (slot->attached != 0 && slot->loaded != 0) {
            NNS_G3dRenderObjRemoveAnmObj(h->renderObj, slot->anmObj);
        }
        slot->attached = 0;
    }
    h->blendStep = 0x400;
    h->curAnim = -1;
    h->curGroup = -1;
    h->nextAnim = -1;
    h->queuedAnim = -1;
    h->bobTimer = 0;
    h->idleTimer = 0;
    h->lightIdx = 0;
}
