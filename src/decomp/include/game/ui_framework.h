#ifndef BRAINAGE_GAME_UI_FRAMEWORK_H
#define BRAINAGE_GAME_UI_FRAMEWORK_H

/* Canonical Wave 9c struct layouts for TouchBtnMgr, CanvasState,
 * SpritePanel, SpriteGroup, and HomeMenuScene.
 * Merged verified byte offsets from app_state.h, game_0206664c.c,
 * ui_020681a0.c, and TouchBtnMgr/SpritePanel/SpriteGroup units.
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TouchBtn {
    int id;       /* +0x00 */
    int shape;    /* +0x04 */
    int x;        /* +0x08 */
    int y;        /* +0x0c */
    int w;        /* +0x10 */
    int h;        /* +0x14 */
    int active;   /* +0x18 */
    int regionId; /* +0x1c */
} TouchBtn; /* size: 0x20 */

typedef struct TouchBtnMgr {
    TouchBtn btns[32]; /* +0x000 (0x400 bytes -> 0x400) */
    int curId;         /* +0x400 */
    int prevId;        /* +0x404 */
    int hitRelX;       /* +0x408 */
    int hitRelY;       /* +0x40c */
    int keyId;         /* +0x410 */
    int keyMask;       /* +0x414 */
    int keyEnabled;    /* +0x418 */
    void *canvas;      /* +0x41c */
} TouchBtnMgr; /* size: 0x420 */

typedef struct CanvasState {
    void *sndHandle;                 /* +0x00000 */
    int prevX;                       /* +0x00004 */
    int prevY;                       /* +0x00008 */
    int rectX[8];                    /* +0x0000c */
    int rectY[8];                    /* +0x0002c */
    int rectW[8];                    /* +0x0004c */
    int rectH[8];                    /* +0x0006c */
    int brushSize;                   /* +0x0008c */
    int rectCount;                   /* +0x00090 */
    int sfxPlaying;                  /* +0x00094 */
    int sfxEnabled;                  /* +0x00098 */
    int isDirty;                     /* +0x0009c */
    unsigned char pixelBuf[0x10000]; /* +0x000a0 */
    int color;                       /* +0x100a0 */
    int btnX[12];                    /* +0x100a4 */
    int btnY[12];                    /* +0x100d4 */
    int btnW[12];                    /* +0x10104 */
    int btnH[12];                    /* +0x10134 */
    int btnCount;                    /* +0x10164 */
    int btnTimer[12];                /* +0x10168 */
    unsigned char btnTrig[12];       /* +0x10198 */
    unsigned char btnHeld[12];       /* +0x101a4 */
    TouchBtnMgr *ownerBtnMgr;        /* +0x101b0 */
} CanvasState; /* size: 0x101b4 */

typedef struct SpritePanel {
    unsigned char oamMgr[0x1c]; /* +0x00 */
    void *resources[8];         /* +0x1c */
    void *banks[8];             /* +0x3c */
    void *instances[8];         /* +0x5c */
    int counts[8];              /* +0x7c */
    int charOffsets[8];         /* +0x9c */
    unsigned int enabledMask;   /* +0xbc */
    int target;                 /* +0xc0 */
} SpritePanel; /* size: 0xc4 */

typedef struct SpriteGroup {
    SpritePanel panels[3];          /* +0x000 (0x24c bytes -> 0x24c) */
    int renderPad24c;               /* +0x24c */
    void *renderInst;               /* +0x250 */
    int renderPad254;               /* +0x254 */
    int renderX;                    /* +0x258 */
    int renderY;                    /* +0x25c */
    int scaleX;                     /* +0x260 */
    int scaleY;                     /* +0x264 */
    int renderAnimFlag;             /* +0x268 */
    int renderField26c;             /* +0x26c */
    int renderField270;             /* +0x270 */
    int renderField274;             /* +0x274 */
    int renderField278;             /* +0x278 */
    int renderPal;                  /* +0x27c */
    int renderField280;             /* +0x280 */
    int renderPrio;                 /* +0x284 */
    unsigned short renderRot;       /* +0x288 */
    unsigned short renderAttr28a;   /* +0x28a */
    int mirrorFlag;                 /* +0x28c */
} SpriteGroup; /* size: 0x290 */

typedef struct HomeMenuScene {
    unsigned char pad_000[0x250];  /* +0x000 */
    void *renderInst;              /* +0x250 */
    int pad_254;                   /* +0x254 */
    int renderX;                   /* +0x258 */
    int renderY;                   /* +0x25c */
    unsigned char pad_260[8];      /* +0x260 */
    int renderZ;                   /* +0x268 */
    unsigned char pad_26c[0x24];   /* +0x26c */
    TouchBtnMgr btnMgr;            /* +0x290 */
    int field_6b0;                 /* +0x6b0 */
    int state;                     /* +0x6b4 */
    int timer;                     /* +0x6b8 */
    int field_6bc;                 /* +0x6bc */
    int field_6c0;                 /* +0x6c0 */
    int sel;                       /* +0x6c4 */
    int nextScene;                 /* +0x6c8 */
    int field_6cc;                 /* +0x6cc */
    int field_6d0;                 /* +0x6d0 */
    int field_6d4;                 /* +0x6d4 */
    int field_6d8;                 /* +0x6d8 */
    int field_6dc;                 /* +0x6dc */
    int field_6e0;                 /* +0x6e0 */
    int minYear;                   /* +0x6e4 */
    int minMonth;                  /* +0x6e8 */
    int curYear;                   /* +0x6ec */
    int curMonth;                  /* +0x6f0 */
} HomeMenuScene; /* size: 0x6f4 */

/* SpriteGroup core API */
extern void *SpriteGroup_Construct(void *group);
extern void *SpriteGroup_Destroy(void *group);
extern void SpriteGroup_Init(void *group);
extern void SpriteGroup_LoadSlot(void *group, int panel, int slot,
                                 const void *first, const void *second);
extern void SpriteGroup_UnloadSlot(void *group, int panel, int slot);
extern void SpriteGroup_SelectSprite(void *group, int panel, int slot, int index);
extern void SpriteGroup_SubmitSprite(void *group);
extern void SpriteGroup_FlushPanel(void *group, int selection);
extern void SpriteGroup_SetSlotCharOffset(void *group, int panel, int slot, unsigned int value);
extern void SpriteGroup_ResetSlotAnims(void *group, int panel, int slot);

/* TouchBtnMgr core API */
extern void TouchBtnMgr_Construct(void *mgr);
extern void TouchBtnMgr_Destroy(void *mgr);
extern void TouchBtnMgr_Reset(void *mgr);
extern void TouchBtnMgr_AddButton(void *mgr, int id, int shape,
                                  int x, int y, int w, int h);
extern void TouchBtnMgr_RemoveButton(void *mgr, int id);
extern void TouchBtnMgr_AttachCanvas(void *mgr, void *canvas);
extern int TouchBtnMgr_Update(void *mgr);
extern int TouchBtnMgr_IsTriggered(void *mgr);
extern int TouchBtnMgr_IsHeld(void *mgr);

/* Canvas core API */
extern void *Canvas_Create(void *context);
extern void *Canvas_Destroy(void *context);
extern void Canvas_Init(void *context, int brush_size, unsigned int color, void *destination);
extern void Canvas_AddDrawRect(void *context, int x, int y, int width, int height);
extern void Canvas_Update(void *context);
extern void Canvas_Clear(void *context, void *destination);
extern void *Canvas_GetPixelBuffer(void *context);

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_UI_FRAMEWORK_H */
