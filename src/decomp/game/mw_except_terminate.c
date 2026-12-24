/* Inferred unit: MWCC emits function sections in reverse definition order. */
typedef void (*VoidFunc)(void);

extern VoidFunc data_020c8c10;
extern void abort(void);

void MwExcept_DefaultTerminate(void) {
    abort();
}

void MwExcept_Terminate(void) {
    data_020c8c10();
}
