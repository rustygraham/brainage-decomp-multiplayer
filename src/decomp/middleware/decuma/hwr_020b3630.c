#ifdef NON_MATCHING
#define __builtin__clear(dst, len) __builtin_memset((dst), 0, (len))
#endif
void DecumaWord_InitIdentityTransform(void *p) {
    __builtin__clear(p, 24);
    *(int *)p = 1;
}
