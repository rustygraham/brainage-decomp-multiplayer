typedef struct {
    unsigned int pad0;
    unsigned int pad4;
    unsigned int field_08;
} Obj0204ce54;

extern Obj0204ce54 *g_WhCommCtx;

int App_CardPulledOutCallback(void) {
    return (g_WhCommCtx == 0) || ((int)(g_WhCommCtx->field_08 == 0) & 1);
}
