#include "game/runtime_utils.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;
typedef unsigned long long u64;
typedef signed long long s64;
typedef volatile u8 vu8;
typedef volatile u16 vu16;
typedef volatile u32 vu32;
typedef int BOOL;

typedef struct {
    void *pad0;
    void *pad1;
    const u8 *action;
} ActionIter;

typedef struct ExceptionInfo {
    void *current_function;
    void *exception_record;
    const u8 *action_pointer;
    u32 unk0c;
    u32 unk10;
    u32 unk14;
} ExceptionInfo;

typedef struct ThrowContext {
    u32 regs[16];
} ThrowContext;

typedef struct ActionIterator {
    ExceptionInfo info;
    ThrowContext context;
} ActionIterator;

extern s32 func_02023c24(MwExceptionRecord *info, u32 pc);
extern const MwExceptionIndex *MwExcept_SearchExceptionIndex(const MwExceptionIndex *table, s32 count, u32 pc);
extern const u8 *MwExcept_SkipExceptionRecordHeader(const u8 *p);
extern const u8 *MwExcept_ReadVarU32(const u8 *p, u32 *val);
extern u32 MwExcept_PopStackFrame(ThrowContext *ctx, ExceptionInfo *info);
void MwExcept_FindExceptionRecord(u32 pc, void *arg);
extern void MwExcept_Terminate(void);
extern void MwExcept_DecodeFrameInfo(ThrowContext *context, ExceptionInfo *info);
extern const u8 *MwExcept_ReadVarS32(const u8 *ptr, s32 *out);

/* --- mw_except_find_record.c --- */
void MwExcept_FindExceptionRecord(u32 pc, void *arg) {
    MwExceptionRecord *info = (MwExceptionRecord *)arg;
    const MwExceptionIndex *index;
    const u8 *p;
    u32 offset;
    u32 cur;
    u32 range_start;
    u32 range_len;
    u32 action_off;

    info->exceptionTable = 0;
    info->actionTable = 0;
    if (!func_02023c24(info, pc)) {
        return;
    }
    index = MwExcept_SearchExceptionIndex((const MwExceptionIndex *)info->tableStart, (const MwExceptionIndex *)info->tableEnd - (const MwExceptionIndex *)info->tableStart, pc);
    if (!index) {
        return;
    }
    if (index->flags & 1) {
        info->exceptionTable = (void *)&index->exceptionTable;
    } else {
        info->exceptionTable = index->exceptionTable;
    }
    info->functionAddr = index->functionAddr;
    offset = pc - index->functionAddr;
    p = MwExcept_SkipExceptionRecordHeader((const u8 *)info->exceptionTable);
    cur = 0;
    for (;;) {
        p = MwExcept_ReadVarU32(p, &range_start);
        if (range_start == 0) {
            return;
        }
        p = MwExcept_ReadVarU32(p, &range_len);
        p = MwExcept_ReadVarU32(p, &action_off);
        cur += range_start;
        if (offset < cur) {
            return;
        }
        cur += range_len;
        if (offset <= cur) {
            info->actionTable = (void *)((const u8 *)info->exceptionTable + action_off);
            return;
        }
    }
}

/* --- mw_except_get_action_type.c --- */
u8 MwExcept_GetActionType(const ActionIter *iter) {
    return (u8)((iter->action != 0) ? (*iter->action & 0x1f) : 0);
}

/* --- mw_except_next_action.c --- */
static inline u8 CurrentAction(const ActionIterator *iter) {
    return *iter->info.action_pointer & 0x1f;
}

