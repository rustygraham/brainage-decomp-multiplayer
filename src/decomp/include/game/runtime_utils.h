#ifndef BRAINAGE_GAME_RUNTIME_UTILS_H
#define BRAINAGE_GAME_RUNTIME_UTILS_H

/* Canonical Wave 8a struct layouts for Metrowerks C++ Runtime exception/dtor
 * tables and ResultGraphScene (scene 0x2e).
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MwExceptionIndex {
    unsigned int functionAddr;   /* +0x00 */
    unsigned int flags;          /* +0x04 */
    void *exceptionTable;        /* +0x08 */
} MwExceptionIndex; /* size: 0x0c */

typedef struct MwExceptionRecord {
    unsigned int functionAddr;   /* +0x00 */
    void *exceptionTable;        /* +0x04 */
    void *actionTable;           /* +0x08 */
    void *tableStart;            /* +0x0c */
    void *tableEnd;              /* +0x10 */
} MwExceptionRecord; /* size: 0x14 */

typedef struct MwDtorChain {
    struct MwDtorChain *next;    /* +0x00 */
    void (*dtor)(void *, int);   /* +0x04 */
    void *obj;                   /* +0x08 */
} MwDtorChain; /* size: 0x0c */

typedef struct RngContext {
    unsigned long long x;   /* +0x00 */
    unsigned long long mul; /* +0x08 */
    unsigned long long add; /* +0x10 */
} RngContext; /* size: 0x18 */

typedef struct LogoScene {
    int state; /* +0x00 */
    int timer; /* +0x04 */
} LogoScene; /* size: 0x08 */

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_RUNTIME_UTILS_H */
