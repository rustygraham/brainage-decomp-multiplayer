typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef void (*WaveletFn)(const s32 *in, s32 *out_lo, s32 *out_hi);

extern WaveletFn data_020c8488[16];
extern WaveletFn data_020e559c;

extern s16 data_020e5578;
extern s16 data_020e558c;
extern s16 data_020e5584;
extern s16 data_020e5574;
extern s16 data_020e5568;
extern s16 data_020e5594;
extern s16 data_020e5580;
extern s16 data_020e557c;

extern s16 data_020e5588;
extern s16 data_020e5598;
extern s16 data_020e5590;
extern s16 data_020e5570;
extern s16 data_020e556c;

extern s8 data_020e5560;
extern s8 data_020e555c;
extern s8 data_020e5564;
extern s8 data_020e5558;
extern s8 data_020e5554;

extern s32 data_020e58a0[16];
extern s32 data_020e5860[16];
extern s32 data_020e5820[16];
extern s32 data_020e57a0[16];
extern s32 data_020e56e0[16];
extern s32 data_020e56a0[16];
extern s32 data_020e5660[16];
extern s32 data_020e5720[16];
extern s32 data_020e5620[16];
extern s32 data_020e55e0[16];
extern s32 data_020e55a0[16];
extern s32 data_020e5ce0[64];
extern s32 data_020e5fe0[64];
extern s32 data_020e5ee0[64];
extern s32 data_020e5de0[64];
extern s32 data_020e5960[16];
extern s32 data_020e5920[16];
extern s32 data_020e5c60[32];
extern s32 data_020e5be0[32];
extern s32 data_020e5b60[32];
extern s32 data_020e5ae0[32];
extern s32 data_020e5a60[32];
extern s32 data_020e59e0[32];
extern s32 data_020e59a0[16];
extern s32 data_020e57e0[16];
extern s32 data_020e5760[16];
extern s32 data_020e58e0[16];

void Asri_FilterbankPushWarmupSample(s32 sample) {
    data_020e5578 = (s16)((data_020e5578 + 1) & 0xf);
    data_020e58a0[data_020e5578] = sample;

    if (data_020e5588 != 0) {
        if (data_020e5560 != 0) {
            data_020e558c = (s16)((data_020e558c + 1) & 0xf);
            data_020e559c = data_020c8488[data_020e5578];
            data_020e559c(data_020e58a0, &data_020e5860[data_020e558c], &data_020e5820[data_020e558c]);
            data_020e5560 = 0;
        } else {
            data_020e5560 = 1;
            return;
        }
    } else {
        if (data_020e5578 == 0xd) {
            data_020e5588 = 1;
        } else {
            return;
        }
    }

    if (data_020e5598 != 0) {
        if (data_020e555c != 0) {
            data_020e5584 = (s16)((data_020e5584 + 1) & 0xf);
            data_020e559c = data_020c8488[data_020e558c];
            data_020e559c(data_020e5860, &data_020e57a0[data_020e5584], &data_020e56e0[data_020e5584]);
            data_020e559c(data_020e5820, &data_020e5660[data_020e5584], &data_020e56a0[data_020e5584]);
            data_020e555c = 0;
        } else {
            data_020e555c = 1;
            return;
        }
    } else {
        if (data_020e558c == 0xd) {
            data_020e5598 = 1;
        } else {
            return;
        }
    }

    if (data_020e5590 != 0) {
        if (data_020e5564 != 0) {
            data_020e5568 = (s16)((data_020e5568 + 1) & 0x3f);
            data_020e5574 = (s16)((data_020e5574 + 1) & 0xf);
            data_020e559c = data_020c8488[data_020e5584];
            data_020e559c(data_020e57a0, &data_020e5720[data_020e5574], &data_020e5620[data_020e5574]);
            data_020e559c(data_020e56e0, &data_020e55a0[data_020e5574], &data_020e55e0[data_020e5574]);
            data_020e559c(data_020e56a0, &data_020e5ce0[data_020e5568], &data_020e5fe0[data_020e5568]);
            data_020e559c(data_020e5660, &data_020e5de0[data_020e5568], &data_020e5ee0[data_020e5568]);
            data_020e5564 = 0;
        } else {
            data_020e5564 = 1;
            return;
        }
    } else {
        if (data_020e5584 == 0xd) {
            data_020e5590 = 1;
        } else {
            return;
        }
    }

    if (data_020e5570 != 0) {
        if (data_020e5558 != 0) {
            data_020e5580 = (s16)((data_020e5580 + 1) & 0x1f);
            data_020e5594 = (s16)((data_020e5594 + 1) & 0xf);
            data_020e559c = data_020c8488[data_020e5574];
            data_020e559c(data_020e5720, &data_020e5960[data_020e5594], &data_020e5920[data_020e5594]);
            data_020e559c(data_020e5620, &data_020e5be0[data_020e5580], &data_020e5c60[data_020e5580]);
            data_020e559c(data_020e55e0, &data_020e5b60[data_020e5580], &data_020e5ae0[data_020e5580]);
            data_020e559c(data_020e55a0, &data_020e59e0[data_020e5580], &data_020e5a60[data_020e5580]);
            data_020e5558 = 0;
        } else {
            data_020e5558 = 1;
            return;
        }
    } else {
        if (data_020e5574 == 0xd) {
            data_020e5570 = 1;
        } else {
            return;
        }
    }

    if (data_020e556c != 0) {
        if (data_020e5554 != 0) {
            data_020e557c = (s16)((data_020e557c + 1) & 0xf);
            data_020e559c = data_020c8488[data_020e5594];
            data_020e559c(data_020e5960, &data_020e59a0[data_020e557c], &data_020e57e0[data_020e557c]);
            data_020e559c(data_020e5920, &data_020e58e0[data_020e557c], &data_020e5760[data_020e557c]);
            data_020e5554 = 0;
        } else {
            data_020e5554 = 1;
            return;
        }
    } else {
        if (data_020e5594 == 0xd) {
            data_020e556c = 1;
        } else {
            return;
        }
    }
}
