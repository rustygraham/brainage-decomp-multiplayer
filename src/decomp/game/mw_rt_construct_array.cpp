#pragma exceptions on

typedef void (*ctor_dtor_fn)(void *);

extern "C" void MwRt_DestroyArrayRange(void *ptr, void *end, unsigned long size, ctor_dtor_fn dtor);

extern "C" void MwRt_ConstructArray(void *ptr, unsigned long count, unsigned long size, ctor_dtor_fn ctor, ctor_dtor_fn dtor) {
    char *p;
    if (ctor == 0) {
        return;
    }
    if (dtor != 0) {
        try {
            p = (char *)ptr;
            while (count != 0) {
                ctor(p);
                p += size;
                count--;
            }
        } catch (...) {
            MwRt_DestroyArrayRange(ptr, p, size, dtor);
            throw;
        }
    } else {
        p = (char *)ptr;
        while (count != 0) {
            ctor(p);
            p += size;
            count--;
        }
    }
}
