#include "game/ui_framework.h"
/* Inferred unit: MWCC emits function sections in reverse definition order. */
typedef unsigned char u8;

typedef struct {
    u8 sub0[0x290];
    u8 sub290[0x448];
    int f6d8;
} GameSub;

typedef struct {
    u8 pad0[0x10];
    int waitTimer;
    u8 pad1[0x1d8];
    int isCorrect;
    int inputTens;
    int inputOnes;
} Calc2Work;


void TriangleMath_CheckAnswer(Calc2Work *w, int answer) {
    int wrong = 0;
    if (w->inputOnes > 9) {
        return;
    }
    if (answer > 9) {
        if (w->inputTens != answer / 10) {
            wrong = 1;
        }
    }
    if (w->inputOnes != answer % 10) {
        wrong = 1;
    }
    if (wrong == 0) {
        w->waitTimer = 1;
        w->isCorrect = 1;
    } else {
        w->waitTimer = 40;
        w->isCorrect = 0;
    }
}

GameSub *ProfileSelect_Create(GameSub *w) {
    SpriteGroup_Construct(w->sub0);
    TouchBtnMgr_Construct(w->sub290);
    w->f6d8 = 0;
    return w;
}
