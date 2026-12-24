/* HLE MSL/CRT runtime helpers, MWCC soft-float/div helpers, and misc symbols.
 * Standard C library symbols (`abort`, `strcpy`, `strlen`, `vsnprintf`, etc.)
 * are provided directly by Emscripten's libc and are intentionally not redefined.
 */

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ---- MWCC soft-float & division helpers ---- */

int MslRt__dneq(double a, double b) {
    return a != b ? 1 : 0;
}

uint32_t _d2u(double x) {
    if (x <= 0.0) {
        return 0u;
    }
    return (uint32_t)x;
}

double _dadd(double a, double b) {
    return a + b;
}

double _ddiv(double a, double b) {
    return a / b;
}

double _dmul(double a, double b) {
    return a * b;
}

double _s2d(int32_t v) {
    return (double)v;
}

int32_t _fge(float a, float b) {
    return a >= b ? 1 : 0;
}

int32_t _fgt(float a, float b) {
    return a > b ? 1 : 0;
}

int32_t _flt(float a, float b) {
    return a < b ? 1 : 0;
}

int32_t _fneq(float a, float b) {
    return a != b ? 1 : 0;
}

int32_t _fmul(int32_t a_bits, int32_t b_bits) {
    float a, b, r;
    int32_t r_bits;
    memcpy(&a, &a_bits, sizeof(a));
    memcpy(&b, &b_bits, sizeof(b));
    r = a * b;
    memcpy(&r_bits, &r, sizeof(r_bits));
    return r_bits;
}

int32_t _s2f(int32_t a) {
    float f = (float)a;
    int32_t bits;
    memcpy(&bits, &f, sizeof(bits));
    return bits;
}

int32_t _s32_div_f(int32_t num, int32_t den) {
    if (den == 0) {
        return 0;
    }
    if (num == INT32_MIN && den == -1) {
        return INT32_MIN;
    }
    return num / den;
}

uint32_t _u32_div_f(uint32_t num, uint32_t den) {
    if (den == 0u) {
        return 0u;
    }
    return num / den;
}

/* ---- MSL integer-only sprintf ---- */

int siprintf(char *buf, const char *fmt, ...) {
    va_list ap;
    int ret;
    va_start(ap, fmt);
    ret = vsprintf(buf, fmt, ap);
    va_end(ap);
    return ret;
}

/* ---- MSL console & locale stubs (referenced via web_relocs.c) ---- */

int __read_console(uint32_t handle, uint8_t *buf, uint32_t *count, void *idle) {
    (void)handle;
    (void)buf;
    (void)idle;
    if (count) {
        *count = 0;
    }
    return 0;
}

int __write_console(uint32_t handle, const uint8_t *buf, uint32_t *count, void *idle) {
    (void)handle;
    (void)buf;
    (void)count;
    (void)idle;
    return 0;
}

int __close_console(void) {
    return 0;
}

int __mbtowc_noconv(uint16_t *pwc, const char *s, uint32_t n) {
    if (!s) {
        return 0;
    }
    if (n == 0) {
        return -1;
    }
    if (pwc) {
        *pwc = (uint8_t)*s;
    }
    return (*s != '\0') ? 1 : 0;
}

int __wctomb_noconv(char *s, uint16_t wc) {
    if (!s) {
        return 0;
    }
    *s = (char)(wc & 0xFFu);
    return 1;
}

/* ---- MWCC C++ exception unwinding stubs & empty ARM9_CTOR_START ---- */

void (*ARM9_CTOR_START[1])(void) = { 0 };

void MwExcept_DecodeFrameInfo(void *context, void *info) {
    (void)context;
    (void)info;
}

uint32_t MwExcept_PopStackFrame(void *ctx, void *info) {
    (void)ctx;
    (void)info;
    return 0;
}

const uint8_t *MwExcept_ReadVarS32(const uint8_t *ptr, int32_t *out) {
    if (out) {
        *out = 0;
    }
    return ptr;
}

const uint8_t *MwExcept_ReadVarU32(const uint8_t *ptr, uint32_t *out) {
    if (out) {
        *out = 0;
    }
    return ptr;
}

const uint8_t *MwExcept_SkipExceptionRecordHeader(const uint8_t *p) {
    return p;
}

int32_t func_02023c24(void *info, uint32_t pc) {
    (void)info;
    (void)pc;
    return 0;
}

/* ---- SDK version markers & SudokuDownload lifecycle stubs ---- */

const char SDK_VersionStr_Asr[] = "[SDK+NINTENDO:ASR]";
const char SDK_VersionStr_DecumaSc[] = "[SDK+DECUMA:SC]";

void SDK_VersionStr_DecumaIso(void) {
}

void *SudokuDownload_Create(void *p) {
    return p;
}

void SudokuDownload_Destroy(void *p) {
    (void)p;
}
