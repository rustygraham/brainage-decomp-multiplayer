#ifndef BRAINAGE_APP_STATE_H
#define BRAINAGE_APP_STATE_H
typedef unsigned char AppByte;
typedef unsigned short AppHalf;
typedef signed int AppInt;
typedef unsigned int AppWord;
/* Inferred minimum field view; original names and types are unproven. */
typedef struct AppState {
    AppInt unknown_00000;
    AppInt previous_x;
    AppInt previous_y;
    AppInt base_x[8];
    AppInt base_y[8];
    AppInt base_width[8];
    AppInt base_height[8];
    AppInt brush_size;
    AppInt base_count;
    AppInt pending;
    AppInt setting;
    AppInt unknown_0009c;
    AppByte storage_000a0[0x10000];
    AppByte color;
    AppByte unknown_100a1[3];
    AppInt item_x[12];
    AppInt item_y[12];
    AppInt item_width[12];
    AppInt item_height[12];
    AppInt count;
    AppInt counters[12];
    AppByte events[12];
    AppByte flags[12];
    AppWord opaque_101b0;
} AppState;
extern AppHalf g_TouchState[];
extern AppByte g_TouchTriggered;
#ifndef NON_MATCHING
typedef char AppIntMustBeFourBytes[sizeof(AppInt) == 4 ? 1 : -1];
typedef char AppHalfMustBeTwoBytes[sizeof(AppHalf) == 2 ? 1 : -1];
typedef char AppStateSizeCheck[sizeof(AppState) == 0x101b4 ? 1 : -1];
#endif
#endif
