#pragma exceptions on

extern "C" void MwExcept_Terminate(void);
typedef void (*dtor_t)(void *);

extern "C" void MwRt_DestroyArrayRange(char *begin, char *end, unsigned int size, dtor_t dtor) {
    try {
        while (end > begin) {
            end -= size;
            dtor(end);
        }
    } catch (...) {
        MwExcept_Terminate();
    }
}
