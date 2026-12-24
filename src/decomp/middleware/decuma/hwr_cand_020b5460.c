typedef unsigned char u8;
typedef short s16;
typedef unsigned int u32;

typedef struct {
    u8 pad0[0x10];
    s16 f10;
    s16 f12;
    void *dict;
    u32 *extra18;
    u32 *extra1c;
} HwrConfig;

extern int DecumaIso_ValidateDict(const void *dict);
extern int DecumaIso_IsValidCategoryTable(const u32 *p);
extern int DecumaIso_IsValidUserDict(const u32 *p);

int DecumaIso_ValidateConfig(const HwrConfig *cfg) {
    if (cfg == 0) {
        return 1;
    }
    if (cfg->dict == 0) {
        return 2;
    }
    if (DecumaIso_ValidateDict(cfg->dict) != 0) {
        return 3;
    }
    if (cfg->extra1c != 0 && DecumaIso_IsValidCategoryTable(cfg->extra1c) == 0) {
        return 6;
    }
    if (cfg->f10 < cfg->f12) {
        return 7;
    }
    if (cfg->extra18 != 0 && DecumaIso_IsValidUserDict(cfg->extra18) == 0) {
        return 5;
    }
    return 0;
}
