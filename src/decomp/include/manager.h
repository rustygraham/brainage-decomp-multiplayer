#ifndef BRAINAGE_PANEL_MANAGER_H
#define BRAINAGE_PANEL_MANAGER_H
typedef unsigned char PanelByte;
typedef unsigned short PanelHalf;
typedef unsigned int PanelWord;
/* Minimum field/stride views inferred from the three target bodies. */
typedef struct PanelRecord { PanelWord unknown[4]; } PanelRecord;
typedef struct PanelInstance { PanelWord unknown[21]; } PanelInstance;
typedef struct PanelBank {
    PanelHalf count;
    PanelHalf unknown_02;
    PanelRecord *records;
} PanelBank;
typedef struct PanelManager {
    PanelByte unknown_00[0x1c];
    PanelWord setting;
    void *resources[8];
    PanelBank *banks[8];
    PanelInstance *instances[8];
    PanelWord counts[8];
    PanelWord values[8];
    PanelWord enabled;
} PanelManager;
#ifndef NON_MATCHING
typedef char PanelWordSize[sizeof(PanelWord)==4 ? 1 : -1];
typedef char PanelRecordStride[sizeof(PanelRecord)==16 ? 1 : -1];
typedef char PanelInstanceStride[sizeof(PanelInstance)==84 ? 1 : -1];
typedef char PanelBankSize[sizeof(PanelBank)==8 ? 1 : -1];
typedef char PanelManagerSize[sizeof(PanelManager)==0xc4 ? 1 : -1];
#endif
extern void NNS_G2dApplyOamManagerToHW(void *);
extern void NNS_G2dResetOamManagerBuffer(void *);
extern void NNS_G2dInitCellAnimation(PanelInstance *, PanelRecord *, void *);
#endif
