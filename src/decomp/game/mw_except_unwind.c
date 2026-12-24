#pragma optimization_level 3
#include "portable_types.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct ThrowContext {
    u32 throwtype;
    void *location;
    void *dtor;
    void *catchinfo;
    u32 returnaddr;
    u32 SP;
    u32 FP;
    u32 GPR[16];
    u32 throwSP;
    u32 frame_size;
    u32 argument_size;
    u16 regmask;
    u8 has_flushback;
    u8 has_frame_ptr;
    u8 is_thumb;
} ThrowContext;

typedef struct ExceptionInfo {
    void *current_function;
    void *exception_record;
    const u8 *action_pointer;
    u32 unk0c;
    u32 unk10;
    u32 unk14;
} ExceptionInfo;

typedef struct CatchInfo {
    void *location;
    void *typeinfo;
    void *dtor;
    void *sublocation;
    s32 pointercopy;
    void *stacktop;
} CatchInfo;

typedef void (*DtorFunc)(void *, int);
typedef void (*DeleteFunc)(void *);
typedef void (*VttDtorFunc)(void *, void *);

#ifdef __cplusplus
extern "C" {
#endif

extern u32 MwExcept_PopStackFrame(ThrowContext *ctx, ExceptionInfo *info);
extern void MwExcept_FindExceptionRecord(u32 pc, ExceptionInfo *info);
extern void MwExcept_Terminate(void);
extern void MwExcept_DecodeFrameInfo(ThrowContext *context, ExceptionInfo *info);
extern const u8 *MwExcept_ReadVarU32(const u8 *ptr, u32 *out);
extern const u8 *MwExcept_ReadVarS32(const u8 *ptr, s32 *out);
void MwExcept_UnwindStack(ThrowContext *context, ExceptionInfo *info, const u8 *catcher);

#ifdef __cplusplus
}
#endif

static inline u32 read_u32_le(const u8 *p) {
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}

