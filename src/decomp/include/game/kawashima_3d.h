#ifndef BRAINAGE_GAME_KAWASHIMA_3D_H
#define BRAINAGE_GAME_KAWASHIMA_3D_H

/* Canonical Wave 1 struct layouts for Dr. Kawashima 3D head renderer.
 * Verified byte offsets from game_02050974.c, cam_vram_02050a84.c,
 * and head3d_02051558.c. Uses standard C built-in types to avoid typedef clashes.
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Kawashima3DVec3 {
    int x; /* +0x00 */
    int y; /* +0x04 */
    int z; /* +0x08 */
} Kawashima3DVec3; /* size: 0x0c */

typedef struct Kawashima3DResAnm {
    unsigned char pad_00[4]; /* +0x00 */
    unsigned short numFrame; /* +0x04 */
    unsigned short pad_06;   /* +0x06 */
} Kawashima3DResAnm; /* size: 0x08 */

typedef struct Kawashima3DAnmObj {
    int frame;                 /* +0x00 */
    int ratio;                 /* +0x04 */
    Kawashima3DResAnm *resAnm; /* +0x08 */
} Kawashima3DAnmObj; /* size: 0x0c */

typedef struct Kawashima3DAnimSlot {
    void *res;                /* +0x00 */
    void *anmRes;             /* +0x04 */
    Kawashima3DAnmObj *anmObj;/* +0x08 */
    int weight;               /* +0x0c */
    unsigned char attached;   /* +0x10 */
    unsigned char loaded;     /* +0x11 */
    unsigned char pad[2];     /* +0x12 */
} Kawashima3DAnimSlot; /* size: 0x14 */

typedef struct Kawashima3D {
    void *archiveData;              /* +0x00 */
    unsigned char archiveCtx[0x5c]; /* +0x04 */
    unsigned char renderObj[0x54];  /* +0x60 */
    void *mdl;                      /* +0xb4 */
    void *mdlRes;                   /* +0xb8 */
    unsigned char allocator[0x10];  /* +0xbc */
    Kawashima3DAnimSlot *animSlots; /* +0xcc */
    unsigned int pad_d0;            /* +0xd0 */
    int curAnim;                    /* +0xd4 */
    int curGroup;                   /* +0xd8 */
    int nextAnim;                   /* +0xdc */
    int queuedAnim;                 /* +0xe0 */
    int blendStep;                  /* +0xe4 */
    int bobTimer;                   /* +0xe8 */
    int idleTimer;                  /* +0xec */
    Kawashima3DVec3 camPos;         /* +0xf0 */
    Kawashima3DVec3 camUp;          /* +0xfc */
    Kawashima3DVec3 camTarget;      /* +0x108 */
    int fovySin;                    /* +0x114 */
    int fovyCos;                    /* +0x118 */
    int aspect;                     /* +0x11c */
    int nearPlane;                  /* +0x120 */
    int farPlane;                   /* +0x124 */
    int camDist;                    /* +0x128 */
    unsigned short camPitch;        /* +0x12c */
    unsigned short camYaw;          /* +0x12e */
    unsigned short camRoll;         /* +0x130 */
    unsigned short pad_132;         /* +0x132 */
    int vpX1;                       /* +0x134 */
    int vpY1;                       /* +0x138 */
    int vpX2;                       /* +0x13c */
    int vpY2;                       /* +0x140 */
    int frustumOffX;                /* +0x144 */
    int frustumOffY;                /* +0x148 */
    Kawashima3DVec3 modelTrans;     /* +0x14c */
    Kawashima3DVec3 modelScale;     /* +0x158 */
    unsigned short modelRotX;       /* +0x164 */
    unsigned short modelRotY;       /* +0x166 */
    unsigned short modelRotZ;       /* +0x168 */
    unsigned short pad_16a;         /* +0x16a */
    int lightIdx;                   /* +0x16c */
} Kawashima3D; /* size: 0x170 */

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_KAWASHIMA_3D_H */
