#ifndef BRAINAGE_GAME_MENUS_H
#define BRAINAGE_GAME_MENUS_H

/* Canonical Wave 5 struct layouts for Options, QuickPlay, SudokuSelect, and ReadingAloud scenes.
 * Merged verified byte offsets from game_0203cc3c.c, game_0203e60c.c,
 * menu_0203e988.c, game_02041a2c.c, game_020497f8.c, ui_02085120.c, and ui_02085ba8.c.
 */

#ifdef __cplusplus
extern "C" {
#endif

struct DocDialog;

typedef struct OptionMenuScene {
    unsigned char renderGroup[0x290]; /* +0x000 */
    unsigned char btnMgr[0x420];      /* +0x290 */
    int field_6b0;                    /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int timer;                        /* +0x6b8 */
    int field_6bc;                    /* +0x6bc */
    int field_6c0;                    /* +0x6c0 */
    int sel;                          /* +0x6c4 */
    int nextScene;                    /* +0x6c8 */
    struct DocDialog *docDialog;      /* +0x6cc */
    int field_6d0;                    /* +0x6d0 */
    int hasStampOption;               /* +0x6d4 */
    int hasTipsOption;                /* +0x6d8 */
    int field_6dc;                    /* +0x6dc */
} OptionMenuScene; /* size: 0x6e0 */

typedef struct OptionSetupScene {
    unsigned char renderGroup[0x250]; /* +0x000 */
    void *renderInst;                 /* +0x250 */
    int renderPad254;                 /* +0x254 */
    int renderX;                      /* +0x258 */
    int renderY;                      /* +0x25c */
    unsigned char pad_260[8];         /* +0x260 */
    int renderAnimFlag;               /* +0x268 */
    unsigned char pad_26c[0x24];      /* +0x26c */
    unsigned char btnMgr[0x420];      /* +0x290 */
    int field_6b0;                    /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int timer;                        /* +0x6b8 */
    int field_6bc;                    /* +0x6bc */
    int field_6c0;                    /* +0x6c0 */
    int sel;                          /* +0x6c4 */
    int nextScene;                    /* +0x6c8 */
    struct DocDialog *docDialog;      /* +0x6cc */
    int animFlag;                     /* +0x6d0 */
    int field_6d4;                    /* +0x6d4 */
    int slot;                         /* +0x6d8 */
    unsigned char readSetting;        /* +0x6dc */
    unsigned char isLeftHanded;       /* +0x6dd */
    unsigned char pad_6de[2];         /* +0x6de */
} OptionSetupScene; /* size: 0x6e0 */

typedef struct OptionTipsScene {
    unsigned char renderGroup[0x250]; /* +0x000 */
    void *renderInst;                 /* +0x250 */
    int renderPad254;                 /* +0x254 */
    int renderX;                      /* +0x258 */
    int renderY;                      /* +0x25c */
    unsigned char pad_260[8];         /* +0x260 */
    int renderAnimFlag;               /* +0x268 */
    unsigned char pad_26c[0x14];      /* +0x26c */
    int renderPal;                    /* +0x280 */
    unsigned char pad_284[0x0c];      /* +0x284 */
    unsigned char btnMgr[0x410];      /* +0x290 */
    int btnKeyId;                     /* +0x6a0 */
    int btnKeyMask;                   /* +0x6a4 */
    int btnKeyEnabled;                /* +0x6a8 */
    int pad_6ac;                      /* +0x6ac */
    int field_6b0;                    /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int timer;                        /* +0x6b8 */
    int field_6bc;                    /* +0x6bc */
    int field_6c0;                    /* +0x6c0 */
    int sel;                          /* +0x6c4 */
    int nextScene;                    /* +0x6c8 */
    struct DocDialog *docDialog;      /* +0x6cc */
    int field_6d0;                    /* +0x6d0 */
    int fadeType;                     /* +0x6d4 */
    int selectedTip;                  /* +0x6d8 */
    unsigned int unlockedTipsMask;    /* +0x6dc */
} OptionTipsScene; /* size: 0x6e0 */

typedef struct QuickPlayMenuScene {
    unsigned char renderGroup[0x250]; /* +0x000 */
    void *renderInst;                 /* +0x250 */
    int renderPad254;                 /* +0x254 */
    int renderX;                      /* +0x258 */
    int renderY;                      /* +0x25c */
    unsigned char pad_260[8];         /* +0x260 */
    int renderAnimFlag;               /* +0x268 */
    unsigned char pad_26c[0x24];      /* +0x26c */
    unsigned char btnMgr[0x410];      /* +0x290 */
    int btnKeyId;                     /* +0x6a0 */
    int btnKeyMask;                   /* +0x6a4 */
    int btnKeyEnabled;                /* +0x6a8 */
    int pad_6ac;                      /* +0x6ac */
    int field_6b0;                    /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int timer;                        /* +0x6b8 */
    int field_6bc;                    /* +0x6bc */
    int field_6c0;                    /* +0x6c0 */
    int field_6c4;                    /* +0x6c4 */
    int field_6c8;                    /* +0x6c8 */
    unsigned char backPressed;        /* +0x6cc */
    unsigned char pad_6cd[3];         /* +0x6cd */
    int field_6d0;                    /* +0x6d0 */
    struct DocDialog *docDialog;      /* +0x6d4 */
    int slideOffset;                  /* +0x6d8 */
} QuickPlayMenuScene; /* size: 0x6dc */

typedef struct SudokuSelectScene {
    unsigned char pad_00[0x250];      /* +0x000 */
    void *renderInst;                 /* +0x250 */
    int pad_254;                      /* +0x254 */
    int renderX;                      /* +0x258 */
    int renderY;                      /* +0x25c */
    unsigned char pad_260[8];         /* +0x260 */
    int renderZ;                      /* +0x268 */
    unsigned char pad_26c[0x24];      /* +0x26c */
    unsigned char btnMgr[0x420];      /* +0x290 */
    int field_6b0;                    /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int timer;                        /* +0x6b8 */
    int field_6bc;                    /* +0x6bc */
    int field_6c0;                    /* +0x6c0 */
    int field_6c4;                    /* +0x6c4 */
    int nextScene;                    /* +0x6c8 */
    int animStart;                    /* +0x6cc */
    int animBack;                     /* +0x6d0 */
    int animPrev;                     /* +0x6d4 */
    int animNext;                     /* +0x6d8 */
    void *docDialog;                  /* +0x6dc */
    void *textMgr;                    /* +0x6e0 */
    int curMode;                      /* +0x6e4 */
    unsigned char hasPrev;            /* +0x6e8 */
    unsigned char hasNext;            /* +0x6e9 */
    unsigned char pad_6ea[2];         /* +0x6ea */
    int page;                         /* +0x6ec */
    int totalPages;                   /* +0x6f0 */
    int sel;                          /* +0x6f4 */
    unsigned char needSave;           /* +0x6f8 */
    unsigned char pad_6f9[3];         /* +0x6f9 */
    int icons[20];                    /* +0x6fc */
    int suspendPuzzleId;              /* +0x74c */
    int colOff;                       /* +0x750 */
} SudokuSelectScene; /* size: 0x754 */

typedef struct MenuSceneBase {
    unsigned char pad0[0x250];    /* +0x000 */
    void *obj_250;                /* +0x250 */
    int pad254;                   /* +0x254 */
    int pos_x;                    /* +0x258 */
    int pos_y;                    /* +0x25c */
    unsigned char pad260[8];      /* +0x260 */
    int field_268;                /* +0x268 */
    unsigned char pad26c[0x24];   /* +0x26c */
    unsigned char sub_290[0x424]; /* +0x290 */
    int state_6b4;                /* +0x6b4 */
    int frame_6b8;                /* +0x6b8 */
    int f6bc;                     /* +0x6bc */
    int f6c0;                     /* +0x6c0 */
    int sel_6c4;                  /* +0x6c4 */
    int pad6c8;                   /* +0x6c8 */
    void *obj_6cc;                /* +0x6cc */
    int pad6d0;                   /* +0x6d0 */
    int flag_6d4;                 /* +0x6d4 */
} MenuSceneBase; /* size: 0x6d8 */

/* Menu helpers */
extern void MenuBg_LoadHeaderBelt(void *cb0, unsigned int off0, void *cb1, unsigned int off1,
                                  int idx, int col, void *cb2, int mode, int flag);

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_MENUS_H */
