#include "game/runtime_utils.h"
#include "game/engine.h"
#include "game/save_system.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;
typedef unsigned long long u64;

typedef struct {
    s32 vals[6];
} CheckPool;

extern const CheckPool g_BrainAgeCheckTestPool;
extern void *g_CalendarGlobal;
extern s32 g_BrainAgeCheckTests[3];
extern s32 g_BrainAgeCheckScores[3];
extern RngContext g_RngContext;

extern s32 SaveSystem_HasPlayedGameToday(s32 slot, s32 a1);
extern int Calendar_Destroy(void *p);
extern void *Calendar_Create(void *p);

static inline void del_31614(void *p) {
    if (p != 0) {
        Calendar_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

u32 Rng_Next(u32 max) {
    g_RngContext.x = g_RngContext.mul * g_RngContext.x + g_RngContext.add;
    if (max == 0) {
        return (u32)(g_RngContext.x >> 32);
    }
    return (u32)(((g_RngContext.x >> 32) * (u64)max) >> 32);
}

s32 Rng_Range(s32 lo, s32 hi) {
    return lo + Rng_Next((u32)(hi - lo));
}

void Rng_Init(u32 seed) {
    g_RngContext.x = seed;
    g_RngContext.mul = (1566083941ULL << 32) | 1812433253ULL;
    g_RngContext.add = 2531011ULL;
}

void Calendar_AllocGlobal(void) {
    void *p;
    if (g_CalendarGlobal != 0) {
        return;
    }
    p = AppHeap_AllocObj(0x488);
    if (p != 0) {
        p = Calendar_Create(p);
    }
    g_CalendarGlobal = p;
}

void Calendar_FreeGlobal(void) {
    if (g_CalendarGlobal != 0) {
        del_31614(g_CalendarGlobal);
        g_CalendarGlobal = 0;
    }
}
