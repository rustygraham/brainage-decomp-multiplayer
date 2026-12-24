#include "game/ui_framework.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s32 dx;
    s32 dy;
} DirOffset;

typedef struct {
    u8 pad_0[4];
    u16 field_4;
} Global020da4e4;

typedef struct {
    s32 state_0;
    u8 pad_4[4];
    s8 x_8;
    s8 y_9;
} Sub58;

typedef struct {
    u8 pad_0[0x320];
    s32 field_320;
    u8 pad_324[0x44];
    s32 field_368;
    u8 pad_36c[4];
} Item370;

typedef struct {
    u8 pad_0[4];
    Item370 *items_4;
} Mgr1089c;

typedef struct {
    u8 pad_0[0x6b8];
    s32 state_6b8;
    s32 field_6bc;
    u8 pad_6c0[0x14];
    s32 mode_6d4;
    u8 pad_6d8[0xc];
    u32 field_6e4;
    u8 sub_6e8[0x101b4];
    Mgr1089c *ptr_1089c;
    s32 field_108a0;
    u8 sub_108a4[0x7a0];
    s8 field_11044;
    u8 pad_11045[0x13];
    Sub58 *ptr_11058;
    u8 pad_1105c[8];
    u8 sub_11064[0xc66];
    u8 flag_11cca;
    u8 flag_11ccb;
    u8 flag_11ccc;
    u8 pad_11ccd[3];
    s32 field_11cd0;
    u8 sub_11cd4[0x18];
    s32 field_11cec;
    u8 pad_11cf0[8];
    u8 flag_11cf8;
    u8 flag_11cf9;
    u8 flag_11cfa;
    u8 pad_11cfb[0x11];
    s32 field_11d0c;
} GameObj;