void MwExcept_UnwindStack(ThrowContext *context, ExceptionInfo *info, const u8 *catcher) {
    u8 action;
    int regptr;

    for (;;) {
        if (info->action_pointer == 0) {
            u32 retaddr = MwExcept_PopStackFrame(context, info);
            MwExcept_FindExceptionRecord(retaddr, info);
            if (info->exception_record == 0) {
                MwExcept_Terminate();
            }
            MwExcept_DecodeFrameInfo(context, info);
            if (info->action_pointer == 0) {
                continue;
            }
        }

        action = *info->action_pointer;
        switch (action & 0x1f) {
        case 1: {
            s32 offset;
            MwExcept_ReadVarS32(info->action_pointer + 1, &offset);
            info->action_pointer += offset;
            break;
        }
        case 2: {
            s32 local;
            const u8 *p = MwExcept_ReadVarS32(info->action_pointer + 1, &local);
            DtorFunc dtor = (DtorFunc)(uptr)read_u32_le(p);
            dtor((void *)(uptr)(context->FP + local), -1);
            info->action_pointer = p + 4;
            break;
        }
        case 3: {
            s32 cond;
            s32 local;
            const u8 *p;
            regptr = action & 0x40;
            p = MwExcept_ReadVarS32(info->action_pointer + 1, &cond);
            p = MwExcept_ReadVarS32(p, &local);
            {
                DtorFunc dtor = (DtorFunc)(uptr)read_u32_le(p);
                const u8 *next = p + 4;
                u8 flag;
                if (regptr) {
                    flag = (u8)context->GPR[cond];
                } else {
                    flag = *(u8 *)(uptr)(context->FP + cond);
                }
                if (flag != 0) {
                    dtor((void *)(uptr)(context->FP + local), -1);
                }
                info->action_pointer = next;
            }
            break;
        }
        case 4: {
            s32 localptr;
            const u8 *p;
            DtorFunc dtor;
            const u8 *next;
            void *obj;
            regptr = action & 0x20;
            p = MwExcept_ReadVarS32(info->action_pointer + 1, &localptr);
            dtor = (DtorFunc)(uptr)read_u32_le(p);
            next = p + 4;
            if (regptr) {
                obj = (void *)(uptr)context->GPR[localptr];
            } else {
                obj = *(void **)(uptr)(context->FP + localptr);
            }
            dtor(obj, -1);
            info->action_pointer = next;
            break;
        }
        case 5: {
            s32 localarray;
            u32 elements;
            u32 element_size;
            const u8 *p = MwExcept_ReadVarS32(info->action_pointer + 1, &localarray);
            p = MwExcept_ReadVarU32(p, &elements);
            p = MwExcept_ReadVarU32(p, &element_size);
            {
                DtorFunc dtor = (DtorFunc)(uptr)read_u32_le(p);
                const u8 *next = p + 4;
                u32 i;
                u8 *ptr = (u8 *)(uptr)(context->FP + localarray);
                ptr += elements * element_size;
                for (i = elements; i != 0; i--) {
                    ptr -= element_size;
                    dtor(ptr, -1);
                }
                info->action_pointer = next;
            }
            break;
        }
        case 6: {
            s32 objectptr;
            s32 offset;
            const u8 *p;
            regptr = action & 0x20;
            p = MwExcept_ReadVarS32(info->action_pointer + 1, &objectptr);
            p = MwExcept_ReadVarS32(p, &offset);
            {
                DtorFunc dtor = (DtorFunc)(uptr)read_u32_le(p);
                const u8 *next = p + 4;
                u32 base;
                if (regptr) {
                    base = context->GPR[objectptr];
                } else {
                    base = *(u32 *)(uptr)(context->FP + objectptr);
                }
                dtor((void *)(uptr)(base + offset), 0);
                info->action_pointer = next;
            }
            break;
        }
        case 7: {
            s32 objectptr;
            s32 offset;
            const u8 *p;
            regptr = action & 0x20;
            p = MwExcept_ReadVarS32(info->action_pointer + 1, &objectptr);
            p = MwExcept_ReadVarS32(p, &offset);
            {
                DtorFunc dtor = (DtorFunc)(uptr)read_u32_le(p);
                const u8 *next = p + 4;
                u32 base;
                if (regptr) {
                    base = context->GPR[objectptr];
                } else {
                    base = *(u32 *)(uptr)(context->FP + objectptr);
                }
                dtor((void *)(uptr)(base + offset), -1);
                info->action_pointer = next;
            }
            break;
        }
        case 8: {
            s32 cond;
            s32 objectptr;
            s32 offset;
            int regptr = action & 0x20;
            const u8 *p = MwExcept_ReadVarS32(info->action_pointer + 1, &cond);
            p = MwExcept_ReadVarS32(p, &objectptr);
            p = MwExcept_ReadVarS32(p, &offset);
            {
                DtorFunc dtor = (DtorFunc)(uptr)read_u32_le(p);
                const u8 *next = p + 4;
                s16 flag;
                if (action & 0x40) {
                    flag = (s16)context->GPR[cond];
                } else {
                    flag = *(s16 *)(uptr)(context->FP + cond);
                }
                if (flag != 0) {
                    u32 base;
                    if (regptr) {
                        base = context->GPR[objectptr];
                    } else {
                        base = *(u32 *)(uptr)(context->FP + objectptr);
                    }
                    dtor((void *)(uptr)(base + offset), -1);
                }
                info->action_pointer = next;
            }
            break;
        }
        case 9: {
            s32 objectptr;
            s32 offset;
            u32 elements;
            u32 element_size;
            const u8 *p;
            regptr = action & 0x20;
            p = MwExcept_ReadVarS32(info->action_pointer + 1, &objectptr);
            p = MwExcept_ReadVarS32(p, &offset);
            p = MwExcept_ReadVarU32(p, &elements);
            p = MwExcept_ReadVarU32(p, &element_size);
            {
                DtorFunc dtor = (DtorFunc)(uptr)read_u32_le(p);
                const u8 *next = p + 4;
                u32 i;
                u8 *ptr;
                if (regptr) {
                    ptr = (u8 *)(uptr)context->GPR[objectptr] + offset;
                } else {
                    ptr = (u8 *)(uptr)(*(u32 *)(uptr)(context->FP + objectptr)) + offset;
                }
                ptr += elements * element_size;
                for (i = elements; i != 0; i--) {
                    ptr -= element_size;
                    dtor(ptr, -1);
                }
                info->action_pointer = next;
            }
            break;
        }
        case 10: {
            s32 objectptr;
            const u8 *p;
            DeleteFunc del;
            const u8 *next;
            void *obj;
            regptr = action & 0x20;
            p = MwExcept_ReadVarS32(info->action_pointer + 1, &objectptr);
            del = (DeleteFunc)(uptr)read_u32_le(p);
            next = p + 4;
            if (regptr) {
                obj = (void *)(uptr)context->GPR[objectptr];
            } else {
                obj = *(void **)(uptr)(context->FP + objectptr);
            }
            del(obj);
            info->action_pointer = next;
            break;
        }
        case 11: {
            s32 cond;
            s32 objectptr;
            int regptr = action & 0x20;
            const u8 *p = MwExcept_ReadVarS32(info->action_pointer + 1, &cond);
            p = MwExcept_ReadVarS32(p, &objectptr);
            {
                DeleteFunc del = (DeleteFunc)(uptr)read_u32_le(p);
                const u8 *next = p + 4;
                u8 flag;
                if (action & 0x40) {
                    flag = (u8)context->GPR[cond];
                } else {
                    flag = *(u8 *)(uptr)(context->FP + cond);
                }
                if (flag != 0) {
                    void *obj;
                    if (regptr) {
                        obj = (void *)(uptr)context->GPR[objectptr];
                    } else {
                        obj = *(void **)(uptr)(context->FP + objectptr);
                    }
                    del(obj);
                }
                info->action_pointer = next;
            }
            break;
        }
        case 12: {
            u32 pcoffset;
            s32 cinfo_ref;
            const u8 *p;
            if (catcher == info->action_pointer) {
                return;
            }
            p = MwExcept_ReadVarU32(info->action_pointer + 5, &pcoffset);
            p = MwExcept_ReadVarS32(p, &cinfo_ref);
            info->action_pointer = p;
            break;
        }
        case 13: {
            s32 cinfo_ref;
            const u8 *p = MwExcept_ReadVarS32(info->action_pointer + 1, &cinfo_ref);
            CatchInfo *cinfo = (CatchInfo *)(uptr)(context->FP + cinfo_ref);
            if (cinfo->dtor != 0) {
                if (context->location == cinfo->location) {
                    context->dtor = cinfo->dtor;
                } else {
                    ((DtorFunc)cinfo->dtor)(cinfo->location, -1);
                }
            }
            info->action_pointer = p;
            break;
        }
        case 15: {
            u32 length;
            u32 pcoffset;
            s32 cinfo_ref;
            const u8 *p;
            if (catcher == info->action_pointer) {
                return;
            }
            p = MwExcept_ReadVarU32(info->action_pointer + 1, &length);
            p = MwExcept_ReadVarU32(p, &pcoffset);
            p = MwExcept_ReadVarS32(p, &cinfo_ref);
            info->action_pointer = p + length * 4;
            break;
        }
        case 16: {
            s32 objectptr;
            s32 offset;
            s32 vtt_offset;
            volatile u32 vtt_addr;
            const u8 *p;
            regptr = action & 0x20;
            p = MwExcept_ReadVarS32(info->action_pointer + 1, &objectptr);
            p = MwExcept_ReadVarS32(p, &offset);
            vtt_addr = read_u32_le(p);
            p = MwExcept_ReadVarS32(p + 4, &vtt_offset);
            {
                VttDtorFunc dtor = (VttDtorFunc)(uptr)read_u32_le(p);
                const u8 *next = p + 4;
                u32 base;
                if (regptr) {
                    base = context->GPR[objectptr];
                } else {
                    base = *(u32 *)(uptr)(context->FP + objectptr);
                }
                dtor((void *)(uptr)(base + offset), (void *)(uptr)(vtt_addr + vtt_offset));
                info->action_pointer = next;
            }
            break;
        }
        case 17: {
            s32 objectptr;
            s32 vttptr;
            s32 offset;
            s32 vtt_offset;
            int regvtt;
            const u8 *p;
            regptr = action & 0x20;
            p = MwExcept_ReadVarS32(info->action_pointer + 1, &objectptr);
            p = MwExcept_ReadVarS32(p, &offset);
            regvtt = (*p++) & 0x20;
            p = MwExcept_ReadVarS32(p, &vttptr);
            p = MwExcept_ReadVarS32(p, &vtt_offset);
            {
                VttDtorFunc dtor = (VttDtorFunc)(uptr)read_u32_le(p);
                const u8 *next = p + 4;
                u32 base;
                u32 vtt;
                if (regptr) {
                    base = context->GPR[objectptr];
                } else {
                    base = *(u32 *)(uptr)(context->FP + objectptr);
                }
                if (regvtt) {
                    vtt = context->GPR[vttptr];
                } else {
                    vtt = *(u32 *)(uptr)(context->FP + vttptr);
                }
                dtor((void *)(uptr)(base + offset), (void *)(uptr)(vtt + vtt_offset));
                info->action_pointer = next;
            }
            break;
        }
        case 18: {
            s32 arrayptr;
            s32 arraysize;
            u32 element_size;
            int regsz;
            const u8 *p;
            regptr = action & 0x20;
            p = MwExcept_ReadVarS32(info->action_pointer + 1, &arrayptr);
            regsz = (*p++) & 0x20;
            p = MwExcept_ReadVarS32(p, &arraysize);
            p = MwExcept_ReadVarU32(p, &element_size);
            {
                DtorFunc dtor = (DtorFunc)(uptr)read_u32_le(p);
                const u8 *next = p + 4;
                u32 count;
                u8 *ptr;
                u32 sz;
                if (regptr) {
                    ptr = (u8 *)(uptr)context->GPR[arrayptr];
                } else {
                    ptr = (u8 *)(uptr)(*(u32 *)(uptr)(context->FP + arrayptr));
                }
                if (regsz) {
                    sz = context->GPR[arraysize];
                } else {
                    sz = *(u32 *)(uptr)(context->FP + arraysize);
                }
                ptr += sz;
                for (count = sz / element_size; count != 0; count--) {
                    ptr -= element_size;
                    dtor(ptr, -1);
                }
                info->action_pointer = next;
            }
            break;
        }
        case 19: {
            s32 unused;
            info->action_pointer = MwExcept_ReadVarS32(info->action_pointer + 1, &unused);
            break;
        }
        default:
            MwExcept_Terminate();
            break;
        }

        if (action & 0x80) {
            info->action_pointer = 0;
        }
    }
}
