#pragma exceptions on

extern "C" void MwExcept_Terminate(void);
typedef void (*dtor_t)(void *);

extern "C" void MwRt_DestroyArray(void *block, unsigned int count, unsigned int size, dtor_t dtor) {
    if (dtor == 0) {
        return;
    }
    try {
        char *p = (char *)block + count * size;
        while (count != 0) {
            p -= size;
            dtor(p);
            count--;
        }
    } catch (...) {
        MwExcept_Terminate();
    }
}
