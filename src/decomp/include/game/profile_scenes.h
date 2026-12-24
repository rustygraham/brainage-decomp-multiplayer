#ifndef BRAINAGE_GAME_PROFILE_SCENES_H
#define BRAINAGE_GAME_PROFILE_SCENES_H

/* Canonical Wave 8b struct layouts for Profile Select, Time Confirm,
 * Hand Select, Signature Entry, Birthday Entry, Profile Confirm,
 * Option Erase Data, Option Signature, and Debug Fill Save scenes.
 * Uses standard C built-in types to avoid typedef clashes.
 */

#ifdef __cplusplus
extern "C" {
#endif

struct DocDialog;

typedef struct ProfileSelectScene {
    unsigned char renderGroup[0x290]; /* +0x000 */
    unsigned char btnMgr[0x410];      /* +0x290 */
    int btnKeyId;                     /* +0x6a0 */
    int btnKeyMask;                   /* +0x6a4 */
    int btnKeyEnabled;                /* +0x6a8 */
    int pad_6ac;                      /* +0x6ac */
    int field_6b0;                    /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int subTimer;                     /* +0x6b8 */
    int field_6bc;                    /* +0x6bc */
    int field_6c0;                    /* +0x6c0 */
    int selBtn;                       /* +0x6c4 */
    int nextScene;                    /* +0x6c8 */
    int field_6cc;                    /* +0x6cc */
    int isBack;                       /* +0x6d0 */
    int field_6d4;                    /* +0x6d4 */
    struct DocDialog *docDialog;      /* +0x6d8 */
    int usedCount;                    /* +0x6dc */
    int selectedSlot;                 /* +0x6e0 */
    int slotMap[4];                   /* +0x6e4 */
    int btnY[4];                      /* +0x6f4 */
    int btnY2[4];                     /* +0x704 */
    int animY[3];                     /* +0x714 */
    int pad_720;                      /* +0x720 */
} ProfileSelectScene; /* size: 0x724 */

typedef struct TimeConfirmScene {
    unsigned char renderGroup[0x290]; /* +0x0000 */
    unsigned char btnMgr[0x410];      /* +0x0290 */
    int btnKeyId;                     /* +0x06a0 */
    int btnKeyMask;                   /* +0x06a4 */
    int btnKeyEnabled;                /* +0x06a8 */
    int pad_6ac;                      /* +0x06ac */
    int field_6b0;                    /* +0x06b0 */
    int state;                        /* +0x06b4 */
    int timer;                        /* +0x06b8 */
    int field_6bc;                    /* +0x06bc */
    int field_6c0;                    /* +0x06c0 */
    int sel;                          /* +0x06c4 */
    int nextScene;                    /* +0x06c8 */
    unsigned char buf_6cc[0x2800];    /* +0x06cc */
    int field_2ecc;                   /* +0x2ecc */
    int field_2ed0;                   /* +0x2ed0 */
    int field_2ed4;                   /* +0x2ed4 */
    int field_2ed8;                   /* +0x2ed8 */
    int field_2edc;                   /* +0x2edc */
    int field_2ee0;                   /* +0x2ee0 */
    struct DocDialog *docDialog;      /* +0x2ee4 */
    int field_2ee8;                   /* +0x2ee8 */
    int field_2eec;                   /* +0x2eec */
} TimeConfirmScene; /* size: 0x2ef0 */

typedef struct HandSelectScene {
    unsigned char renderGroup[0x250]; /* +0x000 */
    void *renderInst;                 /* +0x250 */
    int renderPad254;                 /* +0x254 */
    int renderX;                      /* +0x258 */
    int renderY;                      /* +0x25c */
    unsigned char pad_260[8];         /* +0x260 */
    int renderAnimFlag;               /* +0x268 */
    int renderField26c;               /* +0x26c */
    int renderField270;               /* +0x270 */
    unsigned char pad_274[0x14];      /* +0x274 */
    unsigned short renderRot;         /* +0x288 */
    unsigned char pad_28a[6];         /* +0x28a */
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
    int field_6cc;                    /* +0x6cc */
    int field_6d0;                    /* +0x6d0 */
    int field_6d4;                    /* +0x6d4 */
    int field_6d8;                    /* +0x6d8 */
    int field_6dc;                    /* +0x6dc */
    struct DocDialog *docDialog;      /* +0x6e0 */
    unsigned short field_6e4;         /* +0x6e4 */
    unsigned short field_6e6;         /* +0x6e6 */
} HandSelectScene; /* size: 0x6e8 */

typedef struct SignatureEntryScene {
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
    int field_6cc;                    /* +0x6cc */
    int field_6d0;                    /* +0x6d0 */
    int field_6d4;                    /* +0x6d4 */
    struct DocDialog *docDialog;      /* +0x6d8 */
    void *field_6dc;                  /* +0x6dc */
    void *field_6e0;                  /* +0x6e0 */
    void *field_6e4;                  /* +0x6e4 */
} SignatureEntryScene; /* size: 0x6e8 */

typedef struct BirthdayEntryScene {
    unsigned char renderGroup[0x290]; /* +0x000 */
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
    int field_6cc;                    /* +0x6cc */
    int field_6d0;                    /* +0x6d0 */
    int field_6d4;                    /* +0x6d4 */
    int field_6d8;                    /* +0x6d8 */
    int field_6dc;                    /* +0x6dc */
    struct DocDialog *docDialog;      /* +0x6e0 */
    void *field_6e4;                  /* +0x6e4 */
    void *field_6e8;                  /* +0x6e8 */
    int field_6ec;                    /* +0x6ec */
    int field_6f0;                    /* +0x6f0 */
    int field_6f4;                    /* +0x6f4 */
    int field_6f8;                    /* +0x6f8 */
} BirthdayEntryScene; /* size: 0x6fc */

typedef struct ProfileConfirmScene {
    unsigned char renderGroup[0x290]; /* +0x000 */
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
    int field_6cc;                    /* +0x6cc */
    int field_6d0;                    /* +0x6d0 */
    struct DocDialog *docDialog;      /* +0x6d4 */
} ProfileConfirmScene; /* size: 0x6d8 */

typedef struct OptionEraseDataScene {
    unsigned char renderGroup[0x290]; /* +0x000 */
    unsigned char btnMgr[0x420];      /* +0x290 */
    int field_6b0;                    /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int timer;                        /* +0x6b8 */
    int field_6bc;                    /* +0x6bc */
    int field_6c0;                    /* +0x6c0 */
    int field_6c4;                    /* +0x6c4 */
    int field_6c8;                    /* +0x6c8 */
    struct DocDialog *docDialog;      /* +0x6cc */
    int field_6d0;                    /* +0x6d0 */
    int field_6d4;                    /* +0x6d4 */
    int field_6d8;                    /* +0x6d8 */
} OptionEraseDataScene; /* size: 0x6dc */

typedef struct OptionSignatureScene {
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
    int field_6c4;                    /* +0x6c4 */
    int pad_6c8;                      /* +0x6c8 */
    int slot;                         /* +0x6cc */
    int field_6d0;                    /* +0x6d0 */
    int field_6d4;                    /* +0x6d4 */
    int field_6d8;                    /* +0x6d8 */
    int field_6dc;                    /* +0x6dc */
    void *field_6e0;                  /* +0x6e0 */
    void *field_6e4;                  /* +0x6e4 */
    void *field_6e8;                  /* +0x6e8 */
    void *field_6ec;                  /* +0x6ec */
} OptionSignatureScene; /* size: 0x6f0 */

typedef struct DebugDayRecord {
    unsigned short f00;    /* +0x00 */
    unsigned char pad02[0x10]; /* +0x02 */
    unsigned short f12;    /* +0x12 */
    unsigned char f14;     /* +0x14 */
    unsigned char f15;     /* +0x15 */
    unsigned char f16;     /* +0x16 */
    unsigned char f17;     /* +0x17 */
    unsigned short f18;    /* +0x18 */
    unsigned short f1a;    /* +0x1a */
    unsigned char f1c;     /* +0x1c */
    unsigned char f1d;     /* +0x1d */
    unsigned short crc;    /* +0x1e */
} DebugDayRecord; /* size: 0x20 */

typedef struct DebugFillSaveScene {
    unsigned char pad_000[0x6b0];     /* +0x0000 */
    int field_6b0;                    /* +0x06b0 */
    int state;                        /* +0x06b4 */
    int timer;                        /* +0x06b8 */
    int field_6bc;                    /* +0x06bc */
    int field_6c0;                    /* +0x06c0 */
    int field_6c4;                    /* +0x06c4 */
    int field_6c8;                    /* +0x06c8 */
    DebugDayRecord recs[384];         /* +0x06cc (0x3000 bytes -> 0x36cc) */
    int slot;                         /* +0x36cc */
    int pad_36d0;                     /* +0x36d0 */
} DebugFillSaveScene; /* size: 0x36d4 */

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_PROFILE_SCENES_H */
