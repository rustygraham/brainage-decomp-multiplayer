#include "sdk/nitro.h"
#include "game/kawashima_3d.h"
#include "game/engine.h"
#include "sdk/nnsys.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef signed long long s64;
typedef volatile u32 vu32;

typedef struct {
    s32 x;
    s32 y;
    s32 z;
} VecFx32;

typedef struct {
    s32 m[3][3];
} MtxFx33;

typedef struct {
    s32 m[4][3];
} MtxFx43;

typedef struct {
    s32 m[4][4];
} MtxFx44;


typedef struct {
    u8 r;
    u8 g;
    u8 b;
} ColorRGB;

typedef struct {
    u8 pad_00[0x08];
    MtxFx44 projMtx;
    u8 pad_48[0x04];
    MtxFx43 cameraMtx;
    u8 pad_7c[0x24];
    u32 prmViewPort;
    u8 pad_a4[0x18];
    MtxFx33 baseRot;
    u8 pad_e0[0x1c];
    u32 flag;
    u8 pad_100[0x140];
    VecFx32 camPos;
    VecFx32 camUp;
    VecFx32 camTarget;
} NnsG3dGlb;

extern const s32 g_Kawashima3DAnimCount;
extern const ColorRGB data_020c6754[];
extern const u8 data_020c6774[];
extern const u8 data_020c6798[];
extern const VecFx32 data_020c67bc[];
extern const s16 FX_SinCosTable_[];
extern NnsG3dGlb NNS_G3dGlb;

extern void Kawashima3D_SetAnimGroup(Kawashima3D *c, s32 grp);
extern void NNS_G3dRenderObjAddAnmObj(void *r, Kawashima3DAnmObj *anm);
extern void Kawashima3D_SetAnim(Kawashima3D *c, s32 idx);
extern void Kawashima3D_UpdateCamera(Kawashima3D *c);
extern void G3i_FrustumW_(s32 t, s32 b, s32 l, s32 r, s32 n, s32 f, s32 scaleW, s32 draw, MtxFx44 *mtx);
extern void G3i_LookAt_(const VecFx32 *camPos, const VecFx32 *camUp, const VecFx32 *target, s32 draw, MtxFx43 *mtx);
extern void VEC_Normalize(const VecFx32 *pSrc, VecFx32 *pDst);
extern void NNS_G3dGlbSetBaseScale(const VecFx32 *v);
extern void MTX_RotX33_(MtxFx33 *pDst, s32 sinVal, s32 cosVal);
extern void MTX_RotY33_(MtxFx33 *pDst, s32 sinVal, s32 cosVal);
extern void MTX_Concat33(const MtxFx33 *a, const MtxFx33 *b, MtxFx33 *ab);
extern void MTX_RotZ33_(MtxFx33 *pDst, s32 sinVal, s32 cosVal);
extern void NNS_G3dGlbSetBaseTrans(const VecFx32 *v);
extern void DC_FlushAll(void);
extern void NNS_G3dDraw(void *ro);

static inline s32 FX_Mul(s32 v1, s32 v2) {
    return (s32)(((s64)v1 * v2 + 0x800) >> 12);
}

static inline s16 FX_SinIdx(s32 idx) {
    return FX_SinCosTable_[(idx >> 4) * 2];
}

static inline s16 FX_CosIdx(s32 idx) {
    return FX_SinCosTable_[(idx >> 4) * 2 + 1];
}

