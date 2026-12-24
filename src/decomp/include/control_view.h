typedef unsigned int ControlWord;
typedef unsigned short ControlHalf;
typedef struct ControlView {
    ControlWord kind, value04, value08;
    ControlHalf value0c, value0e, value10, flags;
    ControlWord value14, value18;
} ControlView;
#ifndef NON_MATCHING
typedef char ControlViewSize[sizeof(ControlView)==28 ? 1 : -1];
#endif
extern void MIi_CpuClear16(ControlHalf, void *, ControlWord);