#ifdef __cplusplus
extern "C" {
#endif

extern Global020da4e4 g_TouchState;
extern const DirOffset g_SudokuDirOffsets[];

extern void *SudokuBoard_GetCell(void *p, s8 x, s8 y);
extern void SudokuScene_StartAnswerCheck(GameObj *self, void *target);
extern int Audio_PlaySeq(s32 id);
extern void SudokuScene_BeginCellSlide(GameObj *self, void *target);
extern void SudokuScene_BeginZoomOut(GameObj *self);
extern void SudokuBoard_MarkUndoDirty(void *p);
extern void SudokuBoard_SaveUndoSnapshot(void *p, s8 x, s8 y);
extern void SudokuCell_Clear(Sub58 *p);
extern void SudokuCell_OnClearHook(Sub58 *p);
extern void SudokuCell_DrawMiniMap(void *p, u32 a1);
extern void HwrMgr_ClearAllSlots(Mgr1089c *p);
extern void *SudokuBoard_Undo(void *p);
extern s32 HwrMgr_Update(Mgr1089c *p, s32 *out_idx, s32 a2);
extern void SudokuCell_SetMemo(Sub58 *p, u8 a1, s32 row, s32 col);
extern void SudokuCell_SetValue(Sub58 *p, u8 a1);
extern int SudokuCell_Copy(void *dst, Sub58 *src);

static inline void *get_neighbor(GameObj *self, s32 dx, s32 dy) {
    return SudokuBoard_GetCell(self->sub_108a4, (s8)(dx + self->ptr_11058->x_8), (s8)(dy + self->ptr_11058->y_9));
}

static inline int check_can_act(GameObj *self) {
    if (!self->flag_11cca) {
        return 0;
    }
    if (self->mode_6d4 == 1) {
        return 1;
    }
    if (self->mode_6d4 == 2 && self->ptr_11058->x_8 == 4 && self->ptr_11058->y_9 == 4) {
        return 1;
    }
    return 0;
}

static inline void handle_input(GameObj *self, Item370 *item) {
    s32 row;
    s32 col;
    s32 v320 = item->field_320;
    s32 v368 = item->field_368;
    if (!self->flag_11cca) {
        return;
    }
    if (v320 == 0xffff) {
        return;
    }
    if (v320 == 0) {
        if (v368 == 9) {
            SudokuBoard_MarkUndoDirty(self->sub_108a4);
            SudokuBoard_SaveUndoSnapshot(self->sub_108a4, self->ptr_11058->x_8, self->ptr_11058->y_9);
            SudokuCell_Clear(self->ptr_11058);
            Audio_PlaySeq(0x16);
        } else {
            SudokuBoard_MarkUndoDirty(self->sub_108a4);
            SudokuBoard_SaveUndoSnapshot(self->sub_108a4, self->ptr_11058->x_8, self->ptr_11058->y_9);
            SudokuCell_SetMemo(self->ptr_11058, 0, 2 - v368 / 3, v368 % 3);
            Audio_PlaySeq(0x16);
        }
    } else {
        if (v368 == 9) {
            if (v368 != self->field_11cd0) {
                SudokuBoard_MarkUndoDirty(self->sub_108a4);
            }
            SudokuBoard_SaveUndoSnapshot(self->sub_108a4, self->ptr_11058->x_8, self->ptr_11058->y_9);
            SudokuCell_SetValue(self->ptr_11058, (u8)v320);
            Audio_PlaySeq(0x20);
        } else {
            row = 2 - v368 / 3;
            col = v368 % 3;
            if (v368 != self->field_11cd0) {
                SudokuBoard_MarkUndoDirty(self->sub_108a4);
            }
            SudokuBoard_SaveUndoSnapshot(self->sub_108a4, self->ptr_11058->x_8, self->ptr_11058->y_9);
            SudokuCell_SetMemo(self->ptr_11058, (u8)v320, row, col);
            Audio_PlaySeq(0x1f);
        }
    }
    SudokuCell_OnClearHook(self->ptr_11058);
    SudokuCell_DrawMiniMap(self->ptr_11058, self->field_6e4);
    self->field_11cd0 = v368;
}

void SudokuScene_UpdateZoomedCell(GameObj *self) {
    s32 action;

    if (!self->flag_11ccb) {
        if (g_TouchState.field_4 != 0) {
            return;
        }
        self->flag_11ccb = 1;
        Canvas_Update(self->sub_6e8);
        return;
    }

    if (self->flag_11cca) {
        Canvas_Update(self->sub_6e8);
    }

    action = TouchBtnMgr_Update(self->sub_11064);
    if (action != 9) {
        self->flag_11cfa = 0;
    }
    if (action != 10) {
        self->flag_11cf8 = 0;
    }
    if (action != 11) {
        self->flag_11cf9 = 0;
    }

    if (g_TouchState.field_4 != 0) {
        self->field_11cec = 0;
    } else {
        self->field_11cec++;
        self->flag_11cf8 = 0;
    }

    if (TouchBtnMgr_IsTriggered(self->sub_11064) != 0) {
        switch (action) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7: {
            void *target = get_neighbor(self, g_SudokuDirOffsets[action].dx, g_SudokuDirOffsets[action].dy);
            if (target != 0) {
                if (check_can_act(self) && self->ptr_11058->state_0 == 1) {
                    self->field_11d0c = action;
                    SudokuScene_StartAnswerCheck(self, target);
                    self->state_6b8 = 8;
                    self->field_6bc = -1;
                    return;
                }
                Audio_PlaySeq(0x1e);
                self->field_11d0c = action;
                SudokuScene_BeginCellSlide(self, target);
                self->state_6b8 = 7;
                self->field_6bc = -1;
                return;
            }
            break;
        }
        case 9:
            if (check_can_act(self) && self->ptr_11058->state_0 == 1) {
                SudokuScene_StartAnswerCheck(self, 0);
                self->flag_11cfa = 1;
                self->state_6b8 = 8;
                self->field_6bc = -1;
                return;
            }
            SudokuScene_BeginZoomOut(self);
            self->flag_11cfa = 1;
            self->state_6b8 = 6;
            self->field_6bc = -1;
            return;
        case 10:
            if (self->flag_11cca) {
                if (self->field_11cd0 >= 0) {
                    SudokuBoard_MarkUndoDirty(self->sub_108a4);
                }
                SudokuBoard_SaveUndoSnapshot(self->sub_108a4, self->ptr_11058->x_8, self->ptr_11058->y_9);
                self->field_11cd0 = -1;
                SudokuCell_Clear(self->ptr_11058);
                SudokuCell_OnClearHook(self->ptr_11058);
                SudokuCell_DrawMiniMap(self->ptr_11058, self->field_6e4);
                Canvas_Clear(self->sub_6e8, 0);
                HwrMgr_ClearAllSlots(self->ptr_1089c);
                self->flag_11cf8 = 1;
                Audio_PlaySeq(0x16);
            }
            break;
        case 11:
            if (self->field_11044 >= 0) {
                void *res = SudokuBoard_Undo(self->sub_108a4);
                if (res != 0) {
                    SudokuCell_DrawMiniMap(res, self->field_6e4);
                }
                Canvas_Clear(self->sub_6e8, 0);
                HwrMgr_ClearAllSlots(self->ptr_1089c);
                self->flag_11cf9 = 1;
                Audio_PlaySeq(0x1c);
            }
            break;
        case 17:
            if (!self->flag_11cca) {
                Audio_PlaySeq(0x14);
            }
            break;
        }
    }

    if (self->flag_11cca) {
        s32 idx;
        if (HwrMgr_Update(self->ptr_1089c, &idx, 1) != 0) {
            if (idx == self->field_108a0) {
                Item370 *item = &self->ptr_1089c->items_4[self->field_108a0];
                handle_input(self, item);
                Canvas_Clear(self->sub_6e8, 0);
                self->flag_11ccc = 1;
            }
        }
    }

    if (self->flag_11cca && self->field_11cec == 0x28) {
        HwrMgr_ClearAllSlots(self->ptr_1089c);
    }

    if (!check_can_act(self)) {
        return;
    }
    switch (self->ptr_11058->state_0) {
    case 2:
    case 3:
        SudokuCell_Copy(self->sub_11cd4, self->ptr_11058);
        break;
    }
}

#ifdef __cplusplus
}
#endif
