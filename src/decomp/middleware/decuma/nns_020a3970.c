typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef char *va_list;
#define va_start(ap, parm) ((ap) = (char *)(((u32)&(parm) & ~3U) + 4))
#define va_arg(ap, type) (*(type *)(((ap) += 4) - 4))
#define va_end(ap) ((void)0)

typedef struct {
    u32 unk00;
    u32 unk04;
} HwrPair;

typedef struct {
    HwrPair pair;
    u32 unk08;
    u32 unk0c;
    s16 unk10;
    s16 unk12;
    u32 unk14;
    u32 unk18;
    u32 unk1c;
} HwrConfig;

typedef struct {
    u32 unk00;
    u32 unk04;
    u32 unk08;
    s16 unk0c;
    s16 unk0e;
} HwrInitSrc;

extern int DecumaWord_ValidateConfig(const HwrConfig *cfg);

int DecumaWord_InitConfig(HwrConfig *cfg, const HwrInitSrc *src, HwrPair pair) {
    int ret;

    if (src == 0) {
        return 4;
    }

    cfg->unk14 = src->unk00;
    if (src->unk08 != 0) {
        cfg->unk18 = src->unk08;
    } else {
        cfg->unk18 = 0;
    }
    cfg->unk1c = src->unk04;
    cfg->unk10 = src->unk0c;
    cfg->unk12 = src->unk0e;

    cfg->pair = pair;
    cfg->unk08 = 0;
    cfg->unk0c = 0x400;

    ret = DecumaWord_ValidateConfig(cfg);
    switch (ret) {
    case 0:
        return 0;
    case 2:
        return 3;
    case 3:
        return 0xb;
    case 12:
        return 0xc;
    case 5:
        return 0xc;
    case 6:
        return 0xcb;
    case 7:
        return 0xca;
    default:
        return 0x64;
    }
}
