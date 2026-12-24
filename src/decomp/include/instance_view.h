#include "control_view.h"
typedef signed short InstanceShort;
typedef struct AnimationHeader { ControlWord unknown00; ControlHalf count,unknown06; } AnimationHeader;
typedef struct AnimationMeta { ControlWord unknown00,flags; } AnimationMeta;
typedef struct Transfer { ControlWord unknown00; ControlWord (*entries)[2]; } Transfer;
typedef struct CellBankView { ControlWord unknown[3]; Transfer *transfer; } CellBankView;
typedef struct FrameView {
    ControlHalf index,angle;
    union { struct { int x,y; InstanceShort tx,ty; } full; struct { InstanceShort x,y; } translation; } data;
} FrameView;
typedef struct InstanceView {
    AnimationHeader *animation;
    ControlWord unknown04[5];
    AnimationMeta *meta;
    ControlWord unknown1c[4];
    void *cell;
    CellBankView *bank;
    ControlWord handle;
    ControlView control;
} InstanceView;
#ifndef NON_MATCHING
typedef char InstanceViewSize[sizeof(InstanceView)==84 ? 1 : -1];
#endif
extern void NNSi_G2dSrtcInitControl(ControlView *, ControlWord);
extern void NNSi_G2dSrtcSetSRTScale(ControlView *, ControlWord, ControlWord);
extern void NNSi_G2dSrtcSetSRTRotZ(ControlView *, ControlHalf);
extern void NNSi_G2dSrtcSetTrans(ControlView *, InstanceShort, InstanceShort);
extern int NNS_G2dSetAnimCtrlCurrentFrame(void *, int);
extern void NNS_G2dBindAnimCtrl(void *, ControlWord);
extern void NNS_G2dInitAnimCtrl(void *);
extern FrameView *NNS_G2dGetAnimCtrlCurrentElement(void *);
extern void *NNS_G2dGetCellDataByIdx(CellBankView *, ControlHalf);
extern void NNS_G2dSetCellTransferStateRequested(ControlWord,ControlWord,ControlWord);
extern void NNSi_G2dApplyCellAnimResult(InstanceView *);
extern void NNS_G2dSetCellAnimationSequence(InstanceView *, ControlWord);
static inline int has_transfer(CellBankView *bank) { if(bank->transfer) return 1; return 0; }
static inline int valid_handle(ControlWord handle) { if(handle != 0xffffffff) return 1; return 0; }
