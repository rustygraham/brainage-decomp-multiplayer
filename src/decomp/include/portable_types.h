#ifndef BRAINAGE_PORTABLE_TYPES_H
#define BRAINAGE_PORTABLE_TYPES_H

/* Portable pointer-sized unsigned integer for 64-bit modern-check builds.
 * Under MWCC (!NON_MATCHING), uptr is an exact alias for unsigned int (32-bit),
 * preserving 100% bit-exact matching codegen.
 */
#ifdef NON_MATCHING
typedef __UINTPTR_TYPE__ uptr;
typedef __SIZE_TYPE__ csize;
#else
typedef unsigned int uptr;
typedef unsigned int csize;
#endif

#endif /* BRAINAGE_PORTABLE_TYPES_H */