void Kawashima3D_UpdateAndRender(Kawashima3D *c) {
    s32 rem;
    s32 top;
    s32 right;
    s32 offX;
    s32 offY;
    VecFx32 lightVec;
    MtxFx33 mtxA;
    MtxFx33 mtxB;
    VecFx32 trans;

    if (c->curAnim >= 0 && data_020c6774[c->curAnim] != 0) {
        c->bobTimer++;
    }

    if (c->curAnim == 2 || c->curAnim == 12 || c->curAnim == 14) {
        c->idleTimer++;
        if (c->idleTimer >= 120) {
            if (c->curAnim == 2) {
                Kawashima3D_SetAnimGroup(c, 3);
            } else {
                Kawashima3D_SetAnimGroup(c, 0);
            }
        }
    }

    rem = 0;
    if (c->curAnim >= 0) {
        Kawashima3DAnimSlot *e = &c->animSlots[c->curAnim];
        e->weight += c->blendStep;
        if (e->weight > 0x1000) {
            e->weight = 0x1000;
        }
        rem = 0x1000 - e->weight;
    }

    if (rem > 0) {
        s32 i;
        s32 sum = 0;
        for (i = 0; i < g_Kawashima3DAnimCount; i++) {
            s32 w = c->animSlots[i].weight;
            if (w > 0 && i != c->curAnim) {
                sum += w;
            }
        }
        if (sum > 0) {
            s32 scale = FX_Div(rem, sum);
            s32 j;
            for (j = 0; j < g_Kawashima3DAnimCount; j++) {
                if (c->animSlots[j].weight > 0 && j != c->curAnim) {
                    if (c->animSlots[j].weight < 100) {
                        c->animSlots[j].weight = 0;
                    } else {
                        c->animSlots[j].weight = FX_Mul(c->animSlots[j].weight, scale);
                    }
                }
            }
        }
    } else {
        s32 i;
        for (i = 0; i < g_Kawashima3DAnimCount; i++) {
            if (i != c->curAnim) {
                c->animSlots[i].weight = 0;
            }
        }
    }

    {
        s32 i;
        for (i = 0; i < g_Kawashima3DAnimCount; i++) {
            Kawashima3DAnimSlot *e = &c->animSlots[i];
            if (e->weight > 0 && e->loaded != 0) {
                if (e->attached == 0) {
                    NNS_G3dRenderObjAddAnmObj(c->renderObj, e->anmObj);
                    e->attached = 1;
                } else {
                    e->anmObj->frame += 0x1000;
                    if (e->anmObj->frame >= ((s32)e->anmObj->resAnm->numFrame << 12)) {
                        if (c->curAnim == i && c->nextAnim >= 0) {
                            e->anmObj->frame = 0;
                            Kawashima3D_SetAnimGroup(c, c->nextAnim);
                            c->nextAnim = c->queuedAnim;
                            c->queuedAnim = -1;
                        } else if (data_020c6798[i] != 0) {
                            e->anmObj->frame = 0;
                        } else {
                            e->anmObj->frame -= 0x1000;
                            if (c->curAnim == i) {
                                s32 next = 1;
                                c->curGroup = 1;
                                if (c->curAnim == 10) {
                                    c->curGroup = 11;
                                    next = 18;
                                } else if (c->curAnim == 11) {
                                    next = 19;
                                    c->curGroup = 11;
                                } else if (c->curAnim == 32) {
                                    next = 27;
                                    c->curGroup = 16;
                                }
                                Kawashima3D_SetAnim(c, next);
                            }
                        }
                    }
                }
                e->anmObj->ratio = e->weight;
            } else {
                if (e->attached != 0) {
                    NNS_G3dRenderObjRemoveAnmObj(c->renderObj, e->anmObj);
                    e->attached = 0;
                }
            }
        }
    }

    G3X_Reset();
    G3X_ResetMtxStack();
    Kawashima3D_UpdateCamera(c);

    top = FX_Div(FX_Mul(c->nearPlane, c->fovySin), c->fovyCos);
    right = FX_Mul(top, c->aspect);
    offX = c->frustumOffX;
    offY = c->frustumOffY;
    if (g_IsLeftHanded != 0) {
        offX = -offX;
        offY = -offY;
    }

    G3i_FrustumW_(top - offY, -(top + offY), offX - right, right + offX,
                  c->nearPlane, c->farPlane, 0x1000, 0, &NNS_G3dGlb.projMtx);
    NNS_G3dGlb.flag &= ~0x50;

    NNS_G3dGlb.camPos.x = c->camPos.x;
    NNS_G3dGlb.camPos.y = c->camPos.y;
    NNS_G3dGlb.camPos.z = c->camPos.z;
    NNS_G3dGlb.camUp.x = c->camUp.x;
    NNS_G3dGlb.camUp.y = c->camUp.y;
    NNS_G3dGlb.camUp.z = c->camUp.z;
    NNS_G3dGlb.camTarget.x = c->camTarget.x;
    NNS_G3dGlb.camTarget.y = c->camTarget.y;
    NNS_G3dGlb.camTarget.z = c->camTarget.z;
    G3i_LookAt_((const VecFx32 *)&c->camPos, (const VecFx32 *)&c->camUp, (const VecFx32 *)&c->camTarget, 0, &NNS_G3dGlb.cameraMtx);
    NNS_G3dGlb.flag &= ~0xe8;

    NNS_G3dGlb.prmViewPort = c->vpX1 | (c->vpY1 << 8) | (c->vpX2 << 16) | (c->vpY2 << 24);

    VEC_Normalize(&data_020c67bc[c->lightIdx], &lightVec);
    NNS_G3dGlbLightVector(0, (s16)lightVec.x, (s16)lightVec.y, (s16)lightVec.z);

    NNS_G3dGlbLightColor(0, (u16)(data_020c6754[c->lightIdx].r |
                           (data_020c6754[c->lightIdx].g << 5) |
                           (data_020c6754[c->lightIdx].b << 10)));

    NNS_G3dGlbSetBaseScale((const VecFx32 *)&c->modelScale);

    MTX_RotX33_(&mtxA, FX_SinIdx(c->modelRotX), FX_CosIdx(c->modelRotX));
    MTX_RotY33_(&mtxB, FX_SinIdx(c->modelRotY), FX_CosIdx(c->modelRotY));
    MTX_Concat33(&mtxA, &mtxB, &mtxA);
    MTX_RotZ33_(&mtxB, FX_SinIdx(c->modelRotZ), FX_CosIdx(c->modelRotZ));
    MTX_Concat33(&mtxA, &mtxB, &mtxA);

    MI_Copy36B(&mtxA, &NNS_G3dGlb.baseRot);
    NNS_G3dGlb.flag &= ~0xa4;

    trans.x = c->modelTrans.x;
    trans.y = c->modelTrans.y;
    trans.z = c->modelTrans.z;
    trans.y += FX_Mul(c->modelScale.y, (FX_SinIdx(((c->bobTimer % 80) * 0xffff) / 80) * 3) / 64);
    NNS_G3dGlbSetBaseTrans(&trans);

    NNS_G3dGlbFlushP();
    DC_FlushAll();
    NNS_G3dDraw(c->renderObj);
    NNS_G3dGeFlushBuffer();
    REG_SWAP_BUFFERS = 2;
}