void MwExcept_NextAction(ActionIterator *iter) {
    for (;;) {
        if (iter->info.action_pointer == 0 || (*iter->info.action_pointer & 0x80)) {
            u32 retaddr = MwExcept_PopStackFrame(&iter->context, &iter->info);
            MwExcept_FindExceptionRecord(retaddr, &iter->info);
            if (iter->info.exception_record == 0) {
                MwExcept_Terminate();
            }
            MwExcept_DecodeFrameInfo(&iter->context, &iter->info);
            if (iter->info.action_pointer == 0) {
                continue;
            }
        } else {
            const u8 *p = iter->info.action_pointer;
            switch (*p & 0x1f) {
            case 2: {
                s32 a;
                p = MwExcept_ReadVarS32(p + 1, &a);
                iter->info.action_pointer = p + 4;
                break;
            }
            case 3: {
                s32 a, b;
                p = MwExcept_ReadVarS32(p + 1, &a);
                p = MwExcept_ReadVarS32(p, &b);
                iter->info.action_pointer = p + 4;
                break;
            }
            case 4: {
                s32 a;
                p = MwExcept_ReadVarS32(p + 1, &a);
                iter->info.action_pointer = p + 4;
                break;
            }
            case 5: {
                s32 a;
                u32 b, c;
                p = MwExcept_ReadVarS32(p + 1, &a);
                p = MwExcept_ReadVarU32(p, &b);
                p = MwExcept_ReadVarU32(p, &c);
                iter->info.action_pointer = p + 4;
                break;
            }
            case 6: {
                s32 a, b;
                p = MwExcept_ReadVarS32(p + 1, &a);
                p = MwExcept_ReadVarS32(p, &b);
                iter->info.action_pointer = p + 4;
                break;
            }
            case 7: {
                s32 a, b;
                p = MwExcept_ReadVarS32(p + 1, &a);
                p = MwExcept_ReadVarS32(p, &b);
                iter->info.action_pointer = p + 4;
                break;
            }
            case 8: {
                s32 a, b, c;
                p = MwExcept_ReadVarS32(p + 1, &a);
                p = MwExcept_ReadVarS32(p, &b);
                p = MwExcept_ReadVarS32(p, &c);
                iter->info.action_pointer = p + 4;
                break;
            }
            case 9: {
                s32 a, b;
                u32 c, d;
                p = MwExcept_ReadVarS32(p + 1, &a);
                p = MwExcept_ReadVarS32(p, &b);
                p = MwExcept_ReadVarU32(p, &c);
                p = MwExcept_ReadVarU32(p, &d);
                iter->info.action_pointer = p + 4;
                break;
            }
            case 10: {
                s32 a;
                p = MwExcept_ReadVarS32(p + 1, &a);
                iter->info.action_pointer = p + 4;
                break;
            }
            case 11: {
                s32 a, b;
                p = MwExcept_ReadVarS32(p + 1, &a);
                p = MwExcept_ReadVarS32(p, &b);
                iter->info.action_pointer = p + 4;
                break;
            }
            case 12: {
                u32 a;
                s32 b;
                p = MwExcept_ReadVarU32(p + 5, &a);
                p = MwExcept_ReadVarS32(p, &b);
                iter->info.action_pointer = p;
                break;
            }
            case 13: {
                s32 a;
                p = MwExcept_ReadVarS32(p + 1, &a);
                iter->info.action_pointer = p;
                break;
            }
            case 15: {
                u32 a, b;
                s32 c;
                p = MwExcept_ReadVarU32(p + 1, &a);
                p = MwExcept_ReadVarU32(p, &b);
                p = MwExcept_ReadVarS32(p, &c);
                iter->info.action_pointer = p + a * 4;
                break;
            }
            case 16: {
                s32 a, b, c;
                volatile u32 d;
                p = MwExcept_ReadVarS32(p + 1, &a);
                p = MwExcept_ReadVarS32(p, &b);
                d = (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
#ifdef NON_MATCHING
                (void)d;
#endif
                p = MwExcept_ReadVarS32(p + 4, &c);
                iter->info.action_pointer = p + 4;
                break;
            }
            case 17: {
                s32 a, b, c, d;
                p = MwExcept_ReadVarS32(p + 1, &a);
                p = MwExcept_ReadVarS32(p, &c);
                p = MwExcept_ReadVarS32(p + 1, &b);
                p = MwExcept_ReadVarS32(p, &d);
                iter->info.action_pointer = p + 4;
                break;
            }
            case 18: {
                s32 a, b;
                u32 c;
                p = MwExcept_ReadVarS32(p + 1, &a);
                p = MwExcept_ReadVarS32(p + 1, &b);
                p = MwExcept_ReadVarU32(p, &c);
                iter->info.action_pointer = p + 4;
                break;
            }
            case 19: {
                s32 a;
                p = MwExcept_ReadVarS32(p + 1, &a);
                iter->info.action_pointer = p;
                break;
            }
            default:
                MwExcept_Terminate();
                break;
            }
        }
        break;
    }

    while (CurrentAction(iter) == 1) {
        s32 offset;
        MwExcept_ReadVarS32(iter->info.action_pointer + 1, &offset);
        iter->info.action_pointer += offset;
    }
}
