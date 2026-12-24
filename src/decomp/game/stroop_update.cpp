#include "game/scene_ids.h"
#include "game/minigame_scenes.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/save_system.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef unsigned char u8;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;


extern s32 MicRec_PollResult(void *p);
extern void Stroop_RenderSprites(StroopScene *s);
extern void Stroop_GenerateQuestions(StroopScene *s);
extern int SaveSystem_RecordGameScore(s32 a, s32 b, u16 c, s32 d, s32 e);

extern u16 g_PadHeld;
extern const u16 data_020c75b4[];
extern u8 **g_ProfileHeaderSaves[];
extern s32 g_AppMode;
extern s32 g_LastResultMistakes;
extern s32 g_LastResultRankValue;
extern s32 g_CheckSessionStateFlag;

#define START_FADE(type, dir, screens, speed) \
    do {                                      \
        if (g_FadeMode == 0) {             \
            g_FadeMode = (type);           \
            g_FadeDirection = (dir);            \
            g_FadeScreenMask = (screens);        \
            g_FadeDuration = (speed);          \
            g_FadeTimer = 0;                \
        }                                     \
    } while (0)

static inline int isFadeDone(void) {
    return g_FadeMode == 0;
}

static inline int isKeyTrig(u16 mask) {
    return mask & g_PadTriggered;
}

static inline void nextPhase(StroopScene *s) {
    s->state++;
    s->substate = -1;
    s->field_6bc = 0;
    s->field_6c0 = 0;
}

/* Early-return inline keeps the shared skip block alive past IRO until register
 * coloring coalesces the `this`/s copy, so CW84's conditional optimization pass
 * leaves `beq #0x2069e50; mov r0, #0x19; str r0, [r5, #0x714]` unpredicated. */
static inline StroopScene *checkStroopMiss(StroopScene *s, s32 cur, s32 r4) {
    if (!((!g_PadHeld) & 0x200) || cur == r4 - 1) {
        return s;
    }
    s->feedback = 25;
    return s;
}

void Stroop_Update(StroopScene *s) {
    s32 r6 = TouchBtnMgr_Update(s->btnMgr);
    s32 r4 = MicRec_PollResult(s->micRec);
    Stroop_RenderSprites(s);

    if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0 && r6 == 0 && s->state > 0 && s->state < 3) {
        s->cancelFlag = 0;
        START_FADE(4, 0, 3, 16);
        s->state = 4;
        s->substate = -1;
        Audio_PlaySfx(0);
    }

    if (s->state == 0) {
        if (s->substate == 0) {
            START_FADE(g_FadeNextMode, 1, 3, 16);
        } else if (isFadeDone()) {
            nextPhase(s);
        }
    } else if (s->state == 1 || s->state == 2) {
        switch (s->mode) {
        case 0:
            switch (s->state) {
            case 1:
                Stroop_GenerateQuestions(s);
                s->curIdx = 0;
                nextPhase(s);
                break;
            case 2:
                if (s->scroll == 0) {
                    if (r4 >= 0 || (g_PadHeld & 0x200)) {
                        s32 cur = s->questions[s->curIdx].color;
                        if (cur == r4 - 1 || isKeyTrig(data_020c75b4[cur])) {
                            s->questions[s->curIdx].color = -1;
                            s->curIdx++;
                            s->solvedCount++;
                            s->feedback = 0;
                            if (s->curIdx >= 5) {
                                if (s->totalQuestions > s->solvedCount) {
                                    s->state--;
                                    s->substate = -1;
                                } else {
                                    nextPhase(s);
                                }
                                s->scroll = 0x100000;
                            }
                        } else {
                            s = checkStroopMiss(s, cur, r4);
                        }
                    }
                }
                break;
            }
            s->feedback = Math_MaxInt(s->feedback - 1, 0);
            s->scroll = Math_MaxInt(s->scroll - 0x10000, 0);
            break;

        case 1:
            switch (s->state) {
            case 1:
                Stroop_GenerateQuestions(s);
                nextPhase(s);
                break;
            case 2:
                if (r4 >= 0) {
                    if (s->questions[0].color == r4 - 1) {
                        s->milestone = (s->solvedCount > 0 && (s->solvedCount + 1) % 10 == 0);
                        s->milestonePos = s->curPos;
                        s->solvedCount++;
                        s->missStreak = 0;
                        s->feedback = 25;
                        s->okX = (192 - (s->curPos / 2) * 64) << 12;
                        if (s->solvedCount == s->totalQuestions) {
                            s->okPos = s->curPos;
                            nextPhase(s);
                        } else {
                            Stroop_GenerateQuestions(s);
                        }
                    } else if (s->questions[0].color != r4 - 1) {
                        s->feedback = -25;
                        s->missTotal++;
                        s->missStreak++;
                        if (s->missStreak >= 8) {
                            nextPhase(s);
                        }
                    }
                }
                break;
            }
            s->feedback = Math_Approach(s->feedback, 0, 1);
            break;
        }
        s->timer++;
    } else if (s->state == 3) {
        if (s->missStreak >= 8) {
            START_FADE(4, 0, 3, 16);
            nextPhase(s);
        } else if (s->substate == 0) {
            Audio_PlaySeq(8);
        } else if (s->substate >= 110) {
            START_FADE(3, 0, 3, 16);
            nextPhase(s);
        }
    } else if (s->state == 4) {
        if (isFadeDone()) {
            nextPhase(s);
            if (s->missStreak >= 8) {
                s->nextScene = 0x66;
            } else if ((*g_ProfileHeaderSaves[g_ActiveSaveSlot])[7] == 1 || g_AppMode == APP_MODE_QUICK_PLAY) {
                g_LastResultFrames = Math_MinInt(s->timer, 35999);
                g_LastResultMistakes = Math_MinInt(s->missTotal, 65535);
                if (g_AppMode == APP_MODE_QUICK_PLAY) {
                    s->nextScene = (s->cancelFlag == -1) ? 0x0f : 0x04;
                    g_LastResultRankValue = Math_ClampInt(s->timer, 0, 65535);
                } else {
                    s->nextScene = (s->cancelFlag == -1) ? 0x2b : ((g_CheckSessionStateFlag != 0) ? 0x32 : 0x65);
                }
            } else {
                s->nextScene = (s->cancelFlag == -1) ? 0x3a : 0x5c;
                if (s->cancelFlag == -1) {
                    s32 slot = g_ActiveSaveSlot;
                    SaveSystem_RecordGameScore(slot, 10, (u16)Math_ClampInt(s->timer, 0, 35999), 1, 0);
                    g_LastResultRankValue = Math_ClampInt(s->timer, 0, 35999);
                }
            }
            g_NextSceneId = s->nextScene;
        }
    } else if (s->state == 5) {
        if (isFadeDone()) {
            g_NextSceneId = s->nextScene;
        }
    }

    s->substate++;
}
#ifdef __cplusplus
}
#endif
