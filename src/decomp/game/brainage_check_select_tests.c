#include "game/engine.h"
#include "game/save_system.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s32 v[6];
} Table6;

extern const Table6 g_BrainAgeCheckTestPool;
extern s32 g_BrainAgeCheckTests[3];
extern s32 g_BrainAgeCheckScores[3];

extern s32 SaveSystem_HasPlayedGameToday(s32 slot, s32 idx);

void BrainAgeCheck_SelectTests(s32 flag) {
    s32 tbl[6];
    s32 i;

    *(Table6 *)tbl = g_BrainAgeCheckTestPool;
    g_BrainAgeCheckStep = 0;

    if (flag != 0) {
        s32 i2;
        g_BrainAgeCheckTests[0] = 0x1d;
        for (i2 = 1; i2 < 3; i2++) {
            s32 ok;
            s32 r;
            do {
                s32 j;
                ok = 1;
                r = (s32)Rng_Next(6);
                for (j = 0; j < i2; j++) {
                    if (tbl[r] == g_BrainAgeCheckTests[j]) {
                        ok = 0;
                    }
                }
                if (tbl[r] == 0x11 && SaveSystem_HasPlayedGameToday(g_ActiveSaveSlot, 0) != 0) {
                    ok = 0;
                }
            } while (!ok);
            g_BrainAgeCheckTests[i2] = tbl[r];
        }
    } else {
        s32 i2;
        for (i2 = 0; i2 < 3; i2++) {
            s32 ok;
            s32 r;
            do {
                ok = 1;
                r = (s32)Rng_Next(6);
                if (tbl[r] == 0x1d || tbl[r] == 0x27) {
                    ok = 0;
                } else {
                    s32 j;
                    for (j = 0; j < i2; j++) {
                        if (tbl[r] == g_BrainAgeCheckTests[j]) {
                            ok = 0;
                        }
                    }
                }
                if (tbl[r] == 0x11 && SaveSystem_HasPlayedGameToday(g_ActiveSaveSlot, 0) != 0) {
                    ok = 0;
                }
            } while (!ok);
            g_BrainAgeCheckTests[i2] = tbl[r];
        }
    }

    for (i = 0; i < 3; i++) {
        g_BrainAgeCheckScores[i] = -1;
    }
}
