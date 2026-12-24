extern void (*ARM9_CTOR_START[])(void);

void MwRt_CallStaticInitializers(void) {
    void (**p)(void) = ARM9_CTOR_START;
    while (p && *p) {
        (*p)();
        p++;
    }
}
