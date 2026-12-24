#ifndef BRAINAGE_GAME_WIRELESS_H
#define BRAINAGE_GAME_WIRELESS_H

/* Canonical Wave 7 struct layouts for WH, MBP, WhComm, WbtClient, and CountdownScene.
 * Merged verified byte offsets from wh_core_0207b92c.c, ui_0207f76c.c, and ui_020875b8.c.
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct WhCommCtx {
    int isParent;             /* +0x00 */
    int aid;                  /* +0x04 */
    int mode;                 /* +0x08 (0=idle, 1=dlplay_vs, 2=dlplay_demo, 3=multicard_ds, 4=wbt_sudoku, 5=multicard_mp) */
    int step;                 /* +0x0c */
    int pktSize;              /* +0x10 */
    int retryCount;           /* +0x14 */
    unsigned int rebootedMask;/* +0x18 */
    int startDownloadFlag;    /* +0x1c */
    int abortFlag;            /* +0x20 */
    int usingWhBitmap;        /* +0x24 */
    unsigned int recvMask;    /* +0x28 */
    unsigned short channel;   /* +0x2c */
    unsigned short sendBusy;  /* +0x2e */
} WhCommCtx; /* size: 0x30 */

typedef struct MbpState {
    unsigned short state;            /* +0x00 */
    unsigned short connectChildBmp;  /* +0x02 */
    unsigned short requestChildBmp;  /* +0x04 */
    unsigned short entryChildBmp;    /* +0x06 */
    unsigned short downloadChildBmp; /* +0x08 */
    unsigned short bootableChildBmp; /* +0x0a */
    unsigned short rebootChildBmp;   /* +0x0c */
} MbpState; /* size: 0x0e */

typedef struct MbpUserInfo {
    unsigned char favColor : 4;  /* +0x00 (low nibble) */
    unsigned char playerNo : 4;  /* +0x00 (high nibble) */
    unsigned char nameLen;       /* +0x01 */
    unsigned short name[10];     /* +0x02 */
} MbpUserInfo; /* size: 0x16 */

typedef struct MbpChildEntry {
    MbpUserInfo user;      /* +0x00 */
    unsigned char mac[6];  /* +0x16 */
    unsigned short aid;    /* +0x1c */
} MbpChildEntry; /* size: 0x1e */

typedef struct WhPacketHdr {
    unsigned int cmd : 8;
    unsigned int flags : 24;
} WhPacketHdr; /* size: 0x04 */

typedef struct WmParentParam {
    unsigned int userGameInfo;         /* +0x00 */
    unsigned short userGameInfoLength; /* +0x04 */
    unsigned short pad_06;             /* +0x06 */
    unsigned int ggid;                 /* +0x08 */
    unsigned short tgid;               /* +0x0c */
    unsigned short entryFlag;          /* +0x0e */
    unsigned short maxEntry;           /* +0x10 */
    unsigned short multiBootFlag;      /* +0x12 */
    unsigned short ksFlag;             /* +0x14 */
    unsigned short csFlag;             /* +0x16 */
    unsigned short beaconPeriod;       /* +0x18 */
    unsigned char pad_1a[0x18];        /* +0x1a */
    unsigned short channel;            /* +0x32 */
    unsigned short parentMaxSize;      /* +0x34 */
    unsigned short childMaxSize;       /* +0x36 */
    unsigned char pad_38[0x08];        /* +0x38 */
} WmParentParam; /* size: 0x40 */

typedef struct WmBssDesc {
    unsigned short length;         /* +0x00 */
    unsigned short rssi;           /* +0x02 */
    unsigned char bssid[6];        /* +0x04 */
    unsigned short ssidLength;     /* +0x0a */
    unsigned char ssid[32];        /* +0x0c */
    unsigned short capaInfo;       /* +0x2c */
    unsigned short rateSet[7];     /* +0x2e (0x0e bytes -> 0x3c) */
    unsigned short gameInfoLength; /* +0x3c */
    unsigned short pad_3e;         /* +0x3e */
    unsigned int pad_40;           /* +0x40 */
    unsigned int ggid;             /* +0x44 */
    unsigned int gameInfoTail[30]; /* +0x48 (0x78 bytes -> 0xc0) */
} WmBssDesc; /* size: 0xc0 */

typedef struct WbtBlockInfoHdr {
    unsigned int blockId;   /* +0x00 */
    unsigned int blockSize; /* +0x04 */
} WbtBlockInfoHdr; /* size: 0x08 */

typedef struct WbtCallback {
    unsigned int data[6]; /* +0x00 */
} WbtCallback; /* size: 0x18 */

typedef struct CountdownScene {
    unsigned char renderGroup[0x290]; /* +0x000 */
    unsigned char btnMgr[0x420];      /* +0x290 */
    int pad_6b0;                      /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int timer;                        /* +0x6b8 */
    unsigned char pad_6bc[0x10];      /* +0x6bc */
    int countdownFrames;              /* +0x6cc */
    int nextScene;                    /* +0x6d0 */
} CountdownScene; /* size: 0x6d4 */

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_WIRELESS_H */
