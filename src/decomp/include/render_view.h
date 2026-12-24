#ifndef BRAINAGE_RENDER_VIEW_H
#define BRAINAGE_RENDER_VIEW_H
#include "manager.h"
typedef signed int RenderInt;
typedef signed short RenderHalf;
typedef signed long long RenderWide;
typedef struct RenderPosition { RenderInt x, y; } RenderPosition;
typedef struct RenderMatrix { RenderInt m00, m01, m10, m11; } RenderMatrix;
typedef struct RenderEntry {
    union {
        PanelWord raw;
        struct { PanelWord y:8, mode_08:6, shape:2, x:9, parameter:5, size:2; } bits;
        struct { PanelWord reserved_00:28, flip_x:1, flip_y:1, reserved_30:2; } flip;
        PanelByte bytes[4];
    } a;
    union {
        PanelWord raw;
        struct { PanelWord index:10, priority:2, palette:4, reserved_16:16; } bits;
    } b;
} RenderEntry;
typedef struct RenderDimensions { RenderPosition value[3][4]; } RenderDimensions;
typedef struct RenderParameters {
    PanelManager *owner;
    PanelInstance *instance;
    PanelWord unknown_08;
    RenderPosition position;
    RenderInt scale_x, scale_y;
    PanelWord unknown_1c;
    RenderInt force_transform;
    RenderInt option_24;
    RenderInt index_add;
    PanelWord unknown_2c;
    RenderInt field12_add, field12_override, field10_add;
    PanelHalf angle, matrix_index;
} RenderParameters;
typedef struct RenderGroup {
    PanelManager panels[3];
    RenderParameters render;
    RenderInt mirror;
} RenderGroup;
#ifndef NON_MATCHING
typedef char RenderWideSize[sizeof(RenderWide)==8 ? 1 : -1];
typedef char RenderEntrySize[sizeof(RenderEntry)==8 ? 1 : -1];
typedef char RenderParametersSize[sizeof(RenderParameters)==64 ? 1 : -1];
typedef char RenderDimensionsSize[sizeof(RenderDimensions)==96 ? 1 : -1];
typedef char RenderGroupSize[sizeof(RenderGroup)==0x290 ? 1 : -1];
#endif
extern const RenderHalf FX_SinCosTable_[];
extern const RenderDimensions data_020c7490;
extern RenderInt FX_Inv(RenderInt);
extern void NNS_G2dSetOamManagerAffine(int, RenderMatrix *, unsigned int);
extern RenderInt NNS_G2dEntryOamManagerAffine(PanelManager *, RenderMatrix *);
extern RenderInt NNS_G2dMakeCellToOams(RenderEntry *, int, void *, RenderMatrix *, RenderPosition *, RenderInt, RenderInt);
extern void NNS_G2dEntryOamManagerOam(PanelManager *, RenderEntry *, RenderInt);
#define RENDER_MUL(a,b) ((RenderInt)(((RenderWide)(a)*(RenderWide)(b)+0x800)>>12))
#endif
